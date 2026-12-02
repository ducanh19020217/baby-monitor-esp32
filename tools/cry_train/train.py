#!/usr/bin/env python3
"""Huấn luyện lại bộ nhận tiếng khóc (hồi quy logistic trong cry.h) rồi ghi cry_model.h.

Đặc trưng từng khung lấy bằng cryfeat (biên dịch nguyên văn cry.h), nên khớp với firmware.
Chỉ cần numpy và ffmpeg. Xem README.md cùng thư mục.
"""
import argparse, csv, glob, hashlib, os, random, subprocess, sys
from collections import defaultdict
from concurrent.futures import ProcessPoolExecutor

import numpy as np

SR, N, W, STEP = 16000, 512, 125, 10        # giống cry.h
NF = 10
MIN_SPL = 58.0                               # độ nhạy 50
LEVELS = (64.0, 76.0)                        # mức to (dB SPL, phân vị 90) đặt cho mỗi đoạn
PAD_BEFORE, PAD_AFTER = 3.0, 1.0             # giây im lặng thêm vào hai đầu
AUDIO_EXT = ('.wav', '.ogg', '.mp3', '.m4a', '.flac', '.3gp', '.aac', '.webm', '.opus', '.amr')
# Nền ESC-50 để trộn vào tiếng khóc (tiếng ồn thường có trong phòng)
AMBIENT = {'rain', 'wind', 'sea_waves', 'crackling_fire', 'engine', 'vacuum_cleaner', 'washing_machine',
           'clock_tick', 'airplane', 'train', 'keyboard_typing', 'pouring_water', 'water_drops',
           'breathing', 'snoring', 'clock_alarm', 'footsteps', 'mouse_click'}


# ---------------- Danh sách đoạn âm thanh ----------------
def collect(data, own):
    clips, ambient = [], []          # clip: dict(path(s), label, group, src)
    esc = os.path.join(data, 'ESC-50-master')
    if os.path.isdir(esc):
        for r in csv.DictReader(open(os.path.join(esc, 'meta', 'esc50.csv'))):
            p = os.path.join(esc, 'audio', r['filename'])
            lab = int(r['category'] == 'crying_baby')
            clips.append(dict(paths=[p], label=lab, group='esc:' + r['src_file'], src='esc50/' + r['category']))
            if r['category'] in AMBIENT:
                ambient.append(p)
    dac = os.path.join(data, 'donateacry-corpus', 'donateacry_corpus_cleaned_and_updated_data')
    for p in sorted(glob.glob(os.path.join(dac, '*', '*.wav'))):
        clips.append(dict(paths=[p], label=1, group='dac:' + os.path.basename(p)[:36], src='donateacry'))
    bcd = os.path.join(data, 'baby_cry_detection', 'data')
    # .ogg trong thư mục này là bản sao ESC-50, bỏ qua
    for sub, lab in (('301 - Crying baby', 1), ('903 - Baby laugh', 0)):
        for p in sorted(glob.glob(os.path.join(bcd, sub, '*.wav'))):
            rec = os.path.basename(p).rsplit('_', 1)[0]
            clips.append(dict(paths=[p], label=lab, group='bcd:' + rec, src='bcd/' + sub.split(' - ')[1]))
    ls = os.path.join(data, 'LibriSpeech', 'dev-clean')
    for spk in sorted(os.listdir(ls)) if os.path.isdir(ls) else []:
        for ch in sorted(os.listdir(os.path.join(ls, spk))):
            fs = sorted(glob.glob(os.path.join(ls, spk, ch, '*.flac')))
            for i in range(0, len(fs), 6):          # ghép ~6 câu thành một đoạn nói dài
                clips.append(dict(paths=fs[i:i + 6], label=0, group='ls:' + spk, src='librispeech'))
    if own:
        for sub, lab in (('khoc', 1), ('khac', 0)):
            for p in sorted(glob.glob(os.path.join(own, sub, '**', '*'), recursive=True)):
                if p.lower().endswith(AUDIO_EXT):
                    clips.append(dict(paths=[p], label=lab, group='own:' + p, src='rieng/' + sub))
    return clips, ambient


# ---------------- Đọc âm thanh, chạy cryfeat ----------------
def decode(path):
    out = subprocess.run(['ffmpeg', '-v', 'error', '-i', path, '-ac', '1', '-ar', str(SR), '-f', 'f32le', '-'],
                         stdout=subprocess.PIPE, check=True).stdout
    return np.frombuffer(out, np.float32).astype(np.float64)


def frame_spl(x):
    n = len(x) // N
    e = (x[:n * N].reshape(n, N) ** 2).mean(1)
    return 10 * np.log10(e + 1e-12) + 120


def features(cryfeat, x):
    pad = np.zeros(int(PAD_BEFORE * SR)), np.zeros(int(PAD_AFTER * SR))
    x = np.clip(np.concatenate([pad[0], x, pad[1]]), -1, 1).astype(np.float32)
    out = subprocess.run([cryfeat, 'feat'], input=x.tobytes(), stdout=subprocess.PIPE, check=True).stdout
    return np.frombuffer(out, np.float32).reshape(-1, 1 + NF)


def job(args):
    """Trả về danh sách mảng khung (mỗi mức to, mỗi phiên bản trộn nền một mảng)."""
    clip, cryfeat, cache, seed = args
    key = hashlib.sha1(('|'.join(clip['paths']) + str(seed) + str(LEVELS)).encode()).hexdigest()
    cp = os.path.join(cache, key + '.npz')
    if os.path.exists(cp):
        z = np.load(cp)
        return [z[k] for k in sorted(z.files)]
    rng = random.Random(seed)
    x = np.concatenate([decode(p) for p in clip['paths']])
    if len(x) < SR:
        return []
    variants = [x]
    if clip['label'] == 1 and clip.get('ambient'):   # thêm một bản trộn nền ồn, SNR 5-15 dB
        b = decode(rng.choice(clip['ambient']))
        if len(b) > SR:
            b = np.resize(b, len(x))
            sx, sb = frame_spl(x), frame_spl(b)
            px = np.percentile(sx, 90); pb = np.percentile(sb, 90)
            snr = rng.uniform(5, 15)
            variants.append(x + b * 10 ** ((px - pb - snr) / 20))
    res = []
    for v in variants:
        p90 = np.percentile(frame_spl(v), 90)
        for lv in LEVELS:
            res.append(features(cryfeat, v * 10 ** ((lv + rng.uniform(-3, 3) - p90) / 20)))
    np.savez(cp, *res)
    return res


# ---------------- Gộp cửa sổ 4 giây, như CryDetector::evaluate ----------------
def windows(fr, min_spl=MIN_SPL):
    """fr: (T, 11). Trả về (ends, X) với X là 14 đầu vào theo thứ tự hệ số B[0..13]."""
    T = len(fr)
    ends, rows = [], []
    act = fr[:, 0] >= min_spl
    pit = act & (fr[:, 2] > 0.5)
    for t in range(W - 1, T, STEP):
        a = act[t - W + 1:t + 1]
        n = int(a.sum())
        if n < 20:
            continue
        d = fr[t - W + 1:t + 1][a]
        m = d[:, 1:].mean(0)
        s0 = np.sqrt(max(0.0, (d[:, 1] ** 2).mean() - m[0] ** 2))
        s9 = np.sqrt(max(0.0, (d[:, 10] ** 2).mean() - m[9] ** 2))
        run = mx = 0
        for v in pit[t - W + 1:t + 1]:
            run = run + 1 if v else 0
            mx = max(mx, run)
        rows.append(np.concatenate([[n / W], m, [s0, s9, min(mx, 60) / 60.0]]))
        ends.append(t)
    return np.array(ends, int), np.array(rows).reshape(-1, 14)


def detect(fr, B, th, min_spl=MIN_SPL):
    """Mô phỏng CryDetector::frame trên một dòng khung liên tục. Trả về chỉ số khung báo khóc."""
    ends, X = windows(fr, min_spl)
    score = dict(zip(ends.tolist(), (X @ B[:14] + B[14]).tolist()))
    out, hit, hit_at = [], False, 0
    for t in range(W - 1, len(fr), STEP):       # khung đầu tiên chấm điểm là W-1 (0-based)
        f = t + 1                               # _frames sau khi xử lý khung t
        s = score.get(t, -99)
        if s <= th:
            if hit and f - hit_at > 375:
                hit = False
            continue
        if not hit or f - hit_at > 375:
            hit, hit_at = True, f
            continue
        if f - hit_at < 94:
            continue
        hit = False
        out.append(t)
    return out


# ---------------- Hồi quy logistic (Newton, L2) ----------------
def fit(X, y, w, l2=1.0):
    mu, sd = X.mean(0), X.std(0) + 1e-9
    Z = np.hstack([(X - mu) / sd, np.ones((len(X), 1))])
    b = np.zeros(Z.shape[1])
    R = np.eye(Z.shape[1]) * l2; R[-1, -1] = 0
    for _ in range(50):
        p = 1 / (1 + np.exp(-np.clip(Z @ b, -30, 30)))
        g = Z.T @ (w * (p - y)) + R @ b
        H = (Z * (w * p * (1 - p))[:, None]).T @ Z + R
        step = np.linalg.solve(H, g)
        b -= step
        if np.abs(step).max() < 1e-7:
            break
    B = np.empty(15)
    B[:14] = b[:14] / sd
    B[14] = b[14] - (b[:14] * mu / sd).sum()
    return B


def weights(y, clip_id):
    cnt = np.bincount(clip_id)
    w = 1.0 / cnt[clip_id]                       # mỗi đoạn nặng như nhau
    for c in (0, 1):
        w[y == c] *= len(y) / 2 / w[y == c].sum()   # hai lớp nặng như nhau
    return w


def auc(s, y):
    o = np.argsort(s); r = np.empty(len(s)); r[o] = np.arange(1, len(s) + 1)
    n1 = y.sum(); n0 = len(y) - n1
    return (r[y == 1].sum() - n1 * (n1 + 1) / 2) / (n1 * n0)


def write_header(path, B, th, info):
    vals = ', '.join('%.6ff' % v for v in B)
    with open(path, 'w', encoding='utf-8') as f:
        f.write('#pragma once\n')
        f.write('// Sinh bởi tools/cry_train/train.py, đừng sửa tay.\n')
        for line in info:
            f.write('// ' + line + '\n')
        f.write('// Thứ tự: tỉ lệ khung đủ to, trung bình f[0..9], độ lệch f[0], độ lệch f[9], chuỗi cao độ khóc, hằng số\n')
        f.write('static const float CRY_B[15] = {%s};\n' % vals)
        f.write('static const float CRY_THRESHOLD = %.4ff;\n' % th)


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    root = os.path.abspath(os.path.join(here, '..', '..'))
    ap = argparse.ArgumentParser()
    ap.add_argument('--data', required=True, help='thư mục chứa ESC-50-master, donateacry-corpus, ...')
    ap.add_argument('--own', help='bản ghi riêng: <own>/khoc/* và <own>/khac/*')
    ap.add_argument('--cryfeat', required=True, help='chương trình cryfeat đã biên dịch')
    ap.add_argument('--cache', help='thư mục lưu đặc trưng (mặc định <data>/cache)')
    ap.add_argument('--out', default=os.path.join(root, 'firmware', 'BabyMonitor_ESP32', 'cry_model.h'))
    ap.add_argument('--max-fa', type=float, default=1.5, help='báo nhầm tối đa mỗi giờ trên tiếng nói/bản ghi riêng')
    ap.add_argument('--folds', type=int, default=5)
    ap.add_argument('--dry', action='store_true', help='chỉ đánh giá, không ghi cry_model.h')
    a = ap.parse_args()
    cache = a.cache or os.path.join(a.data, 'cache')
    os.makedirs(cache, exist_ok=True)

    clips, ambient = collect(a.data, a.own)
    for c in clips:
        if c['label'] == 1:
            c['ambient'] = ambient
    by = defaultdict(lambda: [0, 0])
    for c in clips:
        by[c['src']][c['label']] += 1
    print('Nguồn dữ liệu (khóc / khác):')
    for k in sorted(by):
        print('  %-28s %5d %5d' % (k, by[k][1], by[k][0]))

    jobs = [(c, a.cryfeat, cache, i) for i, c in enumerate(clips)]
    with ProcessPoolExecutor(os.cpu_count()) as ex:
        frames = list(ex.map(job, jobs, chunksize=4))

    # Cửa sổ huấn luyện
    Xs, ys, cid, gid = [], [], [], []
    groups = sorted({c['group'] for c in clips})
    gix = {g: i for i, g in enumerate(groups)}
    for i, (c, frs) in enumerate(zip(clips, frames)):
        for fr in frs:
            _, X = windows(fr)
            if len(X) == 0:
                continue
            Xs.append(X); ys += [c['label']] * len(X); cid += [i] * len(X); gid += [gix[c['group']]] * len(X)
    X = np.vstack(Xs); y = np.array(ys, float); cid = np.array(cid); gid = np.array(gid)
    print('Cửa sổ 4 giây: %d khóc, %d khác, %d nhóm ghi âm' % ((y == 1).sum(), (y == 0).sum(), len(groups)))

    # Kiểm tra chéo theo nhóm ghi âm (cùng một bé/cùng một bản gốc không nằm ở cả hai phía)
    rng = np.random.RandomState(0)
    fold_of = rng.randint(0, a.folds, len(groups))
    oof = np.zeros(len(y)); Bf = []
    for k in range(a.folds):
        te = fold_of[gid] == k
        B = fit(X[~te], y[~te], weights(y[~te].astype(int), cid[~te]))
        oof[te] = X[te] @ B[:14] + B[14]
        Bf.append(B)
    print('AUC cửa sổ (kiểm tra chéo): %.4f' % auc(oof, y))

    # Mô phỏng cả bước xác nhận 2 lần trên dòng âm thanh nối liền.
    # Ngưỡng chọn theo âm thường có trong phòng ban đêm (tiếng nói/TV, bản ghi riêng "khac");
    # các âm to khác (ESC-50, tiếng bé cười) chỉ báo cáo để tham khảo.
    def kind(src):
        if src in ('librispeech', 'rieng/khac'):
            return 'noi'
        return 'cuoi' if 'laugh' in src.lower() else 'am_to'

    def false_alarms(th):
        fa, sec = defaultdict(int), defaultdict(float)
        for k in range(a.folds):
            neg = defaultdict(list)
            for i, c in enumerate(clips):
                if c['label'] == 0 and frames[i] and fold_of[gix[c['group']]] == k:
                    neg[kind(c['src'])].append(frames[i][0])
            for kd, lst in neg.items():
                s = np.vstack(lst)
                fa[kd] += len(detect(s, Bf[k], th)); sec[kd] += len(s) * N / SR
        return {kd: fa[kd] / (sec[kd] / 3600) for kd in sec}, {kd: sec[kd] / 3600 for kd in sec}

    def recall(th):
        """Tỉ lệ đoạn khóc (lặp 3 lần, như bé khóc liên tục 15-20 giây) được báo khóc, theo nguồn."""
        ok = defaultdict(list)
        pb, pa = int(PAD_BEFORE * SR / N), int(PAD_AFTER * SR / N)
        for i, c in enumerate(clips):
            if c['label'] != 1 or not frames[i]:
                continue
            fr = frames[i][0]
            body = fr[pb:len(fr) - pa]
            s = np.vstack([fr[:pb], body, body, body])
            ok[c['src']].append(len(detect(s, Bf[fold_of[gix[c['group']]]], th)) > 0)
        return {k: float(np.mean(v)) for k, v in ok.items()}, float(np.mean(sum(ok.values(), [])))

    best = None
    for th in np.arange(0.0, 4.01, 0.25):
        fa, hours = false_alarms(th)
        rs, r = recall(th)
        print('  ngưỡng %4.2f | báo khóc %.2f (%s) | báo nhầm/giờ: %s' % (
            th, r, ', '.join('%s %.2f' % (k.split('/')[-1], v) for k, v in sorted(rs.items())),
            ', '.join('%s %.1f' % (k, v) for k, v in sorted(fa.items()))))
        if best is None and fa.get('noi', 0) <= a.max_fa:
            best = (th, r, fa, hours)
    if best is None:
        sys.exit('Không ngưỡng nào đạt báo nhầm <= %.2f/giờ' % a.max_fa)
    th, r, fa, hours = best
    print('Chọn ngưỡng %.2f: báo khóc %.0f%% đoạn khóc; báo nhầm/giờ: %s (số giờ: %s)' % (
        th, 100 * r, ', '.join('%s %.2f' % kv for kv in sorted(fa.items())),
        ', '.join('%s %.1f' % kv for kv in sorted(hours.items()))))

    B = fit(X, y, weights(y.astype(int), cid))
    agg = defaultdict(lambda: [0, 0])
    for k, v in by.items():
        kk = 'esc50/khac' if k.startswith('esc50/') and v[1] == 0 else k
        agg[kk][0] += v[0]; agg[kk][1] += v[1]
    info = ['Dữ liệu (khóc/khác): ' + ', '.join('%s %d/%d' % (k, agg[k][1], agg[k][0]) for k in sorted(agg)),
            'Kiểm tra chéo %d phần theo nhóm: AUC %.3f, báo khóc %.0f%% đoạn khóc 15-20 giây' % (a.folds, auc(oof, y), 100 * r),
            'Báo nhầm mỗi giờ: ' + ', '.join('%s %.2f' % kv for kv in sorted(fa.items()))
            + ' (noi: tiếng nói/TV/bản ghi riêng; am_to: âm to ESC-50; cuoi: bé cười)']
    print('B =', np.round(B, 4).tolist())
    if not a.dry:
        write_header(a.out, B, th, info)
        print('Đã ghi', a.out)


if __name__ == '__main__':
    main()

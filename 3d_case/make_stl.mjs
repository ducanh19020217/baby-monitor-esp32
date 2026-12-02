// Dựng STL từ thông số trong avocado_lamp.scad bằng thư viện Manifold, kèm kiểm tra lưới và va chạm.
// Cài: npm i manifold-3d@3.0.1 opentype.js@1.3.4   Chạy: node make_stl.mjs
// Hình dạng chép theo các module trong file .scad; sửa hình ở một bên thì phải sửa cả bên kia.
import fs from 'fs';
import path from 'path';
import {createRequire} from 'module';
import {pathToFileURL, fileURLToPath} from 'url';
const here = path.dirname(fileURLToPath(import.meta.url));
const req = createRequire(path.join(process.env.MANIFOLD_DIR || here, 'x.js'));
const Module = (await import(pathToFileURL(req.resolve('manifold-3d')).href)).default;
const opentype = req('opentype.js');
const wasm = await Module(); wasm.setup();
const {Manifold: M, CrossSection: X} = wasm;

// ---- thông số ----
const src = fs.readFileSync(path.join(here, 'avocado_lamp.scad'), 'utf8').split('module egg')[0].replace(/\/\/.*$/gm, '');
const names = [], vals = [];
for (const m of src.matchAll(/(\$?\w+)\s*=\s*([^;]+);/g)) {
  if (m[1] === 'part' || m[1] === '$fn') continue;
  vals.push(new Function(...names, 'return ' + m[2])(...vals)); names.push(m[1]);
}
const P = Object.fromEntries(names.map((n, i) => [n, vals[i]]));
const {wall, gap, eps, big_r, big_z, top_r, top_z, face_y, pit_r, pit_h, pit_z, pit_lip, pit_t, pit_lip_t, face_t, face_in, feat_t,
  eye_x, eye_z, eye_r, eye_w, nose_z, nose_d, mouth_z, mouth_r, mouth_w, arm_r, hand_r, shoulder, elbow, hand, peg_d, foot_pos, foot_size,
  foot_screw, use_hair, lash_w, cheek_x, cheek_z, cheek_r, leaf, grass_r, grass_at, base_r1, base_r2, base_h, base_wall, floor_t, front_y,
  deck_t, lip_h, lip_t, lip_screw_z, boss_r, boss_angles, boss_hole, boss_pilot, post_r, post_t, post_h, spk_d, spk_pos, ring_d, ring_h, pod_r, pod_h, pod_t, pod_tail, pod_lid_h, pod_in, cable_d, sht_z, sht_w, sht_h, esp_l, esp_w, esp_t, esp_x, esp_comp, vent_angles, grass_skip, esp_back, esp_lift, usb_w, usb_h,
  usb_z, touch_a, touch_z, touch_d, touch_dep, pad_w, pad_h, pad_dep, gift_lines, gift_y, gift_size, gift_dep, disp_z, win_w, win_hh, win_t, mod_l, mod_w, mod_x, mod_y, mic_a, mic_z, btn_a, btn_z, btn_d} = P;

// ---- công cụ ----
const F = 96, rad = a => a * Math.PI / 180;
const sph = (r, n = F) => M.sphere(r, n);
const cyl = (h, r, r2 = r, n = F) => M.cylinder(h, r, r2, n);
const box = s => M.cube(s);
const T = (m, x, y, z) => m.translate([x, y, z]);
const Rz = (m, a) => m.rotate([0, 0, a]);
const U = a => M.union(a), H = a => M.hull(a);
const circ = (r, x = 0, y = 0, n = F) => X.circle(r, n).translate([x, y]);
const xcyl = (h, d, n = 24) => cyl(h, d / 2, d / 2, n).rotate([0, 90, 0]);      // trục +X

const egg = (o = 0) => H([T(sph(big_r - o), 0, 0, big_z), T(sph(top_r - o), 0, 0, top_z)])
  .intersect(T(box([200, 200, 200]), -100, face_y + o, 0));
const EGG = egg(), INN = egg(wall);

function body() {
  let m = EGG.subtract(T(INN, 0, 0, -eps));
  m = m.subtract(T(cyl(wall + 2, pit_r + gap).rotate([-90, 0, 0]), 0, face_y - 1, pit_z));
  for (const a of [60, 120]) m = m.subtract(Rz(T(xcyl(30, boss_hole), 20, 0, lip_screw_z), a));
  if (use_hair) m = m.subtract(T(cyl(30, 1.4, 1.4, 24), 0, 0, top_z));
  for (const s of [-1, 1]) m = m.subtract(T(cyl(30, (peg_d + gap) / 2, (peg_d + gap) / 2, 32).rotate([0, s * 90, 0]), s * 20, shoulder[1], shoulder[2]));
  return m;
}
function face2d() {
  const a = circ(Math.sqrt(big_r ** 2 - face_y ** 2), 0, big_z), b = circ(Math.sqrt(top_r ** 2 - face_y ** 2), 0, top_z);
  return X.hull([a, b]).intersect(X.square([200, 200]).translate([-100, 0])).offset(-face_in, 'Miter').subtract(circ(pit_r + gap, 0, pit_z));
}
function arc2d(ra, w, a0, a1, n = 24) {
  const out = [];
  for (let i = 0; i < n; i++) out.push(X.hull([i, i + 1].map(k => { const a = rad(a0 + (a1 - a0) * k / n); return circ(w / 2, ra * Math.cos(a), ra * Math.sin(a), 20); })));
  return X.union(out);
}
function lashes() {
  const out = [];
  for (const s of [-1, 1]) for (const a of [200, 232]) {
    const k = rad(s > 0 ? 540 - a : a), x = s * eye_x + eye_r * Math.cos(k), y = eye_z + eye_r * Math.sin(k);
    out.push(X.hull([circ(lash_w / 2, x, y, 16), circ(lash_w / 2, x + s * 1.7, y - 1.5, 16)]));
  }
  return X.union(out);
}
function face() {
  let m = face2d().extrude(face_t);
  for (const s of [-1, 1]) m = m.subtract(T(cyl(1, cheek_r), s * cheek_x, cheek_z, face_t - 0.4));
  const f = X.union([lashes(), ...[-1, 1].map(s => arc2d(eye_r, eye_w, 200, 340).translate([s * eye_x, eye_z])),
    X.circle(nose_d / 2, 24).scale([1.3, 1]).translate([0, nose_z]), arc2d(mouth_r, mouth_w, 220, 320).translate([0, mouth_z])]);
  return m.add(T(f.extrude(feat_t + eps), 0, 0, face_t - eps));
}
const fitCut = () => U([egg(-0.15), T(face2d().offset(face_in, 'Miter').extrude(face_t + 0.2).rotate([90, 0, 0]), 0, face_y + 0.1, 0)]);
const FIT = fitCut();
function armL() {
  const at = (p, r) => T(sph(r, 64), ...p);
  return U([H([at(shoulder, arm_r), at(elbow, arm_r)]), H([at(elbow, arm_r), at(hand, hand_r)])]).subtract(FIT)
    .add(T(xcyl(7, peg_d, 32), -34, shoulder[1], shoulder[2]));
}
function footL() {
  return T(sph(1, 64).scale(foot_size), ...foot_pos).intersect(T(box([200, 200, 100]), -100, -100, 0)).subtract(FIT)
    .subtract(T(cyl(6, 1.05, 1.05, 24), foot_screw[0], foot_screw[1], -1));
}
const mir = m => m.mirror([1, 0, 0]);
function pit() {
  const R = (pit_r ** 2 + pit_h ** 2) / (2 * pit_h), z0 = wall + pit_lip_t + face_t;
  const cap = r => T(sph(r), 0, 0, pit_h - R).intersect(T(box([100, 100, 50]), -50, -50, 0));
  return U([cyl(pit_lip_t, pit_r + pit_lip), cyl(z0, pit_r), T(cap(R), 0, 0, z0 - eps)])
    .subtract(U([T(cyl(z0 + 2 * eps, pit_r - pit_t), 0, 0, -eps), T(cap(R - pit_t), 0, 0, z0 - eps)]));
}
function hair() {
  return U([T(cyl(6, 7.5, 4), 0, 0, top_z + top_r - 4), H([T(sph(3.4, 48), 0, 0, 93), T(sph(2.8, 48), 0.5, 0, 99)]),
    H([T(sph(2.8, 48), 0.5, 0, 99), T(sph(2.3, 48), 3.5, 0, 104)]),
    T(sph(1, 64).scale(leaf).rotate([0, 22, 0]), -10, 0, 97.5), T(sph(1, 64).scale(leaf).rotate([0, -28, 0]), 11, 0, 98.5)])
    .subtract(egg(-0.15)).subtract(T(cyl(11, 1.05, 1.05, 24), 0, 0, 88));
}
const lip2d = o => INN.slice(eps).offset(-o, 'Miter');
const frontCut = (d = 0) => T(box([200, 100, 300]), -100, front_y + d - 100, -1);
function deck() {
  const parts = [cyl(deck_t, base_r2).subtract(frontCut())];
  for (let a = -24; a <= 204; a += 12) {
    if (grass_skip.some(g => Math.abs(a - g) <= 8.5)) continue;
    const r = grass_r - (Math.abs(a) % 24 === 0 ? 0 : 0.9);
    parts.push(Rz(T(sph(r, 40).intersect(T(box([20, 20, 20]), -10, -10, -2)), grass_at, 0, 2), a));
  }
  parts.push(T(lip2d(gap).subtract(lip2d(gap + lip_t)).extrude(lip_h), 0, 0, deck_t - eps));
  parts.push(T(cyl(post_h, post_r), 0, 0, deck_t - eps));
  const cut = [T(cyl(post_h + 10, post_r - post_t), 0, 0, -1), T(box([post_r + 2, 4, 7]), 0, -2, deck_t + 0.5)];
  for (const a of boss_angles) cut.push(Rz(T(cyl(10, boss_hole / 2, boss_hole / 2, 24), boss_r, 0, -1), a));
  for (const s of [-1, 1]) cut.push(T(cyl(10, 1.4, 1.4, 24), s * foot_screw[0], foot_screw[1], -1));
  for (const a of [60, 120]) cut.push(Rz(T(xcyl(30, boss_pilot), 15, 0, deck_t + lip_screw_z), a));
  return U(parts).subtract(U(cut));
}
function base() {
  const outer = cyl(base_h, base_r1, base_r2);
  let m = outer.subtract(frontCut());
  m = m.subtract(T(cyl(base_h, base_r1 - base_wall, base_r2 - base_wall), 0, 0, floor_t).subtract(frontCut(base_wall)));
  const cut = [T(box([win_w, base_wall + 2, win_hh]), -win_w / 2, front_y - 1, disp_z - win_hh / 2)];
  for (const r of [0, 5, 10]) for (let i = 0; i <= Math.max(0, r - 1); i++)
    cut.push(T(Rz(T(cyl(10, 1.25, 1.25, 16), r, 0, 0), i * 360 / Math.max(1, r)), spk_pos[0], spk_pos[1], -1));
  cut.push(T(box([usb_w, 22, usb_h]), esp_x + esp_t + 1.6 - usb_w / 2, esp_back, usb_z - usb_h / 2));
  cut.push(T(box([sht_w, 22, sht_h]), esp_x + esp_t + 1.6 - sht_w / 2, esp_back, sht_z));
  cut.push(Rz(T(xcyl(14, btn_d, 32), 43, 0, btn_z), btn_a), Rz(T(xcyl(14, 2.2, 20), 43, 0, mic_z), mic_a));
  for (const a of vent_angles) cut.push(Rz(T(box([12, 2, 12]), 45, -1, 8), a));
  { const r = base_r1 - touch_z * (base_r1 - base_r2) / base_h - touch_dep;   // dấu chỗ chạm
    const mark = U([xcyl(5, touch_d, 48).subtract(T(xcyl(7, touch_d - 2.4, 48), -1, 0, 0)), xcyl(5, 3)]);
    cut.push(Rz(T(mark, r, 0, touch_z), touch_a));
    // hốc dán miếng đồng ở mặt trong
    const half = pad_w / 2 / (base_r1 - base_wall) * 180 / Math.PI, z0 = touch_z - pad_h / 2;
    const ri = z => base_r1 - base_wall - (z - floor_t) * (base_r1 - base_r2) / base_h;
    const shell = T(cyl(pad_h, ri(z0) + pad_dep, ri(z0 + pad_h) + pad_dep, 360), 0, 0, z0);
    const w1 = Rz(T(box([100, 100, pad_h + 2]), 0, 0, z0 - 1), touch_a - half), w2 = Rz(T(box([100, 100, pad_h + 2]), 0, 0, z0 - 1), touch_a + half - 90);
    cut.push(shell.intersect(w1).intersect(w2)); }
  gift_lines.forEach((t, i) => cut.push(T(textSection(t, gift_size[i]).extrude(1 + gift_dep), 0, gift_y[i], -1)));   // chữ dưới đáy
  m = m.subtract(U(cut));
  for (const a of boss_angles) {
    const b = U([cyl(base_h, 3.2), T(box([6, 6.4, base_h]), 0, -3.2, 0)]).subtract(T(cyl(13, boss_pilot / 2, boss_pilot / 2, 24), 0, 0, base_h - 12));
    m = m.add(Rz(T(b, boss_r, 0, 0), a).intersect(outer));
  }
  m = m.add(T(cyl(4, spk_d / 2 + gap + 1.5).subtract(T(cyl(10, spk_d / 2 + gap), 0, 0, -1)), spk_pos[0], spk_pos[1], floor_t - eps));
  m = m.add(T(espHolder(), 0, 0, floor_t - eps));
  const tray = T(box([mod_l + 2 * gap + 2, mod_w + 2 * gap + 2, 2]), -mod_l / 2 - gap - 1, -mod_w / 2 - gap - 1, 0)
    .subtract(T(box([mod_l + 2 * gap, mod_w + 2 * gap, 10]), -mod_l / 2 - gap, -mod_w / 2 - gap, -1));
  return m.add(T(tray, -mod_x, mod_y, floor_t - eps));
}
// Chữ thành CrossSection, căn giữa theo khung bao như text(halign/valign="center") của OpenSCAD.
// Toạ độ path của font có trục y hướng xuống, nên chữ "đứng" theo hướng -Y như mirror([0,1,0]) bên .scad.
let font = null;
function textSection(str, size) {
  font ??= opentype.parse(fs.readFileSync(path.join(here, 'fonts', 'DejaVuSans-Bold.ttf')).buffer);
  const polys = [];
  let cur = null, px = 0, py = 0;
  for (const c of font.getPath(str, 0, 0, size).commands) {
    if (c.type === 'M') { cur = [[c.x, c.y]]; polys.push(cur); }
    else if (c.type === 'L') cur.push([c.x, c.y]);
    else if (c.type === 'Q') for (let k = 1; k <= 6; k++) { const t = k / 6, u = 1 - t;
      cur.push([u * u * px + 2 * u * t * c.x1 + t * t * c.x, u * u * py + 2 * u * t * c.y1 + t * t * c.y]); }
    else if (c.type === 'C') for (let k = 1; k <= 8; k++) { const t = k / 8, u = 1 - t;
      cur.push([u ** 3 * px + 3 * u * u * t * c.x1 + 3 * u * t * t * c.x2 + t ** 3 * c.x, u ** 3 * py + 3 * u * u * t * c.y1 + 3 * u * t * t * c.y2 + t ** 3 * c.y]); }
    if (c.type !== 'Z') { px = c.x; py = c.y; }
  }
  const xs = polys.flat().map(p => p[0]), ys = polys.flat().map(p => p[1]);
  const cx = (Math.min(...xs) + Math.max(...xs)) / 2, cy = (Math.min(...ys) + Math.max(...ys)) / 2;
  return new X(polys.map(p => p.map(([x, y]) => [x - cx, y - cy])), 'NonZero');
}
function espHolder() {
  const y0 = esp_back - esp_l, p = [
    T(box([esp_t + 0.8, esp_l, esp_lift]), esp_x - 0.4, y0, 0),
    T(box([esp_t + 3.8, 1.8, esp_lift + esp_w - 6]), esp_x - 1.9, y0 - gap - 1.8, 0),
    T(box([1.6, 1.5, esp_w - 12]), esp_x - 1.9, y0 - gap - eps, esp_lift + 6),
    T(box([esp_t + 0.8, 1.8, esp_lift + 1.2]), esp_x - 0.4, esp_back + gap, 0)];
  for (const y of [y0 + 6, esp_back - 22]) p.push(T(box([1.8, 5, 20]), esp_x + esp_t + esp_comp, y, 0),
    T(box([esp_t + esp_comp + 1, 5, esp_lift - 0.4]), esp_x, y, 0));
  return U(p);
}
function pod() {
  const cy = pod_r + cable_d / 2 + 1.2;
  const clip = U([T(cyl(12, cable_d / 2 + 1.6, undefined, 40), 0, cy, 0), T(box([6, 4, 12]), -3, pod_r - 2, 0)])
    .subtract(U([T(cyl(14, cable_d / 2, undefined, 40), 0, cy, -1), T(box([cable_d * 0.72, 10, 14]), -cable_d * 0.36, cy, -1)]));
  const out = U([H([cyl(12, pod_r), T(cyl(1, pod_tail), 0, 0, pod_h - 1)]), clip]);
  let inn = T(H([cyl(12, pod_r - pod_t), T(cyl(1, pod_tail - pod_t), 0, 0, pod_h - pod_t - 1)]), 0, 0, -eps);
  for (const a of [45, 135, 225, 315]) inn = inn.subtract(Rz(H([T(box([0.5, 2, 9]), pod_r - pod_t, -1, 4.4), T(box([0.5, 2, 5]), pod_in, -1, 8.4)]), a));
  const cut = [inn, T(box([11.5, 4, 8]), -5.75, -2, pod_h - 4)];
  for (let a = 0; a < 360; a += 45) if (a !== 90) cut.push(Rz(T(box([8, 2, 8]), pod_r - 4, -1, 6), a));
  return out.subtract(U(cut));
}
function podLid() {
  const half = (r, h, z) => sph(r).scale([1, 1, h / r]).intersect(T(box([40, 40, 40]), -20, -20, z));
  const cut = [half(pod_r - 2.6, pod_lid_h - 1.4, -eps), T(cyl(4 + 2 * eps, pod_r - 2.6), 0, 0, -4)];
  for (let x = -6; x <= 6; x += 4) cut.push(T(box([2, 14, 20]), x - 1, -7, 0.8));
  return U([half(pod_r, pod_lid_h, 0), T(cyl(3.5 + eps, pod_r - pod_t - 0.2), 0, 0, -3.5)]).subtract(U(cut));
}
const ring = () => cyl(ring_h, (spk_d + gap) / 2).subtract(T(cyl(ring_h + 2, ring_d / 2 + gap), 0, 0, -1));
const win = () => box([win_w + 6, win_hh + 6, win_t]);

// ---- dựng, kiểm tra, xuất ----
const A = {body: body(), face: face(), pit: pit(), arm_l: armL(), foot_l: footL(), deck: deck(), base: base(), win: win(), ring: ring(), pod: pod(), pod_lid: podLid()};
A.arm_r = mir(A.arm_l); A.foot_r = mir(A.foot_l);
if (use_hair) A.hair = hair();
let bad = 0, total = 0;
const dir = path.join(here, 'stl'); fs.mkdirSync(dir, {recursive: true});
for (const [n, m] of Object.entries(A)) {
  const b = m.boundingBox(), comp = m.decompose().filter(c => c.volume() > 0.01).length, v = m.volume() / 1000;
  total += v;
  const ok = m.status().value === 0 && comp === 1;
  if (!ok) bad++;
  console.log(`${n.padEnd(7)} ${[0, 1, 2].map(i => (b.max[i] - b.min[i]).toFixed(1)).join(' x ')} mm  ${(v * 1.27).toFixed(1)} g  khoi=${comp} ${ok ? 'ok' : 'LOI ' + m.status().value}`);
  const mesh = T(m, -(b.min[0] + b.max[0]) / 2, -(b.min[1] + b.max[1]) / 2, -b.min[2]).getMesh();
  const tri = mesh.triVerts, vp = mesh.vertProperties, np = mesh.numProp, buf = Buffer.alloc(84 + tri.length / 3 * 50);
  buf.writeUInt32LE(tri.length / 3, 80);
  for (let t = 0; t < tri.length / 3; t++) {
    const p = [0, 1, 2].map(k => [0, 1, 2].map(c => vp[tri[3 * t + k] * np + c]));
    const u = p[1].map((x, c) => x - p[0][c]), w = p[2].map((x, c) => x - p[0][c]);
    const nn = [u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]], l = Math.hypot(...nn) || 1;
    [...nn.map(x => x / l), ...p.flat()].forEach((x, c) => buf.writeFloatLE(x, 84 + t * 50 + c * 4));
  }
  fs.writeFileSync(path.join(dir, n + '.stl'), buf);
}
console.log('Tổng in đặc khoảng', (total * 1.27).toFixed(0), 'g PETG');

// vị trí lắp ráp
const zB = base_h + deck_t;
const Q = {base: A.base, deck: T(A.deck, 0, 0, base_h), body: T(A.body, 0, 0, zB), face: T(A.face.rotate([90, 0, 0]), 0, face_y, zB),
  pit: T(A.pit.rotate([90, 0, 0]), 0, face_y + wall + pit_lip_t, pit_z + zB),
  ring: T(A.ring, spk_pos[0], spk_pos[1], floor_t + 0.05),
  win: T(A.win.rotate([90, 0, 0]), -(win_w + 6) / 2, front_y + base_wall + win_t, disp_z - win_hh / 2 - 3)};
for (const n of ['arm_l', 'arm_r', 'foot_l', 'foot_r']) Q[n] = T(A[n], 0, 0, zB);
if (A.hair) Q.hair = T(A.hair, 0, 0, zB);
// linh kiện (kích thước giả định)
const bx = (a, b, c, d, e, f) => T(box([b - a, d - c, f - e]), a, c, e);
const ez = floor_t + esp_lift + 0.05, ey = esp_back - esp_l;
Object.assign(Q, {'~loa28': T(cyl(12, ring_d / 2), spk_pos[0], spk_pos[1], floor_t + 0.05),
  '~esp': U([bx(esp_x, esp_x + esp_t, ey, esp_back, ez, ez + esp_w), bx(esp_x + esp_t, esp_x + esp_t + 3.4, ey + 0.5, esp_back, ez + 4, ez + 24)]),
  '~chan_esp': U([0, 1].map(i => bx(esp_x - 16.5, esp_x, ey + 2, esp_back - 1, ez + (i ? esp_w - 2.6 : 0), ez + (i ? esp_w : 2.6)))),
  '~usb': bx(esp_x + esp_t - 2, esp_x + esp_t + 5.2, esp_back + 1.5, esp_back + 30, ez + 2, ez + 26),
  '~man_hinh': bx(-21, 21, front_y + 9, front_y + 10.6, 17, 41), '~chu_so': bx(-15.5, 15.5, front_y + 3, front_y + 9, 22, 36),
  '~day_man_hinh': bx(-21, -10, front_y + 10.6, front_y + 28, 19, 40),
  '~max': bx(-mod_x - 9.5, -mod_x + 9.5, mod_y - 9, mod_y + 9, 2.05, 30), '~mosfet': bx(-23.2, 10.8, 3.2, 21.2, 2.05, 30),
  '~wago': bx(-26, 4, 22, 40.7, 2.05, 36), '~nut': Rz(T(xcyl(27, 9.8, 32), 24, 0, btn_z), btn_a),
  '~mic': Rz(T(xcyl(22, 14, 32), 25.5, 0, mic_z), mic_a),
  '~led': T(cyl(post_h, post_r + 3).subtract(T(cyl(99, post_r + 0.05), 0, 0, -1)), 0, 0, zB)});
const k = Object.keys(Q);
for (let i = 0; i < k.length; i++) for (let j = i + 1; j < k.length; j++) {
  const v = Q[k[i]].intersect(Q[k[j]]).volume();
  if (v > 0.5 && !(k[i] === '~loa28' && k[j] === 'ring')) { bad++; console.log('VA CHAM', k[i], k[j], v.toFixed(2), 'mm3'); }
}
// loa 40mm thay cho vòng đệm + loa 28mm
const big = T(U([cyl(6, 20), cyl(16, 15)]), spk_pos[0], spk_pos[1], floor_t + 0.05);
for (const n of k) if (n !== 'ring' && n !== '~loa28') { const v = Q[n].intersect(big).volume(); if (v > 0.5) { bad++; console.log('LOA 40 VA CHAM', n, v.toFixed(2)); } }
// vỏ cảm biến: lắp thử với mạch SHT30 và đầu Dupont
const sp = {pod: A.pod, pod_lid: A.pod_lid.mirror([0, 0, 1]), sht: bx(-8, 8, -6.5, 6.5, 5.4, 7), chan: bx(-5.2, 5.2, -1.3, 1.3, 7.05, pod_h + 6), cap: T(cyl(60, cable_d / 2 - 0.05), 0, pod_r + cable_d / 2 + 1.2, -20)};
for (const a of Object.keys(sp)) for (const b of Object.keys(sp)) if (a < b) { const v = sp[a].intersect(sp[b]).volume(); if (v > 0.5) { bad++; console.log('VA CHAM', a, b, v.toFixed(2)); } }
const all = U(k.filter(n => n[0] !== '~').map(n => Q[n])).boundingBox();
console.log('Lắp xong', [0, 1, 2].map(i => (all.max[i] - all.min[i]).toFixed(1)).join(' x '), 'mm;', bad ? bad + ' LỖI' : 'không lỗi');
process.exit(bad ? 1 : 0);

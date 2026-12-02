#pragma once
// Sinh bởi tools/cry_train/train.py, đừng sửa tay.
// Dữ liệu (khóc/khác): bcd/Baby laugh 0/108, bcd/Crying baby 68/0, donateacry 457/0, esc50/crying_baby 40/0, esc50/khac 0/1960, librispeech 0/489
// Kiểm tra chéo 5 phần theo nhóm: AUC 0.921, báo khóc 56% đoạn khóc 15-20 giây
// Báo nhầm mỗi giờ: am_to 10.63, cuoi 62.22, noi 1.18 (noi: tiếng nói/TV/bản ghi riêng; am_to: âm to ESC-50; cuoi: bé cười)
// Thứ tự: tỉ lệ khung đủ to, trung bình f[0..9], độ lệch f[0], độ lệch f[9], chuỗi cao độ khóc, hằng số
static const float CRY_B[15] = {1.157816f, 2.765892f, 3.600232f, 0.618512f, 0.034337f, 0.672513f, 0.052557f, 0.526708f, 0.385103f, 0.126374f, 0.274296f, 9.195560f, 0.481224f, 4.368839f, -3.504429f};
static const float CRY_THRESHOLD = 2.0000f;

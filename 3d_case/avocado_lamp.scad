// Đèn ngủ bé bơ + đế chứa mạch Baby Monitor (OpenSCAD). Đơn vị: mm
// Bản cắm dây Ø104 x 139 mm (có tóc: 153): ESP32-S3-DevKitC, MAX98357A, mic INMP441, loa 28 hoặc 40mm, số LED TM1637
// KÍCH THƯỚC MODULE LÀ GIẢ ĐỊNH, đo hàng thật rồi sửa trước khi in
// Chọn part bên dưới, nhấn F6 rồi xuất từng file STL.
//   "assembly" xem lắp ráp | "body" thân | "pit" hột | "deck" mặt đế | "base" đế
//   "pod" vỏ hột bơ chứa SHT30 kẹp trên dây nguồn | "pod_lid" nắp thoáng
//   "ring" vòng đệm loa 28mm trong ổ loa 40mm
//   "hair" tóc cuống lá | "win" tấm che số (nhựa sáng, mỏng) | "face" mặt kem | "arm_l" "arm_r" tay | "foot_l" "foot_r" chân
//   "check_*"  vùng giao giữa 2 chi tiết, phải rỗng
part = "assembly";
use <fonts/DejaVuSans-Bold.ttf>   // font có dấu tiếng Việt, dùng chung với make_stl.mjs

$fn  = 96;
wall = 1.6;      // thành thân đèn, đủ mỏng để xuyên sáng
gap  = 0.3;      // khe hở lắp ghép
eps  = 0.01;

// Thân quả bơ (mặt trước hướng -Y, phẳng như quả bơ bổ đôi)
big_r  = 36.5;  big_z = 24;
top_r  = 18;    top_z = 74;
face_y = -14.5;

// Hột
pit_r = 14.5;  pit_h = 9.5;  pit_z = 29;
pit_lip = 2.5; pit_t = 1.6;  pit_lip_t = 1.2;

// Mặt nhân vật: tấm kem dán lên mặt phẳng trước; đổi sợi nhựa nâu đậm ở lớp z = face_t
face_t = 1.2; face_in = 2.6; feat_t = 0.8;
eye_x = 8.6; eye_z = 59; eye_r = 4.3; eye_w = 1.8;
nose_z = 55; nose_d = 2.4;
mouth_z = 53.6; mouth_r = 4.6; mouth_w = 1.6;

// Tay, chân (bên -X, bên kia lấy đối xứng)
arm_r = 4.5; hand_r = 5;
shoulder = [-32, -2.7, 41]; elbow = [-32.5, -12, 35]; hand = [-22.5, -18.5, 30.5];
peg_d = 4;                             // chốt tay, xuyên vào lỗ trên thân
foot_pos = [-12, -22.5, 1.3]; foot_size = [7.3, 10, 7.5]; foot_screw = [-12, -25];

// Trang trí
use_hair = false;                      // true: có tóc cuống lá (cao thêm 14mm)
lash_w = 1.1; cheek_x = 15; cheek_z = 53.5; cheek_r = 2.8;
leaf = [11.5, 6.5, 2.4];               // nửa kích thước lá; cả khối tóc rộng hơn 40mm
grass_r = 4.5; grass_at = 47;

// Đế: mặt trước phẳng để gắn màn hình số
base_r1 = 52; base_r2 = 51; base_h = 44;
base_wall = 2; floor_t = 2; front_y = -46;
deck_t = 3;  lip_h = 6;  lip_t = 2;  lip_screw_z = 3.5;   // 2 vít M3 giữ thân vào gờ
boss_r = 47; boss_angles = [0, 90, 188, 238, 302];   // 5 vít M3 x 10mm bắt mặt đế vào đế
boss_hole = 3.4; boss_pilot = 2.5;                  // vít M3: lỗ xuyên, lỗ mồi (tự ăn ren); dùng cho cả 2 vít thân
post_r = 7;  post_t = 2;  post_h = 56;              // trụ quấn 0,3m LED bản 8mm

// Linh kiện: ĐO LẠI hàng thật trước khi in
spk_d = 40;  spk_pos = [-13, -19];     // ổ loa 40mm (vành dày ≤6, nam châm ≤30 x 16mm), hướng xuống
ring_d = 28; ring_h = 4;               // loa đang dùng: 28mm, đặt trong vòng đệm "ring"
// ESP32-S3-DevKitC đứng trên cạnh dài, chân cắm quay vào giữa, USB-C quay ra sau
esp_l = 63.5; esp_w = 28; esp_t = 1.6; // bản sao có loại dài 57, hãng gốc khoảng 70
esp_x = 29.5; esp_back = 33; esp_lift = 2;   // mặt có chân, đầu USB, cách sàn
esp_comp = 4.4;                        // linh kiện mặt ngoài cao nhất + khe
usb_w = 12;  usb_h = 26;               // cửa chung cho cả 2 cổng USB-C (đứng)
usb_z = floor_t + esp_lift + esp_w/2;
disp_w = 42; disp_hh = 24; disp_z = 29; // PCB TM1637, tâm cao disp_z
win_w = 32;  win_hh = 16; win_t = 0.8; // cửa sổ số
mod_l = 19; mod_w = 18; mod_x = 34; mod_y = 11;  // khay MAX98357A (bên -X)
mic_a = 206; mic_z = 30;               // lỗ mic, xa loa
btn_a = 68;  btn_z = 17; btn_d = 10.3; // nút phụ 10mm phía sau, nằm giữa 2 hàng chân ESP32
vent_angles = [-24, -18, -12, 12, 18, 24, 156, 162, 168, 174];
// Chỗ chạm trên hông phải đế: dấu khắc chìm ngoài vách, miếng đồng 18 x 18mm dán vào hốc mặt trong ngay sau dấu.
// Hốc làm vách mỏng từ 2 còn 1,2mm cho nhạy; chỗ khắc mỏng nhất còn khoảng 0,8mm.
touch_a = 16; touch_z = 31; touch_d = 12; touch_dep = 0.4;
pad_w = 19; pad_h = 19; pad_dep = 0.8;   // hốc dán đồng (đồng 18 x 18)
// Chữ khắc chìm dưới đáy đế; lật đèn ra trước (mặt trước lên trên) là đọc được
gift_lines = ["Tặng con", "Đàm Đức Bảo", "Ngủ ngon nhé", "Bố mẹ - 12/2026"];
gift_y = [1, 14, 26, 37]; gift_size = [8, 8, 7, 5]; gift_dep = 0.6;
// 4 chân cao su (cao từ 5mm) dán ở: [±32, -24] và [±35, 23], tránh lỗ loa, chữ và mép đế
// Vỏ cảm biến: SHT30 nằm ngang trục, đầu Dupont dọc trục, kẹp trên cáp USB
pod_r = 13; pod_h = 30; pod_t = 1.4;  pod_tail = 8.5; pod_lid_h = 8;
pod_in = 7.6;                          // gờ chặn mạch SHT30 (mạch khoảng 16 x 13)
cable_d = 4.2;                         // cáp USB: ĐO LẠI
sht_z = 33; sht_w = 13; sht_h = 5;     // khe dây cảm biến, ngay trên cổng USB
grass_skip = [0, 60, 90, 120, 188];    // chừa chỗ vít nắp và đường tua vít bắt thân

module egg(o = 0) {                    // o: thụt vào so với mặt ngoài
    intersection() {
        hull() {
            translate([0, 0, big_z]) sphere(big_r - o);
            translate([0, 0, top_z]) sphere(top_r - o);
        }
        translate([-100, face_y + o, 0]) cube([200, 200, 200]);
    }
}

module body() {
    difference() {
        egg();
        translate([0, 0, -eps]) egg(wall);      // ruột rỗng, hở đáy
        // lỗ hột
        translate([0, face_y - 1, pit_z]) rotate([-90, 0, 0])
            cylinder(h = wall + 2, r = pit_r + gap);
        // 2 lỗ vít M3 giữ thân vào gờ của mặt đế, phía sau
        for (a = [60, 120]) rotate([0, 0, a]) translate([20, 0, lip_screw_z])
            rotate([0, 90, 0]) cylinder(h = 30, d = boss_hole, $fn = 24);
        // lỗ vít M2.5 giữ tóc, bắt từ trong ra
        if (use_hair) translate([0, 0, top_z]) cylinder(h = 30, d = 2.8, $fn = 24);
        // lỗ chốt tay
        for (s = [-1, 1]) translate([s*20, shoulder[1], shoulder[2]]) rotate([0, s*90, 0])
            cylinder(h = 30, d = peg_d + gap, $fn = 32);
    }
}

// ---- Nhân vật ----
// Mặt kem, nằm trong XY (Y là chiều cao), in ngửa; mắt mũi miệng liền khối, không rời
module arc2d(ra, w, a0, a1, n = 24) for (i = [0 : n - 1]) hull()
    for (k = [i, i + 1]) let (a = a0 + (a1 - a0)*k/n)
        translate([ra*cos(a), ra*sin(a)]) circle(d = w, $fn = 20);

module face_2d() difference() {            // mặt cắt của egg tại face_y
    offset(delta = -face_in) intersection() {
        hull() {
            translate([0, big_z]) circle(r = sqrt(big_r*big_r - face_y*face_y));
            translate([0, top_z]) circle(r = sqrt(top_r*top_r - face_y*face_y));
        }
        translate([-100, 0]) square([200, 200]);
    }
    translate([0, pit_z]) circle(r = pit_r + gap);
}

// Tóc: cuống và hai lá, một khối liền; nên in TPU mềm để không gãy
module hair() difference() {
    union() {
        translate([0, 0, top_z + top_r - 4]) cylinder(h = 6, r1 = 7.5, r2 = 4);
        hull() { translate([0, 0, 93]) sphere(3.4); translate([0.5, 0, 99]) sphere(2.8); }
        hull() { translate([0.5, 0, 99]) sphere(2.8); translate([3.5, 0, 104]) sphere(2.3); }
        translate([-10, 0, 97.5]) rotate([0, 22, 0])  scale(leaf) sphere(1);
        translate([11, 0, 98.5])  rotate([0, -28, 0]) scale(leaf) sphere(1);
    }
    egg(-0.15);
    translate([0, 0, 88]) cylinder(h = 11, d = 2.1, $fn = 24);
}

module lashes() for (s = [-1, 1]) for (a = [[200, 0], [232, 1]]) let (
        k = s > 0 ? 540 - a[0] : a[0],
        x = s*eye_x + eye_r*cos(k), y = eye_z + eye_r*sin(k))
    hull() {
        translate([x, y]) circle(d = lash_w, $fn = 16);
        translate([x + s*1.7, y - 1.5]) circle(d = lash_w, $fn = 16);
    }

module face() {
    difference() {
        linear_extrude(face_t) face_2d();
        // má: lõm 0,4mm để tô hồng
        for (s = [-1, 1]) translate([s*cheek_x, cheek_z, face_t - 0.4]) cylinder(h = 1, r = cheek_r);
    }
    translate([0, 0, face_t - eps]) linear_extrude(feat_t) {
        lashes();
        for (s = [-1, 1]) translate([s*eye_x, eye_z]) arc2d(eye_r, eye_w, 200, 340); // mắt nhắm
        translate([0, nose_z]) scale([1.3, 1]) circle(d = nose_d, $fn = 24);        // mũi
        translate([0, mouth_z]) arc2d(mouth_r, mouth_w, 220, 320);                  // miệng
    }
}

// Khoét chỗ tay/chân áp vào thân và tấm mặt
module fit_cut() {
    egg(-0.15);
    translate([0, face_y + 0.1, 0]) rotate([90, 0, 0])
        linear_extrude(face_t + 0.2) offset(delta = face_in) face_2d();
}

module arm_l() {                           // tay ôm hột
    difference() {
        union() {
            hull() { translate(shoulder) sphere(arm_r); translate(elbow) sphere(arm_r); }
            hull() { translate(elbow) sphere(arm_r); translate(hand) sphere(hand_r); }
        }
        fit_cut();
    }
    // chốt xuyên thân: dán keo, rồi gia nhiệt chồn đầu chốt từ bên trong
    translate([-34, shoulder[1], shoulder[2]]) rotate([0, 90, 0])
        cylinder(h = 7, d = peg_d, $fn = 32);
}
module arm_r_part() mirror([1, 0, 0]) arm_l();

module foot_l() difference() {             // chân ngồi trên mặt đế
    intersection() {
        translate(foot_pos) scale(foot_size) sphere(1);
        translate([-100, -100, 0]) cube([200, 200, 100]);
    }
    fit_cut();
    translate([foot_screw[0], foot_screw[1], -1]) cylinder(h = 6, d = 2.1, $fn = 24);
}
module foot_r() mirror([1, 0, 0]) foot_l();

// Hột: in úp vành xuống bàn, dán vào từ bên trong thân
module pit() {
    R  = (pit_r*pit_r + pit_h*pit_h) / (2*pit_h);
    z0 = wall + pit_lip_t + face_t;
    module cap(r) intersection() {
        translate([0, 0, pit_h - R]) sphere(r);
        translate([-50, -50, 0]) cube([100, 100, 50]);
    }
    difference() {
        union() {
            cylinder(h = pit_lip_t, r = pit_r + pit_lip);
            cylinder(h = z0, r = pit_r);
            translate([0, 0, z0 - eps]) cap(R);
        }
        translate([0, 0, -eps]) cylinder(h = z0 + 2*eps, r = pit_r - pit_t);
        translate([0, 0, z0 - eps]) cap(R - pit_t);
    }
}

module lip_2d(o) offset(delta = -o) projection(cut = true)
    translate([0, 0, -eps]) egg(wall);

module front_cut(d = 0) translate([-100, front_y + d - 100, -1]) cube([200, 100, 300]);

// Mặt đế: nắp của hộp mạch, gờ cắm thân đèn, trụ quấn LED
module deck() {
    difference() {
        union() {
            difference() { cylinder(h = deck_t, r = base_r2); front_cut(); }
            // viền cỏ, chừa chỗ vít, chân và mặt trước
            for (a = [-24 : 12 : 204]) if (min([for (g = grass_skip) abs(a - g)]) > 8.5)
                rotate([0, 0, a]) translate([grass_at, 0, 2]) intersection() {
                    sphere(grass_r - (abs(a) % 24 == 0 ? 0 : 0.9), $fn = 40);
                    translate([-10, -10, -2]) cube([20, 20, 20]);
                }
            translate([0, 0, deck_t - eps]) linear_extrude(lip_h)
                difference() { lip_2d(gap); lip_2d(gap + lip_t); }
            translate([0, 0, deck_t - eps]) cylinder(h = post_h, r = post_r);
        }
        translate([0, 0, -1]) cylinder(h = post_h + 10, r = post_r - post_t);
        translate([0, -2, deck_t + 0.5]) cube([post_r + 2, 4, 7]);   // khe luồn dây
        for (a = boss_angles) rotate([0, 0, a]) translate([boss_r, 0, -1])
            cylinder(h = 10, d = boss_hole, $fn = 24);
        for (s = [-1, 1]) translate([s*foot_screw[0], foot_screw[1], -1])
            cylinder(h = 10, d = 2.8, $fn = 24);
        for (a = [60, 120]) rotate([0, 0, a]) translate([15, 0, deck_t + lip_screw_z])
            rotate([0, 90, 0]) cylinder(h = 30, d = boss_pilot, $fn = 24);
    }
}

module base() {
    difference() {
        difference() { cylinder(h = base_h, r1 = base_r1, r2 = base_r2); front_cut(); }
        difference() {
            translate([0, 0, floor_t])
                cylinder(h = base_h, r1 = base_r1 - base_wall, r2 = base_r2 - base_wall);
            front_cut(base_wall);
        }
        // cửa sổ số LED ở mặt trước
        translate([-win_w/2, front_y - 1, disp_z - win_hh/2]) cube([win_w, base_wall + 2, win_hh]);
        // lưới loa ở đáy (dán chân cao su cao từ 5mm để thoát âm)
        for (r = [0, 5, 10]) for (i = [0 : max(0, r - 1)])
            translate([spk_pos[0], spk_pos[1], -1]) rotate([0, 0, i * 360 / max(1, r)])
                translate([r, 0, 0]) cylinder(h = 10, d = 2.5, $fn = 16);
        // USB-C phía sau
        translate([esp_x + esp_t + 1.6 - usb_w/2, esp_back, usb_z - usb_h/2]) cube([usb_w, 22, usb_h]);
        // khe dây SHT30 (lọt đầu Dupont), nút phụ, lỗ mic
        translate([esp_x + esp_t + 1.6 - sht_w/2, esp_back, sht_z]) cube([sht_w, 22, sht_h]);
        rotate([0, 0, btn_a]) translate([43, 0, btn_z]) rotate([0, 90, 0]) cylinder(h = 14, d = btn_d, $fn = 32);
        rotate([0, 0, mic_a]) translate([43, 0, mic_z]) rotate([0, 90, 0]) cylinder(h = 14, d = 2.2, $fn = 20);
        // khe thoáng hai bên
        for (a = vent_angles) rotate([0, 0, a])
            translate([45, -1, 8]) cube([12, 2, 12]);
        // dấu chỗ chạm: vòng tròn và chấm giữa, khắc chìm
        rotate([0, 0, touch_a]) translate([base_r1 - touch_z * (base_r1 - base_r2) / base_h - touch_dep, 0, touch_z])
            rotate([0, 90, 0]) {
                difference() { cylinder(h = 5, d = touch_d, $fn = 48); translate([0, 0, -1]) cylinder(h = 7, d = touch_d - 2.4, $fn = 48); }
                cylinder(h = 5, d = 3, $fn = 24);
            }
        // hốc dán miếng đồng ở mặt trong, theo đúng độ cong của vách
        touch_pad();
        // chữ dưới đáy
        for (i = [0 : len(gift_lines) - 1]) translate([0, gift_y[i], -1]) mirror([0, 1, 0])
            linear_extrude(1 + gift_dep) text(gift_lines[i], size = gift_size[i], font = "DejaVu Sans:style=Bold",
                                              halign = "center", valign = "center");
    }
    // trụ bắt vít mặt đế, gắn liền vách
    intersection() {
        cylinder(h = base_h, r1 = base_r1, r2 = base_r2);
        for (a = boss_angles) rotate([0, 0, a]) translate([boss_r, 0, 0]) difference() {
            union() { cylinder(h = base_h, r = 3.2); translate([0, -3.2, 0]) cube([6, 6.4, base_h]); }
            translate([0, 0, base_h - 12]) cylinder(h = 13, d = boss_pilot, $fn = 24);
        }
    }
    // vành giữ loa
    translate([spk_pos[0], spk_pos[1], floor_t - eps]) difference() {
        cylinder(h = 4, d = spk_d + 2*gap + 3);
        translate([0, 0, -1]) cylinder(h = 10, d = spk_d + 2*gap);
    }
    esp_holder();
    // khung khay MAX98357A; MOSFET dán băng keo 2 mặt bên +X
    translate([-mod_x, mod_y, floor_t - eps]) difference() {
        translate([-mod_l/2 - gap - 1, -mod_w/2 - gap - 1, 0]) cube([mod_l + 2*gap + 2, mod_w + 2*gap + 2, 2]);
        translate([-mod_l/2 - gap, -mod_w/2 - gap, -1]) cube([mod_l + 2*gap, mod_w + 2*gap, 10]);
    }
}

module touch_pad() {
    half = pad_w / 2 / (base_r1 - base_wall) * 180 / PI;
    z0 = touch_z - pad_h / 2;
    k = (base_r1 - base_r2) / base_h;   // vách hơi côn
    intersection() {
        translate([0, 0, z0]) cylinder(h = pad_h, r1 = base_r1 - base_wall - (z0 - floor_t) * k + pad_dep,
                                      r2 = base_r1 - base_wall - (z0 + pad_h - floor_t) * k + pad_dep, $fn = 360);
        rotate([0, 0, touch_a - half]) translate([0, 0, z0 - 1]) cube([100, 100, pad_h + 2]);
        rotate([0, 0, touch_a + half - 90]) translate([0, 0, z0 - 1]) cube([100, 100, pad_h + 2]);
    }
}

// Giá ESP32: bệ kê, vách chặn đầu trước có mấu giữa hai hàng chân, 2 trụ chặn mặt ngoài, gờ thấp đầu sau.
// Lắp xong chấm keo nến ở hai góc.
module esp_holder() translate([0, 0, floor_t - eps]) {
    y0 = esp_back - esp_l;
    translate([esp_x - 0.4, y0, 0]) cube([esp_t + 0.8, esp_l, esp_lift]);
    translate([esp_x - 1.9, y0 - gap - 1.8, 0]) cube([esp_t + 3.8, 1.8, esp_lift + esp_w - 6]);
    translate([esp_x - 1.9, y0 - gap - eps, esp_lift + 6]) cube([1.6, 1.5, esp_w - 12]);
    for (y = [y0 + 6, esp_back - 22]) {
        translate([esp_x + esp_t + esp_comp, y, 0]) cube([1.8, 5, 20]);
        translate([esp_x, y, 0]) cube([esp_t + esp_comp + 1, 5, esp_lift - 0.4]);
    }
    translate([esp_x - 0.4, esp_back + gap, 0]) cube([esp_t + 0.8, 1.8, esp_lift + 1.2]);
}

// Vỏ hột bơ: in miệng xuống bàn. Gờ trong chặn mạch, đuôi luồn dây, kẹp chữ C ôm cáp.
module pod() difference() {
    union() {
        hull() {
            cylinder(h = 12, r = pod_r);
            translate([0, 0, pod_h - 1]) cylinder(h = 1, r = pod_tail);
        }
        difference() {
            union() {
                translate([0, pod_r + cable_d/2 + 1.2, 0]) cylinder(h = 12, d = cable_d + 3.2, $fn = 40);
                translate([-3, pod_r - 2, 0]) cube([6, 4, 12]);
            }
            translate([0, pod_r + cable_d/2 + 1.2, -1]) cylinder(h = 14, d = cable_d, $fn = 40);
            translate([-cable_d*0.36, pod_r + cable_d/2 + 1.2, -1]) cube([cable_d*0.72, 10, 14]);
        }
    }
    difference() {
        translate([0, 0, -eps]) hull() {
            cylinder(h = 12, r = pod_r - pod_t);
            translate([0, 0, pod_h - pod_t - 1]) cylinder(h = 1, r = pod_tail - pod_t);
        }
        for (a = [45 : 90 : 315]) rotate([0, 0, a]) hull() {      // gờ, vát 45 độ để in không cần support
            translate([pod_r - pod_t, -1, 4.4]) cube([0.5, 2, 9]);
            translate([pod_in, -1, 8.4]) cube([0.5, 2, 5]);
        }
    }
    translate([-5.75, -2, pod_h - 4]) cube([11.5, 4, 8]);         // lỗ đuôi lọt đầu Dupont 4 chân
    for (a = [0 : 45 : 315]) if (a != 90) rotate([0, 0, a]) translate([pod_r - 4, -1, 6]) cube([8, 2, 8]);
}
module pod_lid() difference() {
    union() {
        intersection() {
            scale([1, 1, pod_lid_h/pod_r]) sphere(pod_r);
            translate([-20, -20, 0]) cube([40, 40, 40]);
        }
        translate([0, 0, -3.5]) cylinder(h = 3.5 + eps, r = pod_r - pod_t - 0.2);
    }
    intersection() {
        scale([1, 1, (pod_lid_h - 1.4)/(pod_r - 2.6)]) sphere(pod_r - 2.6);
        translate([-20, -20, -eps]) cube([40, 40, 40]);
    }
    translate([0, 0, -4]) cylinder(h = 4 + 2*eps, r = pod_r - 2.6);
    for (x = [-6 : 4 : 6]) translate([x - 1, -7, 0.8]) cube([2, 14, 20]);
}

// Vòng đệm: bỏ ra khi đổi sang loa 40mm
module ring() difference() {
    cylinder(h = ring_h, d = spk_d + gap);
    translate([0, 0, -1]) cylinder(h = ring_h + 2, d = ring_d + 2*gap);
}

// Tấm che số: dán từ trong, nhựa sáng (kem/đỏ trong); in nằm
module win() cube([win_w + 6, win_hh + 6, win_t]);

module pit_placed()
    translate([0, face_y + wall + pit_lip_t, pit_z]) rotate([90, 0, 0]) pit();

if (part == "body") body();
else if (part == "pit") pit();
else if (part == "deck") deck();
else if (part == "base") base();
else if (part == "win") win();
else if (part == "ring") ring();
else if (part == "pod") pod();
else if (part == "pod_lid") pod_lid();
else if (part == "hair") hair();
else if (part == "face") face();
else if (part == "arm_l") arm_l();
else if (part == "arm_r") arm_r_part();
else if (part == "foot_l") foot_l();
else if (part == "foot_r") foot_r();
else if (part == "check_body_deck") intersection() { translate([0, 0, deck_t + eps]) body(); deck(); }
else if (part == "check_body_pit")  intersection() { body(); translate([0, eps, 0]) pit_placed(); }
else if (part == "check_deck_pit")  intersection() { translate([0, 0, deck_t]) pit_placed(); deck(); }
else if (part == "check_body_arm")  intersection() { body(); arm_l(); }
else {
    color("SaddleBrown") base();
    color("DarkRed") translate([-(win_w + 6)/2, front_y + base_wall + win_t, disp_z - win_hh/2 - 3])
        rotate([90, 0, 0]) win();
    translate([0, 0, base_h]) color("OliveDrab") deck();
    translate([0, 0, base_h + deck_t]) {
        color("YellowGreen") body();
        color("Peru") pit_placed();
        color("Ivory") translate([0, face_y, 0]) rotate([90, 0, 0]) face();
        if (use_hair) color("ForestGreen") hair();
        color("OliveDrab") { arm_l(); arm_r_part(); foot_l(); foot_r(); }
    }
}

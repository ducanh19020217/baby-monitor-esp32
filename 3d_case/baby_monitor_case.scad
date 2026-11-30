// Mẫu vỏ hộp bo tròn cho Baby Monitor ESP32 (OpenSCAD)
// Mở bằng phần mềm OpenSCAD (miễn phí), nhấn F6 để render và xuất file .STL

$fn = 40;

// Kích thước hộp (mm) - điều chỉnh theo kích thước mạch thực tế khi lắp
box_w = 115;
box_d = 85;
box_h = 42;
wall  = 2.4;
corner_r = 8;

module rounded_box(w, d, h, r) {
    hull() {
        for (x = [r, w - r])
            for (y = [r, d - r])
                translate([x, y, 0])
                    cylinder(h = h, r = r);
    }
}

// Thân hộp chính
difference() {
    rounded_box(box_w, box_d, box_h, corner_r);
    translate([wall, wall, wall])
        rounded_box(box_w - 2*wall, box_d - 2*wall, box_h, corner_r - wall/2);

    // Lỗ jack nguồn DC 5.5x2.1mm (mặt sau)
    translate([20, box_d + 1, 14])
        rotate([90, 0, 0])
            cylinder(h = wall + 2, d = 8.2);

    // Khe thoáng cho cảm biến SHT30 (cạnh bên, tránh xa mạch hạ áp)
    for (i = [0:3])
        translate([-1, 18 + i*6, 12])
            cube([wall + 2, 3, 14]);

    // Lưới lỗ thoát âm loa 3W (mặt trước)
    for (ix = [0:3])
        for (iz = [0:2])
            translate([box_w/2 - 12 + ix*8, -1, 12 + iz*7])
                rotate([-90, 0, 0])
                    cylinder(h = wall + 2, d = 4);
}

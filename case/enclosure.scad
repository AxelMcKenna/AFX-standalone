// Concept enclosure for AFX Standalone. Millimetres, desk frame:
// X right, Y away from the player, front edge at Y=0.
part = "assembly";
$fn = 48;
W = 212; S = 140; tilt = 12;          // S is the depth along the sloped top
D = S * cos(tilt); front = 28; rear = front + S * sin(tilt);
wall = 2.4; lid_t = 2.6; corner = 6;
// Raspberry Pi Touch Display 2, 7 inch, landscape: 189.32 x 120.24 x 15.
disp = [189.32, 120.24, 15]; active = [154.56, 86.94];
disp0 = [(W - disp[0]) / 2, (S - disp[1]) / 2];
// Pi 5, turned so power and HDMI face the rear wall and USB the left wall.
pi0 = [90.7, D - 3.6]; pi_z = wall + 4; pcb = 1.4;
screws = [for (x = [5.8, W - 5.8], s = [5.8, S - 5.8]) [x, s]];
pi_holes = [for (x = [3.5, 61.5], y = [3.5, 52.5]) [x, y]];

module slope() { translate([0, 0, front]) rotate([tilt, 0, 0]) children(); }
module on_pi() { translate([pi0[0], pi0[1], pi_z]) rotate(180) children(); }
module rounded(w, d, h, r) {
    hull() for (x = [r, w - r], y = [r, d - r]) translate([x, y, 0]) cylinder(r = r, h = h);
}
module above_slope() { slope() translate([-50, -50, 0]) cube([W + 100, S + 100, 120]); }

module shell() {
    difference() {
        rounded(W, D, rear + 5, corner);
        translate([wall, wall, wall]) rounded(W - 2 * wall, D - 2 * wall, rear + 5, corner - wall);
        above_slope();
    }
}
module boss(p) {
    slope() translate([p[0], p[1], -16]) {
        translate([0, 0, 5]) cylinder(d = 7.6, h = 11);
        // Printable 45 degree run-out into the corner, clear of the Pi below.
        hull() {
            translate([0, 0, 5]) cylinder(d = 7.6, h = .1);
            translate([p[0] < W / 2 ? -3.2 : 3.2, p[1] < S / 2 ? -3.2 : 3.2, -1]) cylinder(d = 1, h = .1);
        }
    }
}
// Tabs behind the display. The lid clamps it from the front.
module ledge(left, s) {
    slope() translate([left ? 1.2 : W - 1.2, s, -disp[2] - .3]) mirror([left ? 0 : 1, 0, 0])
        rotate([90, 0, 0]) translate([0, 0, -9])
            linear_extrude(18) polygon([[0, 0], [15, 0], [15, -2], [2, -13], [0, -13]]);
}
module pi_openings() {
    on_pi() {
        translate([11.2 - 6, -12, 0]) cube([12, 14, 7]);                       // USB-C power
        for (x = [25.8, 39.2]) translate([x - 5.5, -12, 0]) cube([11, 14, 7]); // micro HDMI
        translate([80, 10.2 - 8.6, .8]) cube([20, 17.2, 14.8]);                // Ethernet
        for (y = [29.1, 47]) translate([80, y - 7.6, .8]) cube([20, 15.2, 17]); // USB-A pairs
    }
}
module base() {
    difference() {
        union() {
            shell();
            intersection() {
                rounded(W, D, rear + 5, corner);
                union() {
                    for (p = screws) boss(p);
                    for (s = [26, 62]) ledge(true, s);      // stops short of the USB ports
                    for (s = [38, 104]) ledge(false, s);
                }
            }
            on_pi() for (p = pi_holes) translate([p[0], p[1], -4.5]) cylinder(d = 6.2, h = 4.5);
        }
        above_slope();
        for (p = screws) slope() translate([p[0], p[1], -10]) cylinder(d = 2.6, h = 12);
        on_pi() for (p = pi_holes) translate([p[0], p[1], -3.4]) cylinder(d = 2.1, h = 5);
        pi_openings();
        // Air in through the floor and right side, out at the rear.
        for (i = [0:8]) translate([14 + i * 8, D - 52, -1]) rounded(3, 32, 5, 1.4);
        for (i = [0:9]) translate([112 + i * 8, D - 5, 14]) cube([3.2, 10, 20]);
        for (i = [0:7]) translate([W - 5, 58 + i * 8, 11]) cube([10, 3.2, 14]);
        for (x = [16, W - 16], y = [15, D - 15]) translate([x, y, -.1]) cylinder(d = 12.6, h = .9);
    }
}
module lid() {
    difference() {
        rounded(W, S, lid_t, corner);
        // The opening flares so fingers reach controls at the screen edge.
        translate([W / 2, S / 2, 0]) hull() {
            translate([0, 0, -.1]) linear_extrude(.2) square([active[0] + 1, active[1] + 1], center = true);
            translate([0, 0, lid_t]) linear_extrude(.1)
                square([active[0] + 1 + 2 * lid_t, active[1] + 1 + 2 * lid_t], center = true);
        }
        for (p = screws) translate([p[0], p[1], -1]) cylinder(d = 3.4, h = 6);
    }
}
// Bought parts as solid envelopes, for the fit check only.
module display() { slope() translate([disp0[0], disp0[1], -disp[2]]) cube(disp); }
module pi() {
    on_pi() {
        translate([0, 0, 0]) cube([85, 56, pcb]);
        translate([0, 0, pcb]) {
            translate([11.2 - 4.5, -1.2, 0]) cube([9, 7.4, 3.3]);
            for (x = [25.8, 39.2]) translate([x - 3.3, -1.2, 0]) cube([6.6, 7.6, 3.2]);
            translate([66.7, 10.2 - 8, 0]) cube([21.3, 16, 13.5]);
            for (y = [29.1, 47]) translate([70.5, y - 6.6, 0]) cube([17.5, 13.2, 16]);
            translate([7.1, 49.9, 0]) cube([50.8, 5.1, 8.5]);
            translate([5, 6.9, 0]) cube([63.5, 42.5, 13.7 + 1.5]);  // Active Cooler on the SoC
        }
    }
}
module parts() { display(); pi(); }

if (part == "base") base();
if (part == "lid") lid();
if (part == "hit_base") intersection() { base(); parts(); }
if (part == "hit_lid") intersection() { slope() lid(); translate([0, 0, -.01]) parts(); }
if (part == "hit_parts") intersection() { display(); pi(); }
// Same Pi raised until it meets the display: brackets the real clearance.
if (part == "gap3") intersection() { display(); translate([0, 0, 3]) pi(); }
if (part == "gap6") intersection() { display(); translate([0, 0, 6]) pi(); }
if (part == "assembly") { base(); slope() lid(); %parts(); }

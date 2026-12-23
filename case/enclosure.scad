// Enclosure for AFX Standalone, first test print. Millimetres, desk frame:
// X right, Y away from the player, front edge at Y=0.
part = "assembly";
move = [0, 0, 0];                      // offsets the Pi, for the fitting checks
$fn = 48;
W = 212; S = 140; tilt = 12;           // S is the depth along the sloped top
D = S * cos(tilt); front = 32; rear = front + S * sin(tilt);
wall = 2.4; lid_t = 2.6; corner = 6;

// Raspberry Pi Touch Display 2, 7 inch, from the official STEP model (RP-009154).
glass = [189.32, 120.24, .7]; active = [154.56, 86.94];
mount = [140, 70.71]; mount_z = 9.46;  // M2.5, centred on the glass; depth from its front
glass_gap = .3;                        // the brackets hold the glass just off the lid
// A screw may enter the display by at most 3.5 before it meets the panel.
// 3 thick with an M2.5 x 6 screw leaves 0.5 spare.
bracket_t = 3; post_x = 6.8;

// Raspberry Pi 4 Model B (RP-008343), power and HDMI to the rear, USB to the left.
pi0 = [90.7, D - 5.3]; pi_z = wall + 4; pcb = 1.4;
pi_holes = [for (x = [3.5, 61.5], y = [3.5, 52.5]) [x, y]];
usb_c = 11.2; hdmi = [26, 39.5]; usb_a = [9, 27]; ethernet = 45.75;
fan = [125, wall + 22];                // 40 x 40 x 10, on the rear wall
screws = [for (x = [5.8, W - 5.8], s = [5.8, S - 5.8]) [x, s]];

module slope() { translate([0, 0, front]) rotate([tilt, 0, 0]) children(); }
module on_pi() { translate([pi0[0], pi0[1], pi_z]) rotate(180) children(); }
module rounded(w, d, h, r) {
    hull() for (x = [r, w - r], y = [r, d - r]) translate([x, y, 0]) cylinder(r = r, h = h);
}
module above_slope() { slope() translate([-50, -50, 0]) cube([W + 100, S + 100, 120]); }
module on_fan() { translate([fan[0], D, fan[1]]) rotate([90, 0, 0]) children(); }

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
module pi_openings() {
    on_pi() {
        // Wide enough for the plug bodies, because these sockets sit inside the wall.
        translate([usb_c - 6.75, -12, pcb + 1.6 - 4]) cube([13.5, 9.5, 8]);
        for (x = hdmi) translate([x - 5.75, -12, pcb + 1.5 - 4]) cube([11.5, 9.5, 8]);
        translate([80, ethernet - 8.6, .8]) cube([20, 17.2, 14.8]);
        for (y = usb_a) translate([80, y - 7.6, .8]) cube([20, 15.2, 17.4]);
        // Thins the wall outside the USB and Ethernet sockets so plugs seat fully.
        // Its top edge slopes so it prints without support.
        hull() {
            translate([pi0[0] - 1.4, -1.5, -1.5]) cube([5, 58.5, 20.5]);
            translate([pi0[0], -1.5, -1.5]) cube([5, 58.5, 21.9]);
        }
    }
}
module base() {
    difference() {
        union() {
            shell();
            intersection() {
                rounded(W, D, rear + 5, corner);
                for (p = screws) boss(p);
            }
            on_pi() for (p = pi_holes) translate([p[0], p[1], -4.5]) cylinder(d = 6.2, h = 4.5);
        }
        above_slope();
        for (p = screws) slope() translate([p[0], p[1], -10]) cylinder(d = 2.6, h = 12);
        on_pi() for (p = pi_holes) translate([p[0], p[1], -5]) cylinder(d = 2.1, h = 6);
        pi_openings();
        // Air comes in under the Pi, crosses it, and the fan pulls it out at the rear.
        for (i = [0:8]) translate([14 + i * 8, D - 52, -1]) rounded(3, 28, 5, 1.4);
        on_fan() {
            for (x = [-16, 16], y = [-16, 16]) translate([x, y, -1]) cylinder(d = 3.4, h = 5);
            intersection() {
                translate([0, 0, -1]) cylinder(d = 37, h = 5);
                for (i = [-3:3]) translate([i * 5.4 - 1.8, -20, -1]) cube([3.6, 40, 5]);
            }
        }
        for (x = [16, W - 16], y = [15, D - 15]) translate([x, y, -.1]) cylinder(d = 12.6, h = .9);
    }
}
// Prints face down. The posts carry the display brackets.
module lid() {
    difference() {
        union() {
            rounded(W, S, lid_t, corner);
            for (x = [post_x, W - post_x], y = [-1, 1])
                translate([x, S / 2 + y * mount[1] / 2, -mount_z - glass_gap])
                    cylinder(d = 7, h = mount_z + glass_gap + .1);
        }
        // The opening flares so fingers reach controls at the screen edge.
        translate([W / 2, S / 2, 0]) hull() {
            translate([0, 0, -.1]) linear_extrude(.2) square([active[0] + 1, active[1] + 1], center = true);
            translate([0, 0, lid_t]) linear_extrude(.1)
                square([active[0] + 1 + 2 * lid_t, active[1] + 1 + 2 * lid_t], center = true);
        }
        for (p = screws) translate([p[0], p[1], -1]) cylinder(d = 3.4, h = 6);
        for (x = [post_x, W - post_x], y = [-1, 1])
            translate([x, S / 2 + y * mount[1] / 2, -mount_z - glass_gap - 1]) cylinder(d = 2.1, h = 9);
    }
}
// Print two. Joins two display mounts to two lid posts; the recess faces away from the glass.
module bracket() {
    reach = (W - mount[0]) / 2 - post_x;
    difference() {
        union() {
            for (y = [-1, 1] * mount[1] / 2) hull() {
                translate([0, y, 0]) cylinder(d = 8, h = bracket_t);
                translate([reach, y, 0]) cylinder(d = 9, h = bracket_t);
            }
            translate([reach - 4.5, -mount[1] / 2, 0]) cube([9, mount[1], bracket_t]);
        }
        for (x = [0, reach], y = [-1, 1] * mount[1] / 2) translate([x, y, -1]) cylinder(d = 2.9, h = 9);
        for (y = [-1, 1] * mount[1] / 2) translate([0, y, -1]) cylinder(d = 5.4, h = 2.4);
    }
}
module brackets() {
    slope() translate([0, S / 2, -mount_z - glass_gap - bracket_t]) {
        translate([post_x, 0, 0]) bracket();
        translate([W - post_x, 0, 0]) rotate(180) bracket();
    }
}

// Bought parts as solid envelopes, for the fit checks only.
module display() {
    slope() translate([W / 2, S / 2, -glass_gap]) {
        translate([-glass[0] / 2, -glass[1] / 2, -glass[2]]) cube(glass);
        translate([-87.3, -49.9, -5.97]) cube([168.6, 99.8, 5.5]);
        translate([-59, -29, -9.3]) cube([98, 58, 4]);                        // cable channel and board
        for (x = [-37.8, 20.2], y = [-24.5, 24.5]) translate([x, y, -14.96]) cylinder(d = 5, h = 10);
        for (x = [-70, 70], y = [-1, 1] * mount[1] / 2) translate([x - 4.5, y - 7.5, -mount_z + .01]) cube([9, 15, 4]);
    }
}
module pi() {
    translate(move) translate([0, 0, .01]) on_pi() {
        cube([85, 56, pcb]);
        translate([-3, 20, -2.2]) cube([15, 16, 2.2]);                        // SD card
        translate([0, 0, pcb]) {
            translate([usb_c - 4.5, -1.3, 0]) cube([9, 7.5, 3.2]);
            for (x = hdmi) translate([x - 3.6, -1.4, 0]) cube([7.2, 8, 3]);
            translate([50.5, -2.5, 0]) cube([7, 15, 6]);                      // headphone jack, unused
            translate([66.6, ethernet - 8, 0]) cube([21.4, 16, 13.5]);
            for (y = usb_a) translate([70.4, y - 7.3, 0]) cube([17.6, 14.6, 16]);
            translate([7.1, 49.9, 0]) cube([50.8, 5.1, 8.5]);
            translate([7.1, 49.9, 0]) cube([8, 5.1, 16.5]);                   // display power plug
            translate([14.25, 17.5, 0]) cube([30, 30, 17.4]);                 // heatsink, up to 15 tall
            translate([1.4, 17, 0]) cube([4, 22.4, 5.5]);                     // display socket
        }
    }
}
module fan_body() { on_fan() translate([-20, -20, wall + .01]) cube([40, 40, 10]); }
module plugs() {
    on_pi() {
        translate([usb_c - 6.2, -30, pcb + 1.6 - 3.5]) cube([12.4, 28.6, 7]);
        for (x = hdmi) translate([x - 5.25, -30, pcb + 1.5 - 3.5]) cube([10.5, 28.5, 7]);
    }
}
// Room for the ribbon to swing from the Pi up to the display.
module ribbon() {
    hull() {
        on_pi() translate([1, 20, pcb + 5.6]) cube([5, 16, 9]);
        slope() translate([W / 2 - 21, S / 2 - 8, -13.5]) cube([5, 16, 4]);
    }
}

if (part == "base") base();
if (part == "lid") translate([0, S, lid_t]) rotate([180, 0, 0]) lid();        // print orientation
if (part == "bracket") bracket();
// Every check below must come out empty. case/check.sh runs them.
if (part == "hit_base_pi") intersection() { base(); pi(); }
if (part == "hit_base_top") intersection() { base(); union() { display(); brackets(); } }
if (part == "hit_base_lid") intersection() { base(); slope() translate([0, 0, .01]) lid(); }
if (part == "hit_lid_display") intersection() { slope() lid(); display(); }
if (part == "hit_lid_brackets") intersection() { slope() translate([0, 0, .01]) lid(); brackets(); }
if (part == "hit_display_brackets") intersection() { display(); brackets(); }
if (part == "hit_top_pi") intersection() { union() { display(); brackets(); } pi(); }
if (part == "hit_fan") intersection() { fan_body(); union() { base(); display(); brackets(); pi(); } }
if (part == "hit_plugs") intersection() { plugs(); base(); }
if (part == "hit_ribbon") intersection() { ribbon(); union() { base(); brackets(); fan_body(); } }
if (part == "assembly") { base(); slope() lid(); brackets(); %display(); %pi(); %fan_body(); }

// Oszilloskop-Gehaeuse (Lego-kompatibel) fuer AdMer15/OsziProject, Platine "OsziFrontEnd"
// Masse aus OsziFrontEnd.kicad_pcb (Platine 92.57 x 85.44 mm) und MSP2807-Display (86 x 50 mm).
// Export:  openscad -D 'part="box"' -o box.stl oszi_gehaeuse.scad
// part = "box" | "lid" | "button" | "knob" | "post" | "assembly"
part = "assembly";

$fn = 48;

// ---------- Lego-Raster ----------
pitch   = 8.0;      // Noppenabstand
studs   = 13;       // 13 x 13 Noppen
play    = 0.2;      // Lego-Spiel
W       = studs*pitch - play;   // 103.8 mm aussen
stud_d  = 4.8;  stud_h = 1.7;
antistud_d = 4.9;  antistud_depth = 1.8;   // Noppen-Aufnahmen unten (bei Bedarf 4.85..5.0 anpassen)

// ---------- Hoehen (Z ab Gehaeuseunterseite) ----------
floor_t   = 3.0;
pcb_t     = 1.6;
pcb_bot   = 7.3;                 // Platine liegt auf Auflagekante
pcb_top   = pcb_bot + pcb_t;     // 8.9
disp_h    = 16.4;  // Display-Oberkante ueber Platine (Buchsenleiste 8.5 + Stiftleiste 2.5 + PCB 1.6 + LCD ~3.8) -> nachmessen!
lid_t     = 2.0;
H         = 28.8;                // = 3 Lego-Steine hoch, Deckel buendig
lid_under = H - lid_t;           // 26.8
lid_inset = 1.2;   lid_clear = 0.15;

btn_h     = 4.3;   // PTS645Sx43 Tasterhoehe
pot_h     = 5.0;   // ACP CA6 vertikal: Oberkante Rotor ueber Platine -> nachmessen!

// ---------- KiCad -> Gehaeusekoordinaten ----------
function P(kx, ky) = [kx - 73.2, 111.4 - ky];

// Innenraum
cav = [[5.0, 4.3], [98.8, 99.5]];
// Platine (Edge.Cuts 78.98/16.035 .. 171.55/101.475)
pcb0 = P(78.98, 101.475);  pcb1 = P(171.55, 16.035);
ledge_w = 1.2;

// Bauteile
J1  = P(85.95, 80.5);    // BNC CH1
J2  = P(98.45, 94.4);    // BNC CH2
SW1 = P(145.6, 80.4);    // MODE (PA10)
SW2 = P(146.1, 71.6);    // CH   (PA11)
SW3 = P(145.9, 63.6);    // RUN  (PB5)
RV1 = P(146.45, 89.7);   // Poti
USBC_y = P(0, 64.75)[1]; // USB-C (Stromversorgung), linke Wand
NUC_x  = P(130.68, 0)[0];// Nucleo Micro-USB, untere Wand
// Display-Sichtfenster (aktive Flaeche 57.6 x 43.2, mittig im 69.2er Glas angenommen)
win0 = P(101.2 - 0.8, 59.04 + 0.8);  win1 = P(158.8 + 0.8, 15.84 - 0.8);

bnc_hole = 17;         // Stecker-Huelse muss durch
btn_head = 6.0;  btn_hole = 6.6;  btn_shift = -1.0;   // Kopf leicht vom Display weg versetzt
knob_d = 14;  knob_hole = 6.6;
screws = [[3.2, 51.9], [W - 3.2, 51.9]];   // M3-Blechschrauben (oder M2.5) in die Seitenwaende
posts  = [P(81.5, 18.5), P(81.5, 99.0), P(169.0, 99.0), P(169.5, 66.0)];
post_s = 4.0;

module rrect(p0, p1, h, r=1) {
    translate([p0[0]+r, p0[1]+r, 0]) linear_extrude(h)
        offset(r) square([p1[0]-p0[0]-2*r, p1[1]-p0[1]-2*r]);
}

// ================= Unterteil =================
module box() {
    difference() {
        cube([W, W, H]);
        // Innenraum
        translate([cav[0][0], cav[0][1], floor_t]) cube([cav[1][0]-cav[0][0], cav[1][1]-cav[0][1], H]);
        // Deckel-Falz
        translate([lid_inset, lid_inset, lid_under]) cube([W-2*lid_inset, W-2*lid_inset, H]);
        // Lego-Aufnahmen unten
        for (i=[0:studs-1], j=[0:studs-1])
            translate([pitch/2 + i*pitch - play/2, pitch/2 + j*pitch - play/2, -0.01]) cylinder(d=antistud_d, h=antistud_depth);
        // USB-C links
        translate([-1, USBC_y-6, pcb_top+1.6-3.5]) rotate([0,0,0]) cube([cav[0][0]+2, 12, 7]);
        // Nucleo Micro-USB unten (hoch, falls Nucleo gesockelt)
        translate([NUC_x-6, -1, pcb_top+1.0]) cube([12, cav[0][1]+2, 11]);
        // Schraubloecher Deckel
        for (s=screws) translate([s[0], s[1], lid_under-10]) cylinder(d=2.5, h=11);
    }
    // Auflagekante fuer die Platine
    difference() {
        translate([cav[0][0], cav[0][1], 0]) cube([cav[1][0]-cav[0][0], cav[1][1]-cav[0][1], pcb_bot]);
        translate([pcb0[0]+ledge_w, pcb0[1]+ledge_w, -1]) cube([pcb1[0]-pcb0[0]-2*ledge_w, pcb1[1]-pcb0[1]-2*ledge_w, pcb_bot+2]);
        translate([-1, USBC_y-6, pcb_top+1.6-3.5]) cube([cav[0][0]+3, 12, 7]);
    }
}

// ================= Deckel =================
function in_rect(p, a, b, m) = p[0] > a[0]-m && p[0] < b[0]+m && p[1] > a[1]-m && p[1] < b[1]+m;
function near(p, c, r) = norm(p - c) < r;
lbl = [ ["CH1",  [J1[0], J1[1]+bnc_hole/2+3.5], "center"],
        ["CH2",  [J2[0]+bnc_hole/2+2, J2[1]], "left"],
        ["MODE", [SW1[0]+btn_head/2+1.8, SW1[1]+btn_shift], "left"],
        ["CH",   [SW2[0]+btn_head/2+1.8, SW2[1]+btn_shift], "left"],
        ["RUN",  [SW3[0]+btn_head/2+1.8, SW3[1]+btn_shift], "left"],
        ["POT",  [RV1[0]+knob_d/2+2.5, RV1[1]], "left"] ];
function stud_ok(p) =
    !in_rect(p, win0, win1, 4.0) &&
    !near(p, J1, bnc_hole/2+3.4) && !near(p, J2, bnc_hole/2+3.4) &&
    !near(p, RV1, knob_d/2+4.0) &&
    !in_rect(p, [SW1[0]-4, SW1[1]-4.5], [SW3[0]+18, SW3[1]+2.5], 3.0) &&
    !in_rect(p, [RV1[0]+knob_d/2+2, RV1[1]-2.5], [RV1[0]+knob_d/2+14, RV1[1]+2.5], 3.0) &&
    !in_rect(p, [J1[0]-6, J1[1]+bnc_hole/2+1.5], [J1[0]+6, J1[1]+bnc_hole/2+5.5], 3.0) &&
    !in_rect(p, [J2[0]+bnc_hole/2+1, J2[1]-2.5], [J2[0]+bnc_hole/2+12, J2[1]+2.5], 3.0) &&
    !near(p, screws[0], 5.6) && !near(p, screws[1], 5.6);

module lid() {
    L0 = lid_inset + lid_clear;  L1 = W - lid_inset - lid_clear;
    difference() {
        translate([L0, L0, 0]) cube([L1-L0, L1-L0, lid_t]);
        // Sichtfenster mit Fase
        hull() {
            translate([win0[0], win0[1], -0.01]) cube([win1[0]-win0[0], win1[1]-win0[1], 0.01]);
            translate([win0[0]-1.2, win0[1]-1.2, lid_t]) cube([win1[0]-win0[0]+2.4, win1[1]-win0[1]+2.4, 0.01]);
        }
        for (c=[J1,J2]) translate([c[0], c[1], -1]) cylinder(d=bnc_hole, h=lid_t+2);
        for (s=[SW1,SW2,SW3]) translate([s[0]-btn_hole/2, s[1]+btn_shift-btn_hole/2, -1]) cube([btn_hole, btn_hole, lid_t+2]);
        translate([RV1[0], RV1[1], -1]) cylinder(d=knob_hole, h=lid_t+2);
        for (s=screws) { translate([s[0], s[1], -1]) cylinder(d=3.3, h=lid_t+2);
                         translate([s[0], s[1], lid_t-1.6]) cylinder(d1=3.3, d2=6.4, h=1.61); }
        for (p=posts) translate([p[0]-(post_s+0.4)/2, p[1]-(post_s+0.4)/2, -0.01]) cube([post_s+0.4, post_s+0.4, 1.0]);
        for (l=lbl) translate([l[1][0], l[1][1], lid_t-0.6]) linear_extrude(1)
            text(l[0], size=3, font="Liberation Sans:style=Bold", halign=l[2], valign="center");
    }
    for (i=[0:studs-1], j=[0:studs-1]) {
        p = [pitch/2 + i*pitch - play/2, pitch/2 + j*pitch - play/2];
        if (stud_ok(p) && p[0]-stud_d/2 > L0 && p[0]+stud_d/2 < L1 && p[1]-stud_d/2 > L0 && p[1]+stud_d/2 < L1)
            translate([p[0], p[1], lid_t]) cylinder(d=stud_d, h=stud_h);
    }
}

// ================= Tasterkappe (3x drucken, Kopf nach unten) =================
// Stoessel sitzt mittig auf dem Taster, Kopf/Flansch um btn_shift versetzt.
// Stoessel ist auf der Display-Seite abgeflacht (Display-Kante liegt nur ~1.2 mm neben SW3).
module button() {
    flange_t = 1.0;
    head_len = lid_t + 1.5;
    stem_len = (lid_under - flange_t) - (pcb_top + btn_h + 0.2);
    // Kopf (Z=0 = Oberkante Kappe)
    translate([-btn_head/2, -btn_head/2, 0]) cube([btn_head, btn_head, head_len]);
    translate([-11/2, -7.4/2, head_len]) cube([11, 7.4, flange_t]);
    // Stoessel (in Taster-Koordinaten um -btn_shift verschoben)
    translate([0, -btn_shift, head_len + flange_t]) intersection() {
        cylinder(d=3.0, h=stem_len);
        translate([-2, -2, 0]) cube([4, 2 + 0.8, stem_len]);
    }
}

// ================= Poti-Knopf (Kopf nach unten drucken) =================
module knob() {
    head_h = 6;
    stem_len = H - (pcb_top + pot_h);          // Unterkante Kopf liegt auf dem Deckel
    difference() {
        cylinder(d=knob_d, h=head_h);
        for (a=[0:20:340]) rotate([0,0,a]) translate([knob_d/2+0.3, 0, -1]) cylinder(d=1.6, h=head_h+2, $fn=12);
        translate([-0.6, knob_d/2-3.5, -0.01]) cube([1.2, 3, 0.8]);   // Zeigermarke
    }
    translate([0,0,head_h]) cylinder(d=6.0, h=lid_t + 0.2);
    translate([0,0,head_h+lid_t+0.2]) cylinder(d=4.0, h=stem_len - lid_t - 0.2);
    // Schraubendreher-Klinge fuer den Schlitz im Trimmer
    translate([-1.5, -0.35, head_h+stem_len]) cube([3.0, 0.7, 1.2]);
}

// ================= Niederhalter (4x drucken) =================
module post() {
    len = lid_under - pcb_top + 1.0 - 0.2;   // 1 mm steckt in der Deckeltasche
    translate([-post_s/2, -post_s/2, 0]) cube([post_s, post_s, len]);
}

// ================= Ausgabe =================
if (part == "box") box();
else if (part == "lid") lid();
else if (part == "button") button();
else if (part == "knob") knob();
else if (part == "post") post();
else {
    color("SteelBlue") box();
    color("Gold", 0.6) translate([pcb0[0], pcb0[1], pcb_bot]) cube([pcb1[0]-pcb0[0], pcb1[1]-pcb0[1], pcb_t]);
    color("DimGray") translate([P(85.0,0)[0], P(0,62.44)[1], pcb_top+disp_h-3.8-pcb_t]) cube([86, 50, pcb_t+3.8]);
    for (c=[J1,J2]) color("Silver") translate([c[0], c[1], pcb_top]) cylinder(d=9.6, h=17);
    color("ForestGreen") translate([NUC_x-9.27, P(0,106.63)[1], pcb_top+2.5]) cube([18.54, 50.29, 1.6]);
    for (p=posts) color("White") translate([p[0], p[1], pcb_top]) post();
    color("LightGray", 0.85) translate([0,0,lid_under]) lid();
}

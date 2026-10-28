// =============================================================================
// GABARIT DE TEST MÉCANIQUE PCB — BIRDIE DIY (71.0 x 30.0 x 1.6 mm)
// =============================================================================
// Imprimez cette plaque en 3D (~8 minutes) pour valider physiquement que le
// futur PCB glisse parfaitement dans les rainures verticales de votre boîtier.

$fn = 60;

pcb_w = 71.0;  // Largeur (glissières intérieures à 71.5 mm)
pcb_h = 30.0;  // Hauteur
pcb_t = 1.6;   // Épaisseur standard d'un PCB (fente glissière à 2.4 mm)
chamfer_r = 1.5; // Chanfrein doux sur les coins

hull() {
    translate([chamfer_r, chamfer_r, 0]) cylinder(r = chamfer_r, h = pcb_t);
    translate([pcb_w - chamfer_r, chamfer_r, 0]) cylinder(r = chamfer_r, h = pcb_t);
    translate([chamfer_r, pcb_h - chamfer_r, 0]) cylinder(r = chamfer_r, h = pcb_t);
    translate([pcb_w - chamfer_r, pcb_h - chamfer_r, 0]) cylinder(r = chamfer_r, h = pcb_t);
}

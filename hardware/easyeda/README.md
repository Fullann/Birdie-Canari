## 👁️ Option 1 : Visualisation 3D immédiate (Le plus rapide, en 5 secondes !)

Vous pouvez admirer la carte en 3D photoréaliste immédiatement sans installer aucun logiciel ni créer de compte :

1. Ouvrez le visualiseur officiel EasyEDA / JLCPCB : 👉 [**gerber-viewer.easyeda.com**](https://gerber-viewer.easyeda.com) *(ou [tracespace.io](https://tracespace.io) ou directement sur [jlcpcb.com](https://jlcpcb.com))*.
2. **Glissez-déposez simplement le fichier ZIP** :
   👉 [`hardware/gerber_birdie_carrier_71x30.zip`](../gerber_birdie_carrier_71x30.zip)
3. La carte apparaît immédiatement en 3D interactive : vous pouvez la faire pivoter, zoomer, inspecter le contour de $71 \times 30\text{ mm}$, les pastilles du XIAO, du servo, du SCD41 et de la batterie !

---

## 🛠️ Option 2 : Ouvrir et modifier le PCB dans l'éditeur EasyEDA

Pour ouvrir la carte dans l'éditeur EasyEDA afin de modifier des pistes ou des sérigraphies :

1. Ouvrez l'éditeur gratuit : [**easyeda.com/editor**](https://easyeda.com/editor).
2. Cliquez sur **Fichier** (*File*) $\rightarrow$ **Importer** (*Import*) $\rightarrow$ **KiCad**.
   *(⚠️ Choisissez bien le format **KiCad**, car le fichier PCB est au format universel KiCad standard).*
3. Sélectionnez le fichier :
   👉 [`hardware/birdie_carrier_71x30.kicad_pcb`](../birdie_carrier_71x30.kicad_pcb)
4. EasyEDA convertit automatiquement la carte avec tous ses composants, pastilles et dimensions exactes !
5. Cliquez sur **Vue 3D** (*3D View*) dans le menu supérieur pour voir le rendu 3D.

---

## 📐 Spécifications de la carte

* **Dimensions** : **$71.0\text{ mm} \times 30.0\text{ mm}$** (S'insère directement dans les glissières 3D de 71.5 mm).
* **Épaisseur** : **1.6 mm** (standard, rentre dans la fente de 2.4 mm).
* **Bords de glissière** : Zone de réserve de **2.5 mm** sur les côtés gauche et droit sans composant pour coulisser sans frottement.
* **Composants tout-en-un** :
  * Support pour **Seeed Studio XIAO ESP32-C6**
  * Connecteur batterie **JST-PH 2.0 mm** (avec interrupteur ON/OFF)
  * Connecteur servomoteur **SG90 (3 pins)**
  * Connecteur capteur **Sensirion SCD41 (4 pins)**
  * Circuit de coupure **MOSFET Canal P (AO3401A + S8050)** commandé par GPIO1
  * Pont diviseur batterie filtré par condensateur 100nF (zéro pic sur Home Assistant)
  * Buzzer d'alerte piézoélectrique CMS

---

## 📋 Nomenclature des composants (BOM JLCPCB / LCSC)

Le fichier [`bom_lcsc.csv`](./bom_lcsc.csv) contient les numéros de pièces exacts pour l'assemblage automatique en usine :

| Désignation | Valeur / Réf | Boîtier | Réf LCSC | Quantité |
|---|---|---|---|---|
| **Q1** | AO3401A (MOSFET Canal P) | SOT-23 | `C15127` | 1 |
| **Q2** | S8050 (Transistor NPN) | SOT-23 | `C2146` | 1 |
| **R1, R2** | 100 kΩ 1% | 0805 | `C17407` | 2 |
| **R3** | 47 kΩ 1% (Pull-up Gate) | 0805 | `C17415` | 1 |
| **R4** | 4.7 kΩ 1% (Base NPN) | 0805 | `C17673` | 1 |
| **C1** | 100 nF (Filtre ADC batterie) | 0805 | `C49678` | 1 |
| **C2, C3** | 10 µF (Découplage 5V) | 0805 | `C15849` | 2 |
| **J1** | JST-PH 2.0 mm (2 pins coudé) | Traversant | `C131337` | 1 |
| **J2** | Pin Header 1x3 mâle 2.54 mm | Traversant | `C37213` | 1 |
| **J3** | Pin Header 1x4 mâle 2.54 mm | Traversant | `C47647` | 1 |
| **U1_SOCK** | Barrettes femelles 1x7 2.54 mm | Traversant | `C225508` | 2 |
| **BZ1** | Buzzer passif 9×9 mm | SMD | `C96384` | 1 |
| **SW1** | Micro-switch glissière SPDT | SMD / Traversant | `C319005` | 1 |

---

## 🏭 Comment commander en 1 clic sur JLCPCB ?

1. Dans EasyEDA, cliquez sur **Fabrication** (*Fabrication*) $\rightarrow$ **PCB Order at JLCPCB** (ou générez les fichiers Gerber via `Générer les fichiers de fabrication`).
2. La page de commande JLCPCB s'ouvre avec les dimensions $71 \times 30\text{ mm}$ déjà remplies.
3. Options recommandées :
   * **Quantité** : 5 exemplaires (le minimum, environ 2 $).
   * **Couleur du PCB** : Vert, Noir ou Blanc au choix.
   * **Épaisseur** : 1.6 mm.
4. **Option d'assemblage CMS (PCBA)** :
   * Cochez **"PCB Assembly"**.
   * Téléversez le fichier `bom_lcsc.csv` et le fichier de placement `cpl.csv`.
   * L'usine JLCPCB soudera pour vous tous les petits composants de surface (MOSFET, résistances, condensateurs).
5. Vous recevez par la poste des cartes finies, prêtes à recevoir le XIAO, le capteur, la batterie et le servomoteur !

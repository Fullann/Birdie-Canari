# 🔌 Birdie Carrier Board — PCB Tout-en-Un (71 × 30 mm)

Guide technique officiel et complet pour la fabrication, l'assemblage et la validation de la **carte mère sur mesure (*Carrier Board*)** du Birdie Canari.

Cette carte remplace **100 % des câbles volants**, s'insère directement dans les glissières 3D existantes et garantit **plus de 1 an d'autonomie** sur batterie 18650 grâce à son architecture de coupure d'énergie en veille ($0.0\text{ µA}$ sur le 5V).

---

## 📐 1. Dimensions & Intégration mécanique

Le PCB est calibré au millimètre près pour coulisser dans les **rainures verticales du boîtier 3D** ([`parts/box/box-code.scad`](../parts/box/box-code.scad)) :

| Cote | Valeur | Tolérance | Rôle mécanique |
|---|---|---|---|
| **Largeur** | **71.0 mm** | $\pm 0.2\text{ mm}$ | Glisse parfaitement dans l'écart intérieur de 71.5 mm |
| **Hauteur** | **30.0 mm** | $\pm 0.5\text{ mm}$ | Laisse 5.5 mm de dégagement sous le mécanisme servo |
| **Épaisseur** | **1.6 mm** | Standard usine | S'emboîte dans la glissière 3D de 2.4 mm sans jeu |
| **Couches** | **2 couches (Double face)** | Standard | Face avant (`F_Cu`) signaux + Face arrière (`B_Cu`) puissance |

> [!NOTE]
> **Zéro modification de vos fichiers 3D (STL) requise :**  
> Le module de chargeur USB-C **TP4056** et l'accu **18650** restent à leur emplacement d'origine au fond du boîtier. Seuls 2 fils d'alimentation montent vers le PCB.

---

## ⚡ 2. Schéma d'Architecture & Gestion d'Énergie

L'architecture est optimisée pour une consommation en veille record de **~35 µA** :

```mermaid
flowchart TD
    subgraph CHARGE ["🔌 Module de Charge (Fond du Boîtier 3D)"]
        USB["🔌 Prise USB-C Secteur (Découpe latérale boîtier)"]
        TP["🔋 Module TP4056 (Régulation CC/CV + Protection DW01A)"]
        BAT["⚡ Accu Li-ion 18650 3.7V (~2600 mAh)"]
        USB --> TP
        TP <--> BAT
    end

    subgraph CARRIER ["🎛️ Carrier Board PCB (Glissières 71x30 mm)"]
        J_BAT["🔌 Bornier BAT 3.7V (J1)"]
        SW1["🔘 Interrupteur ON/OFF Glissière"]
        PONT["📉 Pont Diviseur ADC (100k / 100k + C1 100nF)"]
        Q1["⚡ Transistor P-MOSFET AO3401A"]
        BOOST["🚀 Mini Step-Up 3.7V -> 5.0V (0.0 µA en veille !)"]
        XIAO["🧠 Seeed Studio XIAO ESP32-C6"]
    end

    subgraph PERIPH ["🎯 Périphériques"]
        SERVO["🦜 Servomoteur SG90 (Mouvement oiseau)"]
        SCD41["💨 Capteur Sensirion SCD41 (CO2 / Temp / Humidité)"]
        BUZ["🔔 Buzzer passif (Gazouillis alerte)"]
    end

    TP -->|"OUT+ / OUT- (3.7V)"| J_BAT
    J_BAT --> SW1
    SW1 --> PONT
    SW1 -->|"3.7V permanent (Régulateur SGM6029)"| XIAO
    SW1 -->|"3.7V source"| Q1

    PONT -->|"Tension / 2 lissée"| XIAO
    XIAO -->|"GPIO1 (D1) : Commande coupure"| Q1
    Q1 -->|"3.7V activé uniquement 2.5s"| BOOST
    BOOST -->|"5.0V propre"| SERVO

    XIAO -->|"GPIO2 (D2) : Signal PWM"| SERVO
    XIAO -->|"3V3 régulé + I2C (D4/D5)"| SCD41
    XIAO -->|"GPIO21 (D3) : Fréquence audio"| BUZ
```

### Pourquoi la batterie ne s'abîme jamais branchée 24h/24 ?
Le TP4056 coupe automatiquement la charge dès que la batterie atteint exactement 4.20V. Il ne surcharge jamais l'élément. Si le câble USB-C est débranché, l'accu 18650 prend le relais sans la moindre coupure.

---

## 📋 3. Liste du Matériel & Estimation des Prix (BOM)

### A. Matériel que vous possédez déjà (0 €)
| Composant | Référence / Modèle | Rôle | Statut |
|---|---|---|---|
| **Microcontrôleur** | **Seeed Studio XIAO ESP32-C6** | Processeur Wi-Fi 6 / Bluetooth / Zigbee | ✅ Déjà en votre possession |
| **Capteur CO2** | **Sensirion SCD41** | Mesure précise CO2 NDIR (0-40 000 ppm) | ✅ Déjà en votre possession |
| **Servomoteur** | **SG90 (9g micro-servo)** | Animation bascule / battement de l'oiseau | ✅ Déjà en votre possession |
| **Chargeur USB-C** | **Module TP4056 avec protections** | Gestion recharge sécurisée au fond du boîtier | ✅ Déjà en votre possession |
| **Batterie** | **Accu Li-ion 18650 3.7V** | Autonomie sans fil 12 à 18 mois | ✅ Déjà en votre possession |
| **Boîtier 3D** | **Boîtier Birdie imprimé** | Support mécanique avec glissières 71.5 mm | ✅ Déjà imprimé (**0 modif**) |

---

### B. Petits éléments à commander pour fabriquer le Carrier Board
| Repère | Désignation | Spécifications | Où commander ? | Prix estimé |
|---|---|---|---|---|
| **PCB** | **5x Circuits imprimés sur-mesure** | 71×30 mm, double face, 1.6 mm, FR4, HASL sans plomb | **JLCPCB.com** (via [`gerber_birdie_carrier_71x30.zip`](file:///Users/fullann/Documents/GitHub/Birdie-Canari/hardware/gerber_birdie_carrier_71x30.zip)) | **~5,00 €** (les 5 cartes livrées) |
| **U2** | **Mini Module Step-Up Boost 5V** | Élévateur compact 3.7V $\rightarrow$ 5.0V (4 pins : VIN, GND, 5V, GND) | AliExpress / Amazon (lot de 5) | **~1,50 € à 2,50 €** |
| **Q1** | **Transistor MOSFET Canal P** | **AO3401A** (SOT-23, $-30\text{V}$, $-4.2\text{A}$) | LCSC `C15127` / AliExpress (lot de 10-20) | **~0,80 € à 1,00 €** |
| **R1, R2** | **2x Résistances 100 kΩ 1%** | Format SMD 0805 (pont diviseur batterie) | LCSC `C17407` / AliExpress (bande de 10) | **~0,30 €** |
| **C1** | **1x Condensateur 100 nF** | Céramique X7R format SMD 0805 (filtrage ADC) | LCSC `C49678` / AliExpress (bande de 10) | **~0,20 €** |
| **SW1** | **Interrupteur glissière ON/OFF** | Mini switch SPDT 3 broches entraxe 2.54 mm (SS12D00) | LCSC `C319005` / AliExpress (lot de 10) | **~1,00 €** |
| **Headers** | **2x Barrettes femelles 1×7 2.54 mm** | Support amovible pour insérer le XIAO sans le souder | AliExpress / Amazon (lot de 10) | **~1,20 €** |
| **Pins** | **Barrettes mâles 2.54 mm** | 1×3 pins (Servo) + 1×4 pins (SCD41) | Réglette sécable 40 pins standard | **~0,80 €** |
| **J1** | **Connecteur Batterie JST-PH** | Connecteur 2 pins 2.0 mm (ou 2 fils directs depuis TP4056) | LCSC `C131337` / Câblette JST | **~0,50 €** (ou gratuit) |
| **BZ1** | **Buzzer passif 4 kHz** | Mini buzzer passif piézoélectrique 9×9 mm ou 3-5V | LCSC `C96384` / AliExpress (lot de 5) | **~1,20 €** |

> [!TIP]
> **Total des achats pour fabriquer 5 cartes mères complètes : ~12 € à 15 € TTC livré !**

> [!WARNING]
> **Point de vigilance — Modules Boost 5V (ex. TPS61023) :**
> 1. Vérifiez toujours la sérigraphie de votre module avant soudure par rapport aux 4 pastilles du PCB (**`VIN` / `GND` / `5V` / `GND`**).
> 2. Si vous utilisez un régulateur **TPS61023** sans résistance de pull-up interne sur la broche **`EN`** (*Enable*), **ne laissez jamais `EN` flottante** : reliez-la impérativement à **`VIN`**. Une broche `EN` flottante provoque une surchauffe rapide et écroule la sortie (~0.24 V) ainsi que la tension batterie.

---

## 🔌 4. Tableau de Raccordement & Couleurs des Câbles

Pour brancher vos périphériques sur la carte sans la moindre hésitation :

| Connecteur | Broche | Signal | Couleur de fil habituelle | Destination |
|---|---|---|---|---|
| **BAT 3.7V (J1)** | Pin 1 (`+`) | **3.7V IN** | 🔴 Rouge | Sortie `OUT+` du module TP4056 |
| | Pin 2 (`-`) | **GND** | ⚫ Noir | Sortie `OUT-` du module TP4056 |
| **SERVO (J2)** | Pin 1 (`G`) | **GND** | 🟤 Marron / ⚫ Noir | Masse servomoteur SG90 |
| | Pin 2 (`5V`) | **5.0V Boost** | 🔴 Rouge | Alimentation 5V (coupée en veille) |
| | Pin 3 (`PWM`) | **GPIO2 (D2)** | 🟠 Orange / 🟡 Jaune | Signal de position PWM |
| **SCD41 (J3)** | Pin 1 (`3V`) | **3.3V** | 🔴 Rouge | Alimentation 3.3V permanente du capteur |
| | Pin 2 (`G`) | **GND** | ⚫ Noir | Masse capteur |
| | Pin 3 (`SCL`) | **GPIO23 (D5)** | 🟡 Jaune / ⚪ Blanc | Horloge I2C |
| | Pin 4 (`SDA`) | **GPIO22 (D4)** | 🟢 Vert / 🔵 Bleu | Données I2C |
| **XIAO ESP32-C6** | Rangée G | 5V, GND, 3V3 | — | Enfiché sur les barrettes femelles (USB-C vers le bas) |
| | Rangée D | D0, D1, D2, D3, D4, D5 | — | Enfiché sur les barrettes femelles |

---

## 🏭 5. Procédure de Commande sur JLCPCB (2 minutes chrono)

1. Rendez-vous sur [**JLCPCB.com**](https://jlcpcb.com).
2. Cliquez sur **"Order Now"** puis glissez-déposez l'archive :  
   👉 [`hardware/gerber_birdie_carrier_71x30.zip`](file:///Users/fullann/Documents/GitHub/Birdie-Canari/hardware/gerber_birdie_carrier_71x30.zip)
3. La visionneuse affiche instantanément votre carte $71.0 \times 30.0\text{ mm}$ avec ses coins arrondis.
4. **Options à laisser par défaut :**
   - **Dimensions :** $71 \times 30\text{ mm}$ (détecté automatiquement)
   - **Layers :** 2 Layers
   - **Thickness :** 1.6 mm
   - **PCB Color :** Vert, Noir, Bleu ou Blanc (au choix, même prix !)
   - **Surface Finish :** HASL (with lead) ou LeadFree HASL
   - **Quantity :** 5 pièces
5. Cliquez sur **"Save to Cart"**, choisissez l'envoi économique (*Global Standard Direct Line*, 8-12 jours).
6. Montant total : **~5 € TTC**.

---

## 🛠️ 6. Guide d'Assemblage & Soudure (15 minutes)

Faut-il savoir souder ? **Oui, mais c'est ultra simple** grâce à l'espacement généreux des pastilles (2.54 mm).

### Ordre de soudure recommandé :
1. **Les 4 composants CMS (face avant) :**
   - Soudez le transistor **Q1** (SOT-23), les résistances **R1**, **R2** (0805) et le condensateur **C1** (0805).
   - *Astuce : Déposez une goutte d'étain sur une pastille, posez le composant avec une pince brucelles, chauffez, puis soudez la seconde pastille.*
2. **Le Buzzer CMS BZ1 :**
   - Deux grosses pastilles de 2 mm très faciles à souder.
3. **Le Mini Module Boost 5V :**
   - Posez le petit module sur ses 4 broches et soudez les pastilles traversantes.
4. **Les connecteurs traversants :**
   - L'interrupteur glissière **SW1**, le bornier **BAT**, les embases mâles pour le **Servo** et le **SCD41**.
5. **Les 2 barrettes femelles 1×7 pour le XIAO :**
   - Insérez le XIAO dans les barrettes avant de les souder pour être sûr qu'elles restent parfaitement parallèles !

---

## 🧪 7. Validation Logicielle Avant Montage

Un programme de test interactif complet est fourni dans [`arduino/birdie_hardware_test/birdie_hardware_test.ino`](../arduino/birdie_hardware_test/birdie_hardware_test.ino).  
Il valide pas à pas dans le moniteur série :
* ✅ Détection et mesure CO2 du Sensirion SCD41 sur l'adresse `0x62`.
* ✅ Mesure de tension batterie sur A0/D0 avec affichage des Volts.
* ✅ Activation du transistor MOSFET D1 et rotation du servomoteur à 180°.
* ✅ Gazouillis mélodieux de test sur le buzzer D3.

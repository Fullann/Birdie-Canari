# 🐦 Birdie DIY — Moniteur de qualité d'air open source

🇬🇧 [English version](./README.en.md)

<p align="center">
  <img src="docs/images/birdie_showcase.jpg" alt="Birdie DIY Showcase" width="420">
</p>

> **Reproduction DIY du projet [Birdie® Fresh Air Monitor™](https://birdie.design/fr)** — un indicateur visuel de qualité d'air basé sur le CO2, inspiré du canari des mineurs. Lorsque l'air est bon, l'oiseau se dresse. Lorsque le CO2 dépasse un seuil, il s'abaisse pour vous signaler d'ouvrir les fenêtres.


***

## 📖 À propos du projet

[Birdie®](https://birdie.design/fr) est un produit commercial primé qui utilise un capteur CO2 suisse pour indiquer la qualité de l'air intérieur via une aiguille mobile en forme d'oiseau. Ce dépôt est une **implémentation DIY open source** de ce concept.

La logique de déclenchement est fidèle à l'originale :
- L'oiseau **descend** après **10 minutes consécutives** au-dessus de **1000 ppm** (pas instantanément, pour éviter les faux positifs)
- L'oiseau **remonte** dès que le CO2 repasse sous **950 ppm** (hystérésis de 50 ppm pour éviter les oscillations)

***

## ✨ Fonctionnement

```
CO2 < 950 ppm   → oiseau en haut  (air excellent)
CO2 > 1000 ppm  → oiseau en bas   (aérez !)
  (après 10 min consécutives au-dessus du seuil)
```

Inspiré du canari des mineurs : autrefois, les mineurs emmenaient un canari dans les mines pour détecter les gaz toxiques. Birdie® transpose ce principe à la maison moderne.

***

## 🧰 Matériel nécessaire

### Composants électroniques
| Composant | Référence | Rôle |
|---|---|---|
| Microcontrôleur | XIAO ESP32C6 (Seeed Studio) | Cerveau du projet, Wi-Fi / Zigbee / Deep-Sleep |
| Capteur CO2 | Sensirion SCD41 | CO2, température, humidité (I2C) |
| Servo | SG90 (9g) | Indicateur visuel (aiguille oiseau) |
| Chargeur batterie | TP4056 avec protection (DW01A) | Charge LiPo via USB-C / micro-USB |
| Boost converter | MT3608 | Monte la tension 3.7 V → 5 V pour le servo |
| Batterie | Cellule Li-ion 18650 ou LiPo 1S 3.7 V (ex: 3800 mAh) | Alimentation autonome longue durée |
| Plaque de prototypage / PCB | Plaque perforée 2.54 mm (~30×70 mm) **ou** [PCB Carrier Board sur-mesure (71×30 mm)](./hardware/PCB_CARRIER_BOARD.md) | Support central accueillant les composants (XIAO, boost 5V, pont diviseur) et glissant dans les rainures du boîtier |
| R1 | 100 kΩ (1/4 W) | Pont diviseur batterie (bras haut) |
| R2 | 100 kΩ (1/4 W) | Pont diviseur batterie (bras bas) |
| Buzzer (optionnel) | Buzzer piézoélectrique passif (3V/5V) | Gazouillis sonore mélodieux lors de l'alerte CO2 |
| Interrupteur (optionnel) | Mini interrupteur à glissière SPST | Coupure matérielle ON/OFF du système |
| Câbles Dupont | Fils de prototypage 28–30 AWG | Connexions internes |

### Quincaillerie & Visserie (pour le boîtier 3D)
| Élément | Dimension / Spécification | Rôle |
|---|---|---|
| Inserts filetés en laiton | **M3** (diamètre externe 4.0 mm, hauteur 4 à 5 mm) | Insérés à chaud au fer à souder dans les 4 colonnes du boîtier |
| Vis à métaux | **M3** (longueur 8 mm ou 10 mm) | Fermeture et maintien solide de la façade / couvercle |

***

## 🔌 Schéma d'alimentation

La chaîne d'alimentation fonctionne ainsi :

```mermaid
flowchart TD
    %% No HTML tags in labels, quote if special characters
    USB["🔌 Chargeur USB-C externe"] --> TP4056["⚡ TP4056 (Module Chargeur + Protection)"]
    TP4056 <-->|"B+ / B- (Charge / Décharge)"| LIPO["🔋 Batterie LiPo (3.7V - 4.2V)"]
    
    TP4056 -->|"OUT+ (3.7V non régulé)"| SW{"🔘 Interrupteur ON/OFF (Optionnel)"}
    SW -->|"3.7V commuté"| MT3608["🚀 MT3608 (Boost élévateur 5.0V)"]
    SW -->|"3.7V commuté"| DIV["📉 Pont diviseur R1/R2 (Mesure batterie)"]
    
    TP4056 -->|"OUT- (GND)"| GND["GND (Masse commune à tous les modules)"]
    
    MT3608 -->|"OUT+ (5.0V stable)"| XIAO_5V["🧠 XIAO ESP32C6 (Broche 5V)"]
    MT3608 -->|"OUT+ (5.0V stable)"| SERVO_VCC["⚙️ Moteur (Servo SG90 - Fil Rouge)"]
    
    XIAO_5V -.->|"Régulateur LDO interne (3.3V)"| XIAO_3V3["🧠 XIAO ESP32C6 (Broche 3V3)"]
    XIAO_3V3 -->|"3.3V régulé"| SCD41_VCC["👁️ Capteur CO2 SCD41 (VCC)"]
    
    DIV -->|"Tension / 2 (0 - 2.1V)"| XIAO_A0["🧠 XIAO ESP32C6 (Broche A0 / GPIO0)"]
    
    style TP4056 fill:#8e44ad,stroke:#9b59b6,stroke-width:2px,color:#fff
    style LIPO fill:#27ae60,stroke:#2ecc71,stroke-width:2px,color:#fff
    style SW fill:#7f8c8d,stroke:#95a5a6,stroke-width:2px,color:#fff
    style MT3608 fill:#f39c12,stroke:#f1c40f,stroke-width:2px,color:#fff
    style XIAO_5V fill:#2980b9,stroke:#3498db,stroke-width:2px,color:#fff
    style XIAO_3V3 fill:#2980b9,stroke:#3498db,stroke-width:2px,color:#fff
    style XIAO_A0 fill:#2980b9,stroke:#3498db,stroke-width:2px,color:#fff
    style SERVO_VCC fill:#c0392b,stroke:#e74c3c,stroke-width:2px,color:#fff
    style SCD41_VCC fill:#16a085,stroke:#1abc9c,stroke-width:2px,color:#fff
    style DIV fill:#d35400,stroke:#e67e22,stroke-width:2px,color:#fff
    style GND fill:#34495e,stroke:#2c3e50,stroke-width:2px,color:#fff
```

> ⚠️ **Régler le MT3608 AVANT de brancher la charge** :
> Avant de relier le MT3608 au XIAO ou au servo SG90, branchez la batterie sur `IN+` / `IN-` et mesurez la tension en sortie avec un multimètre. Tournez la vis du potentiomètre multitour pour obtenir exactement **5.0 V**.  
> 💡 *Astuce fréquente* : Les modules MT3608 neufs sont souvent réglés en butée d'usine. Il faut parfois faire **15 à 20 tours complets dans le sens inverse des aiguilles d'une montre (sens anti-horaire)** avant que la tension de sortie ne commence à descendre vers 5 V.

### 💡 Variante : Montage direct USB-C permanent (Sans batterie)
Si vous souhaitez laisser votre Birdie branché en permanence sur un chargeur de téléphone :
* **Supprimez** : le TP4056, la batterie LiPo, le MT3608 et le pont diviseur R1/R2.
* **Câblage ultra-simple** : Branchez directement le fil rouge (5V) du servo SG90 sur la broche **`5V`** du XIAO, le fil marron/noir sur **`GND`**, et alimentez simplement le XIAO via son propre port USB-C.
* **Firmware idéal dans ce cas** : [`esphome/v2.yaml`](./esphome/v2.yaml) (mesure chaque minute sans contrainte d'autonomie).

***

## 🔧 Câblage complet

### Tableau récapitulatif des broches

> 📌 **Attention au pinout du XIAO ESP32-C6 :**  
> Sur la sérigraphie de la carte, la broche **`D3`** est reliée physiquement au **`GPIO21`** (et non à GPIO3, qui est un GPIO interne dédié au switch d'antenne RF). Pour le buzzer, branchez bien sur la broche physique **D3** !

| Signal | Broche XIAO | GPIO ESP32-C6 | Connecté à | Notes |
|---|---|---|---|---|
| **I2C SDA** | **D4** | GPIO22 | SCD41 SDA | Communication données I2C |
| **I2C SCL** | **D5** | GPIO23 | SCD41 SCL | Horloge I2C |
| **Servo PWM** | **D2** | GPIO2 | SG90 fil orange / jaune | Signal de commande du servomoteur |
| **MOSFET 5V (optionnel)** | **D1** | GPIO1 | Grille P-MOSFET (AO3401A) | Coupure 5V du boost/servo en veille ([PCB Carrier Board](./hardware/PCB_CARRIER_BOARD.md)) |
| **Buzzer (+)** | **D3** | GPIO21 | Fil `+` du buzzer piézoélectrique passif | Optionnel. Fil `-` au GND commun |
| **Bouton BOOT** | **BOOT** | GPIO9 | Bouton intégré sur la carte | Appui 5s = Calibration FRC (Standalone v2 / BTHome) · Appui 3s = Reset & ré-appairage (Zigbee) |
| **ADC Batterie** | **A0 / D0** | GPIO0 | Point milieu du pont R1 / R2 | Mesure de tension (0 à 2.1 V) |
| **Alimentation 5V** | **5V** | — | MT3608 `OUT+` (5.0 V) | Entrée d'alimentation du XIAO |
| **Capteur 3.3V** | **3V3** | — | SCD41 `VCC` | Sortie 3.3 V régulée fournie par le XIAO |
| **Masse commune** | **GND** | — | Masse générale (GND commun) | Relier les GND de tous les modules |

### Schéma de câblage complet

```mermaid
flowchart LR
    subgraph CHARGE ["⚡ Module Chargeur (TP4056)"]
        USB_IN["Port USB-C de charge"]
        TP_BP["B+"]
        TP_BM["B-"]
        TP_OUTP["OUT+"]
        TP_OUTM["OUT- (GND)"]
    end

    subgraph BAT ["🔋 Batterie LiPo (1S 3.7V)"]
        LIPO_P["+ (Fil Rouge)"]
        LIPO_M["- (Fil Noir)"]
    end

    subgraph ELEVATEUR ["🚀 Convertisseur Boost (MT3608)"]
        MT_INP["IN+"]
        MT_INM["IN- (GND)"]
        MT_OUTP["OUT+ (Ajusté à 5.0V)"]
        MT_OUTM["OUT- (GND)"]
    end

    subgraph PONT ["📉 Pont Diviseur (Mesure Batterie)"]
        R1["Résistance R1 (100 kΩ)"]
        MID(("Point milieu"))
        R2["Résistance R2 (100 kΩ)"]
    end

    subgraph XIAO ["🧠 Microcontrôleur Seeed Studio XIAO ESP32-C6"]
        P_5V["Broche 5V (In)"]
        P_3V3["Broche 3.3V (Out)"]
        P_GND["GND (Masse)"]
        P_D4["D4 (GPIO22 - SDA)"]
        P_D5["D5 (GPIO23 - SCL)"]
        P_D2["D2 (GPIO2 - Servo)"]
        P_D3["D3 (GPIO21 - Buzzer)"]
        P_A0["A0 / D0 (GPIO0 - ADC)"]
        P_BOOT["Bouton BOOT (GPIO9)"]
    end

    subgraph SENSOR ["👁️ Capteur CO2 (Sensirion SCD41)"]
        SCD_VCC["VCC (3.3V)"]
        SCD_GND["GND"]
        SCD_SDA["SDA"]
        SCD_SCL["SCL"]
    end

    subgraph MOTOR ["⚙️ Servomoteur (SG90)"]
        SRV_VCC["VCC (Rouge - 5V)"]
        SRV_GND["GND (Marron / Noir)"]
        SRV_SIG["Signal (Orange / Jaune)"]
    end

    subgraph AUDIO ["🔊 Buzzer Piézoélectrique (Optionnel)"]
        BUZ_P["Fil + (Rouge)"]
        BUZ_M["Fil - (Noir)"]
    end

    %% Liens Charge & Batterie
    USB_IN --> TP4056
    TP_BP <==> LIPO_P
    TP_BM <==> LIPO_M

    %% Sortie TP4056 vers MT3608 & Pont diviseur
    TP_OUTP ==> MT_INP
    TP_OUTP ==> R1
    TP_OUTM --- P_GND

    %% Pont diviseur
    R1 --- MID
    MID --- R2
    MID ==>|"Mesure 0-2.1V"| P_A0
    R2 --- P_GND

    %% Alimentation 5V (MT3608 vers XIAO et Servo)
    MT_INM --- P_GND
    MT_OUTM --- P_GND
    MT_OUTP ==>|"5.0V"| P_5V
    MT_OUTP ==>|"5.0V"| SRV_VCC

    %% Alimentation 3.3V du capteur SCD41
    P_3V3 ==>|"3.3V"| SCD_VCC
    SCD_GND --- P_GND

    %% Masse du Servo et du Buzzer
    SRV_GND --- P_GND
    BUZ_M --- P_GND

    %% Lignes de données
    P_D4 ==>|"I2C SDA"| SCD_SDA
    P_D5 ==>|"I2C SCL"| SCD_SCL
    P_D2 ==>|"PWM"| SRV_SIG
    P_D3 ==>|"PWM Audio"| BUZ_P

    style XIAO fill:#2c3e50,stroke:#34495e,stroke-width:2px,color:#fff
    style SENSOR fill:#27ae60,stroke:#2ecc71,stroke-width:2px,color:#fff
    style MOTOR fill:#c0392b,stroke:#e74c3c,stroke-width:2px,color:#fff
    style ELEVATEUR fill:#f39c12,stroke:#f1c40f,stroke-width:2px,color:#fff
    style CHARGE fill:#8e44ad,stroke:#9b59b6,stroke-width:2px,color:#fff
    style BAT fill:#2ecc71,stroke:#27ae60,stroke-width:2px,color:#fff
    style PONT fill:#d35400,stroke:#e67e22,stroke-width:2px,color:#fff
    style AUDIO fill:#16a085,stroke:#1abc9c,stroke-width:2px,color:#fff
```

> ⚠️ **Masse commune (GND) obligatoire :** Tous les points marqués `GND` (TP4056 `OUT-`, MT3608 `IN-` et `OUT-`, XIAO `GND`, SG90 fil noir, SCD41 `GND`, Buzzer fil noir, et résistance R2) doivent être **reliés ensemble**.
> 
> 🔋 **Précautions de câblage sur le chargeur TP4056 :**  
> - Les bornes **`B+`** et **`B-`** doivent être reliées **uniquement aux fils de la batterie LiPo** (Rouge sur `B+`, Noir sur `B-`).
> - Les bornes **`OUT+`** et **`OUT-`** alimentent le reste du circuit (vers le MT3608).  
> *Si vous câblez par erreur le circuit sur `B+ / B-`, la batterie ne prendra pas le relais lorsque le câble de charge est débranché et les sécurités anti-décharge profonde seront inopérantes.*
> 
> 🚨 **ATTENTION au raccordement du pont diviseur (Mesure Batterie) :**  
> - La résistance **R1 (100 kΩ)** doit être soudée **impérativement sur la ligne batterie 3,7V** (sur la borne `OUT+` du TP4056, ou l'entrée `IN+` du MT3608, ou directement sur le fil rouge de la LiPo).  
> - **Ne raccordez JAMAIS R1 sur la sortie 5V du MT3608 ni sur la broche 5V du XIAO !** Si R1 est branchée sur le 5V, l'ADC lira ~2,6 V (qui correspond à 5,2 V calculé) et la batterie restera **bloquée à 100% en permanence**, sans jamais descendre.

### Détail du pont diviseur — mesure de la batterie


```mermaid
flowchart TD
    BAT["🔋 TP4056 OUT+ (Tension batterie 3.0V - 4.2V)"] --> R1["Résistance R1 (100 kΩ)"]
    R1 --> NODE(("Point milieu"))
    NODE --> R2["Résistance R2 (100 kΩ)"]
    R2 --> GND["GND (Masse commune)"]
    
    NODE -.->|"Tension mesurée divisée par 2"| XIAO_A0["🧠 XIAO Broche A0 / D0 (GPIO0)"]
```

| Tension réelle de la batterie | Tension lue sur A0 (GPIO0) | État de charge |
|---|---|---|
| **4.20 V** (pleine charge) | ~2.10 V | 100% |
| **3.80 V** (tension nominale) | ~1.90 V | ~60% |
| **3.40 V** (seuil batterie faible) | ~1.70 V | ~15% (Alerte visuelle oiseau) |
| **3.25 V** (seuil critique) | ~1.62 V | ~3% (Coupure veille profonde) |

### ⚙️ Calage mécanique et réglage du servomoteur (SG90)

Au tout premier allumage physique (ou après chaque téléversement / bouton RESET), les firmwares exécutent automatiquement un **balancement de test complet** sous vos yeux :
1. Position **HAUT (180°)** pendant 2 secondes.
2. Bascule en position **BAS (0°)** pendant 2,5 secondes.
3. Retour en position **HAUT (180°)** pendant 2,5 secondes.

> 💡 **Comment caler l'oiseau sur l'axe :**  
> - Lorsque le test se termine, le moteur s'arrête pile en **position HAUT (180°)**.  
> - Enfoncez le palonnier blanc (ou l'axe de l'oiseau) sur les crans en tenant l'oiseau **parfaitement vertical**.  
> - **Si l'oiseau force en bas et ne remonte pas tout à fait droit :** l'ensemble est décalé d'une dent sur l'axe. Déclipsez délicatement le palonnier et décalez-le d'un cran vers le haut.  
> - **Si le sens est inversé (il descend au lieu de monter) :** activez `#define SERVO_INVERT true` au début du firmware.

***

## ⚡ Guide des firmwares : Lequel choisir selon vos besoins ?

Le dépôt propose **7 firmwares** organisés en **3 familles d'usage distinctes**. Choisissez simplement selon votre besoin :

```
┌────────────────────────────────────────────────────────────────────────────────────────┐
│                        QUEL EST VOTRE OBJECTIF PRINCIPAL ?                             │
├────────────────────────────────┬───────────────────────┬───────────────────────────────┤
│ 🔋 1. 100% HORS-LIGNE (0 ONDE) │ 📻 2. CONNECTÉ BASSE  │ 🏠 3. CONNECTÉ WI-FI          │
│    Chambre, école, nomade      │    CONSO (1 à 2 ans)  │    Home Assistant classique   │
├────────────────────────────────┼───────────────────────┼───────────────────────────────┤
│ ⭐ birdie_standalone_v2.ino     │ 📡 birdie_bthome.ino  │ ⭐ esphome/v1.yaml            │
│   (10 min conséc., batterie,   │   (BLE BTHome V2,     │   (Cycle nuit, HA Wi-Fi,      │
│    FRC, buzzer gazouillis)     │    Auto-discovery HA, │    autonomie 3 à 4 mois)      │
│                                │    buzzer gazouillis) │                               │
│ • birdie_standalone.ino (v1)   │                       │ • esphome/v2.yaml             │
│ • esphome/standalone.yaml      │ 📻 birdie_zigbee.ino  │   (Mesure 1 min, conseillé    │
│                                │   (Zigbee 3.0 ZHA/Z2M)│    sur secteur permanent)     │
└────────────────────────────────┴───────────────────────┴───────────────────────────────┘
```

---

### 🟢 Famille 1 : 100% Hors-Ligne & Autonome (Zéro émission radio)

Idéal pour une chambre d'enfant, une école ou une utilisation nomade sans smartphone ni routeur.

* **⭐ [`arduino/.../birdie_standalone_v2.ino`](./arduino/birdie_standalone_v2/birdie_standalone_v2.ino) (Recommandé hors-ligne)** :
  * **Règle des 10 minutes consécutives** au-dessus de 1 000 ppm avant descente ; remontée sous 950 ppm.
  * **Gestion de batterie** : surveillance sur GPIO0, alerte visuelle par le servomoteur (< 3.40 V) et coupure de sécurité (< 3.25 V).
  * **Buzzer sonore sur D3 (GPIO21)** : gazouillis d'oiseau doux lors de la bascule en alerte (désactivable via `#define ENABLE_BUZZER`).
  * **Calibration FRC 400 ppm** : maintien 5s du bouton BOOT (GPIO9) à l'extérieur pour recalibrer le SCD41.
  * **Autonomie (sur 2600 mAh)** : **~10–12 jours** (Montage standard sans MOSFET) ou **~12–16 mois** (Montage optimisé avec coupure MOSFET 5V).
* **[`arduino/.../birdie_standalone.ino`](./arduino/birdie_standalone/birdie_standalone.ino)** : cycle officiel v1 direct (10 min sain, 2 min alerte, 2h cooldown). Autonomie : **~10–12 jours** (standard) / **~18 mois** (avec MOSFET) 🏆.
* **[`esphome/standalone.yaml`](./esphome/standalone.yaml)** : version v1 compilable via ESPHome avec radios neutralisées. Autonomie : **~8–10 jours** (standard) / **~10–12 mois** (avec MOSFET).

---

### 🔵 Famille 2 : Connecté Basse Consommation (Home Assistant — Zigbee / BLE)

Le compromis parfait : vos données remontent en temps réel dans Home Assistant avec la plus faible consommation radio possible !

* **⭐ [`arduino/.../birdie_bthome.ino`](./arduino/birdie_bthome/birdie_bthome.ino) (Nouveau - Le plus simple pour Home Assistant)** :
  * **Diffusion BLE BTHome V2** : émet un paquet publicitaire Bluetooth passif en seulement **250 ms** à chaque réveil.
  * **Auto-Discovery native** : reconnu instantanément par Home Assistant (via Bluetooth natif ou ESP32 Bluetooth Proxy) sans taper une seule ligne de code !
  * **Données exposées** : CO2 (ppm), Température (°C), Humidité (%), Batterie (%) et Tension (V).
  * **Gazouillis buzzer (D3 / GPIO21)**, alerte visuelle batterie et calibration FRC inclus.
  * **Autonomie (sur 2600 mAh)** : **~9–11 jours** (standard) / **~10–14 mois** (avec coupure MOSFET 5V).
* **[`arduino/.../birdie_zigbee.ino`](./arduino/birdie_zigbee/birdie_zigbee.ino) (Zigbee 3.0 Natif)** :
  * Rejoint directement votre réseau Zigbee existant (compatible Zigbee2MQTT et ZHA).
  * 🌙 **Mode Nuit intégré (22h–7h)** : 1 seule mesure par heure la nuit et servomoteur silencieux.
  * Appairage automatique au premier démarrage (maintien 3s du bouton BOOT / GPIO9 pour réinitialiser et ré-appairer).
  * **Autonomie (sur 2600 mAh)** : **~9–11 jours** (standard) / **~10–14 mois** (avec coupure MOSFET 5V).

---

### 🟡 Famille 3 : Connecté Wi-Fi classique (Home Assistant)

Pour ceux qui veulent utiliser le Wi-Fi de leur box sans antenne Bluetooth Proxy ni clé Zigbee.

* **⭐ [`esphome/v1.yaml`](./esphome/v1.yaml) (Recommandé sur batterie avec Wi-Fi)** :
  * Cycle dynamique avec **sommeil nocturne prolongé (22h–7h)** jusqu'au matin si l'air est sain.
  * Surveillance batterie LiPo intégrée et Cooldown 2h. Autonomie : **~5–7 jours** (standard) / **~3–4 mois** (avec MOSFET).
* **[`esphome/v2.yaml`](./esphome/v2.yaml) (Recommandé sur secteur permanent USB-C)** :
  * Réveil et mesure chaque minute avec règle des 10 minutes consécutives.
  * Idéal branché en continu sur un chargeur USB-C (sans batterie).

---

### Matrice comparative des 7 firmwares

| Caractéristique | v1 (`v1.yaml`) | v2 (`v2.yaml`) | standalone (`standalone.yaml`) | Arduino v1 (`standalone.ino`) | Arduino v2 (`standalone_v2.ino`) ⭐ | BTHome (`birdie_bthome.ino`) 📡 | Zigbee (`birdie_zigbee.ino`) 📻 |
|---|---|---|---|---|---|---|---|
| **Famille** | Wi-Fi classique | Wi-Fi classique | Hors-ligne | Hors-ligne | **Hors-ligne** | **Basse Conso** | **Basse Conso** |
| **Connectivité** | Wi-Fi + HA API | Wi-Fi + HA API | **Aucune (0 RF)** | **Aucune (0 RF)** | **Aucune (0 RF)** | **Bluetooth BTHome V2** | **Zigbee 3.0 (ZHA/Z2M)** |
| **Auto-Discovery HA** | Oui (ESPHome) | Oui (ESPHome) | Non | Non | Non | **Oui (BTHome natif)** | **Oui (ZHA/Z2M)** |
| **Règle descente** | Direct (> 1000 ppm) | **10 min conséc.** | Direct (> 1000 ppm) | Direct (> 1000 ppm) | **10 min conséc.** | **10 min conséc.** | **10 min conséc.** |
| **Règle remontée** | < 950 ppm | < 950 ppm | < 950 ppm | < 950 ppm | < 950 ppm | < 950 ppm | < 950 ppm |
| **Alerte batterie** | Sensor HA | Sensor HA | Non | Alerte servo | **Alerte servo** | **Alerte servo + Sensor** | **Cluster Zigbee** |
| **Mode Nuit (22h-7h)** | Oui (sommeil matin) | Non | Non | Non | Non | Non | **Oui (1 mesure / h)** 🌙 |
| **Calibration FRC** | Non | Non | Non | Non | **Oui (Bouton BOOT)** | **Oui (Bouton BOOT)** | Non |
| **Buzzer gazouillis** | Non | Non | Non | Non | **Oui (D3 / GPIO21)** | **Oui (D3 / GPIO21)** | Non |
| **Autonomie Montage Standard** *(1)* | **~5 à 7 j** | **~2 à 4 j** *(secteur)* | **~8 à 10 j** | **~10 à 12 j** | **~10 à 12 j** | **~9 à 11 j** | **~9 à 11 j** |
| **Autonomie Avec MOSFET 5V** *(2)* | **~3 à 4 mois** | **~10–12 j** *(secteur)* | **~10 à 12 mois** | **~18 mois** 🏆 | **~12 à 16 mois** | **~10 à 14 mois** 🌟 | **~10 à 14 mois** 🌟 |

*(1) **Montage Standard** : servomoteur SG90 branché directement sur le 5V du booster MT3608 (courant de repos passif du servo ~10–12 mA continu H24).*  
*(2) **Montage Optimisé** : présence d'un transistor MOSFET (ou Load Switch) coupant physiquement le 5V du servo et du booster pendant la veille profonde.*



***

## 🚀 Comment flasher le code sur le XIAO ESP32C6

Le projet propose **7 firmwares** adaptés à vos besoins :
* **Connectés basse consommation ou 100% hors-ligne** (Zigbee, BLE BTHome V2, Standalone v1/v2) ➔ Flasher via **VS Code (Méthode 1)** ou **Arduino IDE (Méthode 2)**.
* **Connectés Wi-Fi** (ESPHome v1 / v2) ➔ Flasher via **ESPHome Web (Méthode 3)** ou **Home Assistant (Méthode 4)**.

---

### Méthode 1 : Via VS Code & PlatformIO (Recommandé, simple et rapide) 💻
Si vous utilisez déjà **Visual Studio Code**, aucun compilateur externe n'est requis :
1. Installez l'extension **PlatformIO IDE** depuis l'onglet Extensions de VS Code (`platformio.platformio-ide`).
2. Ouvrez le dossier du projet dans VS Code.
3. Dans le fichier [`platformio.ini`](./platformio.ini), choisissez le firmware à compiler en décommentant la ligne souhaitée (par défaut `arduino/birdie_zigbee`).
4. Branchez votre XIAO ESP32-C6 en USB-C.
5. Cliquez sur la flèche **`→` (PlatformIO: Upload)** dans la barre d'état tout en bas de VS Code (ou via l'icône alien 👽 PlatformIO > *Project Tasks* > *Upload*).

> 💡 **Astuce si votre carte dort déjà (Deep-Sleep) et que le port USB n'apparaît pas :**  
> Maintenez enfoncé le petit bouton **B (BOOT)** sur le XIAO, appuyez brièvement sur le bouton **R (RESET)** (ou branchez le câble USB), puis relâchez le bouton **B**. La carte se fige en mode Bootloader ROM : elle ne s'endort plus et son port USB reste ouvert en permanence pour le flash !

---

### Méthode 2 : Via Arduino IDE (Alternative classique) ⚡
1. Téléchargez et installez l'**[Arduino IDE](https://www.arduino.cc/en/software)** (v2.x).
2. Dans `Fichier > Préférences`, ajoutez l'URL du gestionnaire de cartes ESP32 :
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. Dans `Outils > Type de carte > Gestionnaire de cartes`, installez le package **esp32** par *Espressif Systems* (**v3.0.0 ou ultérieure** obligatoire pour l'ESP32-C6 et le Zigbee natif).
4. Installez les deux bibliothèques requises via `Outils > Gérer les bibliothèques` :
   - **Sensirion I2C SCD4x** par *Sensirion*
   - **ESP32Servo** par *Kevin Harrington* *(requis pour BTHome / Standalone ; `birdie_zigbee` et `birdie_hardware_test` utilisent le PWM LEDC natif ESP32 Core 3.x)*
5. Ouvrez le fichier correspondant à votre usage :
   - `arduino/birdie_bthome/birdie_bthome.ino` *(⭐ Recommandé connecté BLE : Auto-découverte HA)*
   - `arduino/birdie_zigbee/birdie_zigbee.ino` *(Pour réseau domotique Zigbee 3.0 / Zigbee2MQTT / ZHA)*
   - `arduino/birdie_standalone_v2/birdie_standalone_v2.ino` *(⭐ Recommandé hors-ligne : 10 min, alerte batterie, FRC, buzzer)*
   - `arduino/birdie_standalone/birdie_standalone.ino` *(Logique v1 directe)*
   - `arduino/birdie_hardware_test/birdie_hardware_test.ino` *(Banc d'essai matériel sans Deep-Sleep pour valider le PCB)*
6. Si vous flashez la version **Zigbee**, sélectionnez impérativement dans le menu `Outils` :
   - **Zigbee Mode** : `Zigbee ED (End Device)`
   - **Partition Scheme** : `Zigbee 4MB with spiffs`
7. Sélectionnez la carte **Seeed Studio XIAO ESP32C6** et le port USB correspondant, puis cliquez sur **Téléverser**.

---

### Méthode 3 : Via ESPHome Web (Pour les versions Wi-Fi, sans installation) 🌐
1. Branchez votre XIAO ESP32C6 à votre ordinateur via un câble USB-C (supportant les données).
2. Ouvrez le navigateur **Google Chrome** ou **Microsoft Edge** et allez sur [ESPHome Web](https://web.esphome.io/).
3. Cliquez sur **Connect** et sélectionnez le port série de votre XIAO dans la fenêtre qui s'ouvre.
4. Cliquez sur **Install** puis choisissez le fichier de configuration de ce dépôt (ex: `esphome/v1.yaml` ou `esphome/v2.yaml`).
5. Renseignez vos identifiants Wi-Fi lorsque cela vous est demandé et patientez.

---

### Méthode 4 : Via Home Assistant (Module ESPHome) 🏠
1. Ouvrez Home Assistant et allez dans le module complémentaire **ESPHome**.
2. Créez un nouvel appareil (bouton **New Device**), nommez-le et choisissez **ESP32-C6**.
3. Copiez le contenu de `esphome/v1.yaml` (ou `esphome/v2.yaml`) et collez-le dans l'éditeur de configuration.
4. Branchez le XIAO à la machine hébergeant Home Assistant, ou utilisez la méthode *Plug into this computer* pour flasher via le navigateur.
5. Cliquez sur **Install** et patientez pendant la création du firmware.

---

### 🔗 Appairage et intégration domotique

#### Pour le firmware Zigbee 3.0 (`birdie_zigbee.ino`) :
1. Dans **Zigbee2MQTT** ou **Home Assistant ZHA**, cliquez sur **"Autoriser l'appairage"** (*Permit join*).
2. Au premier allumage, le Birdie effectue un test de course du servomoteur, puis cherche automatiquement le réseau et s'associe.
3. **Deux modes d'alimentation configurables** au début du fichier :
   - `PERMANENT_POWERED = false` (**Mode Batterie**) : Fonctionne en *Smart Eco Mode* (veille de 5 min en air sain, bascule à 60s dès que $CO_2 > 1000$ ppm pour compter les 10 min réelles, et 5 min quand l'oiseau est en bas).
   - 🌙 **Mode Nuit Basse Consommation intégré (22h00 à 07h00)** : L'horloge interne RTC (initialisée automatiquement au téléversement) bascule le Birdie en sommeil profond prolongé d'**1 heure par mesure** (3 600 s) avec servomoteur silencieux la nuit. Autonomie décuplée !
   - `PERMANENT_POWERED = true` (**Mode Secteur USB**) : Le Zigbee reste connecté en continu 24h/24 sans mise en veille, avec mesure et mise à jour fluide toutes les 30 secondes.
4. **Réinitialisation usine / Nouvel appairage** : En cas de changement de réseau ou de coordinateur, maintenez le bouton physique **BOOT (GPIO9)** enfoncé pendant **3 secondes**. L'appareil efface ses anciens identifiants Zigbee et relance immédiatement une recherche propre.

#### Pour le firmware Bluetooth BTHome V2 (`birdie_bthome.ino`) :
* **Zéro configuration requise** : dès que le Birdie est allumé, Home Assistant (via une clé Bluetooth ou un ESP32 Bluetooth Proxy) le détecte automatiquement avec une notification *"Nouvel appareil BTHome découvert"* ! Cliquez simplement sur **Configurer**.



***

## 🏠 Home Assistant — Conserver la dernière valeur

Quand l'ESP est en sommeil profond (*Deep-Sleep*), les entités natives d'ESPHome passent à l'état `unavailable`. Pour conserver un affichage continu et de beaux graphiques sans coupures, utilisez les **template sensors** fournis dans [`homeassistant/templates.yaml`](./homeassistant/templates.yaml).

### Intégration dans `configuration.yaml`

Ajoutez cette ligne dans votre fichier `configuration.yaml` de Home Assistant :

```yaml
template: !include templates.yaml
```

Ou copiez directement les capteurs suivants :

```yaml
template:
  - sensor:
      - name: "CO2 Derniere Valeur"
        unique_id: co2_derniere_valeur
        unit_of_measurement: "ppm"
        device_class: carbon_dioxide
        state_class: measurement
        state: >
          {{ states('sensor.qualite_air_xiao_co2')
             if has_value('sensor.qualite_air_xiao_co2')
             else this.state }}

      - name: "Temperature Derniere Valeur"
        unique_id: temperature_derniere_valeur
        unit_of_measurement: "°C"
        device_class: temperature
        state_class: measurement
        state: >
          {{ states('sensor.qualite_air_xiao_temperature')
             if has_value('sensor.qualite_air_xiao_temperature')
             else this.state }}

      - name: "Humidite Derniere Valeur"
        unique_id: humidite_derniere_valeur
        unit_of_measurement: "%"
        device_class: humidity
        state_class: measurement
        state: >
          {{ states('sensor.qualite_air_xiao_humidite')
             if has_value('sensor.qualite_air_xiao_humidite')
             else this.state }}

      - name: "Batterie Birdie Tension"
        unique_id: birdie_batterie_tension
        unit_of_measurement: "V"
        device_class: voltage
        state_class: measurement
        state: >
          {{ states('sensor.qualite_air_xiao_batterie_tension')
             if has_value('sensor.qualite_air_xiao_batterie_tension')
             else this.state }}

      - name: "Batterie Birdie Pourcentage"
        unique_id: birdie_batterie_pourcentage
        unit_of_measurement: "%"
        device_class: battery
        state_class: measurement
        state: >
          {{ states('sensor.qualite_air_xiao_batterie_pourcentage')
             if has_value('sensor.qualite_air_xiao_batterie_pourcentage')
             else this.state }}
```


***

## 🔒 Déploiement Docker — ESPHome Dashboard

Pour héberger ESPHome dans Docker derrière un reverse proxy (Traefik, NGINX, etc.) :

```yaml
services:
  esphome:
    container_name: esphome
    image: ghcr.io/esphome/esphome:latest
    environment:
      - USERNAME=admin
      - PASSWORD=motdepassefort        # ⚠️ À changer absolument
    volumes:
      - /opt/docker/esphome:/config
      - /etc/localtime:/etc/localtime:ro
    restart: unless-stopped
networks:
  default:
    name: proxy
    external: true
```

> ⚠️ **Sécurité** : penser aussi à changer le mot de passe du fallback AP (`BirdieDIYFallback`) dans les fichiers YAML ESPHome avant de flasher. La valeur par défaut `12345678` est volontairement simpliste pour les tests.

***

## 📊 Entités Home Assistant disponibles

| Entité | Type | Unité |
|---|---|---|
| `sensor.qualite_air_xiao_co2` | CO2 temps réel | ppm |
| `sensor.qualite_air_xiao_temperature` | Température temps réel | °C |
| `sensor.qualite_air_xiao_humidite` | Humidité temps réel | % |
| `sensor.co2_derniere_valeur` | CO2 (dernière valeur connue) | ppm |
| `sensor.temperature_derniere_valeur` | Température (dernière valeur connue) | °C |
| `sensor.humidite_derniere_valeur` | Humidité (dernière valeur connue) | % |
| `sensor.qualite_air_xiao_batterie_tension` | Tension batterie *(optionnel, nécessite R1/R2)* | V |
| `sensor.qualite_air_xiao_batterie_pourcentage` | % batterie *(optionnel, nécessite R1/R2)* | % |
| `sensor.qualite_air_xiao_etat_birdie` | État textuel ("Bon - Air frais", "Mauvais - Ouvrez les fenêtres !", "Repos / Cooldown (2h)") | — |

***

## ⏱️ Estimations réalistes d'autonomie pour chaque firmware

L'autonomie réelle d'un Birdie DIY dépend de deux facteurs capitaux :
1. **Le câblage matériel du servomoteur SG90 (Standard vs Optimisé avec MOSFET)** :
   * **Montage Standard (Sans MOSFET)** : Le fil rouge (5V) du servo SG90 est branché directement en sortie du convertisseur élévateur MT3608. Même avec le PWM coupé (`detach()`), l'électronique interne du servo consomme **5 à 8 mA** sous 5V. Avec le rendement du booster 3.7V $\rightarrow$ 5V, cela tire **10 à 13 mA continus H24 sur la batterie LiPo** (~250 à 300 mAh/jour). L'autonomie plafonne donc à **1 à 2 semaines**, quel que soit le firmware !
   * **Montage Optimisé (Avec coupure MOSFET 5V)** : Un petit transistor MOSFET canal P (ex: AO3401A ou IRLML6402) ou un module *Load Switch* coupe le 5V du servo et du booster pendant la veille. Le courant de repos s'effondre à **< 40 µA** (ESP32 en deep-sleep + SCD41 en `powerDown()`). L'autonomie bondit alors à **plusieurs mois voire plus d'un an** !
2. **La présence ou l'absence d'ondes radio (Wi-Fi vs Zigbee/BLE vs Hors-ligne)**.

---

### 📊 Tableau comparatif des autonomies réelles

Voici les estimations calculées pour les 3 types de batteries les plus utilisés :
* **LiPo compacte (1 200 mAh)** : format plat logé sous le socle
* **Cellule 18650 standard (2 600 mAh)** : format cylindrique classique
* **Cellule 18650 haute capacité (3 500 mAh)** : cellules de marque (Panasonic NCR18650B, LG, Samsung)

| Firmware | Fréquence de réveil | Consommation active | **Montage Standard** *(Sans MOSFET)*<br>🔋 1200 mAh / 2600 mAh / 3500 mAh | **Montage Optimisé** *(Avec MOSFET 5V)*<br>🔋 1200 mAh / 2600 mAh / 3500 mAh |
|---|---|---|---|---|
| **`esphome/v2.yaml`** | **1 minute fixe** (Wi-Fi) | ~18 s @ 75 mA (~340 mAh/j) | **~2 à 3 j** / **~5 à 7 j** / **~8 à 10 j** | **~3 j** / **~7 j** / **~10 j** *(recommandé USB)* |
| **`esphome/v1.yaml`** | 10 min jour / nuit HA | ~16 s @ 70 mA (~31 mAh/j) | **~4 j** / **~8 à 9 j** / **~11 à 13 j** | **~1.2 mois** / **~2.5 à 3 mois** / **~3.5 à 4 mois** |
| **`esphome/standalone.yaml`** | 10 min fixe (0 RF) | ~6.5 s @ 25 mA (~11 mAh/j) | **~4.5 j** / **~9 à 10 j** / **~13 j** | **~3 mois** / **~7 à 8 mois** / **~10 à 11 mois** |
| **`birdie_standalone_v2.ino` (Strict)** ⚡ | 1 min fixe (0 RF) | ~5.2 s @ 5 mA (~14.4 mAh/j) | **~4 j** / **~9 j** / **~12 j** | **~2.5 mois** / **~5.5 mois** / **~7 à 8 mois** |
| **`birdie_standalone_v2.ino` (Smart Éco)** 🌟 | 5 min jour / 1 min alerte | ~5.2 s @ 5 mA (~6.7 mAh/j) | **~4.5 j** / **~9 à 10 j** / **~13 j** | **~5 mois** / **~11 à 12 mois** / **~15 à 16 mois** |
| **`birdie_standalone.ino` (v1)** 🏆 | 10 min (0 RF, repos 2h) | ~5.2 s @ 5 mA (~5.3 mAh/j) | **~5 j** / **~10 à 11 j** / **~14 j** | **~6 mois** / **~13 à 14 mois** / **~18 mois** 🏆 |
| **`birdie_bthome.ino` (BTHome V2)** 📡 | 5 min (BLE 250 ms) | ~5.3 s @ 6 mA (~7.2 mAh/j) | **~4.5 j** / **~9 à 10 j** / **~13 j** | **~4.5 mois** / **~10 à 11 mois** / **~14 mois** 🌟 |
| **`birdie_zigbee.ino` (Zigbee 3.0)** 📻 | 5 min jour / **1h nuit (22h-7h)** | ~5.5 s @ 12 mA (~7.5 mAh/j) | **~4.5 j** / **~9 à 10 j** / **~13 j** | **~4.5 mois** / **~10 à 11 mois** / **~14 mois** 🌟 |

---

### 🔍 Analyse détaillée des consommations

#### 1. Pourquoi le Montage Standard plafonne-t-il à ~10–12 jours ?
* Le servomoteur SG90 intègre un circuit de commande interne alimenté en permanence par le 5.0 V du module MT3608.
* Même lorsque le signal PWM est arrêté (`airServo.detach()`), la consommation résiduelle du servo est de **~5 à 8 mA**.
* Le convertisseur MT3608 convertissant du 3.7 V vers 5.0 V avec ~80 % de rendement, cela représente **~10 à 13 mA permanents tirés sur la batterie LiPo**.
* En 24 heures : $11\text{ mA} \times 24\text{ h} = \mathbf{264\text{ mAh / jour}}$ de consommation passive continue.
* Sur une batterie 18650 de 2 600 mAh : $2600 / 264 \approx \mathbf{10\text{ jours}}$.

#### 2. Comment le Montage Optimisé (MOSFET) dépasse-t-il 1 an ?
* En ajoutant un petit transistor MOSFET canal P commandé par un GPIO du XIAO, le 5V du MT3608 et du servo est **totalement coupé** pendant le sommeil profond.
* Le capteur Sensirion SCD41 est placé en veille profonde (`scd4x.powerDown()`), ne consommant que **18 µA**.
* L'ESP32-C6 en Deep-Sleep ne consomme que **~15 µA**.
* Consommation de veille totale : **~35 µA** ($\approx 0.8\text{ mAh / jour}$).
* La consommation globale journalière tombe à seulement **~8 mAh / jour** !
* Sur une cellule 18650 de 2 600 mAh : $2600 / 8 \approx \mathbf{325\text{ jours (~11 mois)}}$ !

#### 3. L'impact du nouveau Mode Nuit Zigbee (22h00 – 07h00)
* La nuit, les fenêtres sont fermées et le $CO_2$ dépasse souvent 1 000 ppm. Sans mode nuit, l'appareil se réveillait toutes les 2 à 5 minutes (jusqu'à 300 réveils par nuit !).
* Avec le **Mode Nuit 1 mesure / heure**, le nombre de réveils nocturnes est divisé par 12 (seulement 9 réveils sur toute la nuit), et le servomoteur reste parfaitement silencieux.

---

### 💡 Astuces matérielles pour battre des records d'autonomie

1. **Couper l'alimentation du Boost MT3608 et du SG90** :
   Le convertisseur boost MT3608 consomme ~0.2 à 0.5 mA à vide même quand le servo ne bouge pas. En ajoutant un petit transistor MOSFET canal P (ou un commutateur de charge type TPS22918) commandé par une broche GPIO du XIAO, le 5V du servo peut être totalement coupé pendant le Deep-Sleep.
2. **Utiliser une batterie avec PCM intégré** :
   La protection basse tension DW01A protège la batterie contre la décharge profonde (seuil à 2.4–3.0 V).
3. **Sur les versions connectées** :
   Le paramètre `fast_connect: true` (déjà activé dans les YAML) permet de mémoriser le canal Wi-Fi pour économiser jusqu'à 3 secondes de scan radio à chaque réveil.

***

## 🖨️ Pièces imprimées en 3D

Les fichiers STL, 3MF et sources OpenSCAD sont organisés dans le dossier [`/parts/`](./parts/) :

| Dossier | Fichier | Rôle / Description |
|---|---|---|
| `parts/` | `birdie.3mf` | Projet 3MF complet multi-pièces prêt à trancher (Bambu Studio / OrcaSlicer) |
| `parts/bird/` | `corp.3mf` | Corps principal de l'oiseau (aiguille pivotante) |
| `parts/bird/` | `aile1.3mf` | Aile avant de l'oiseau |
| `parts/bird/` | `aile2.3mf` | Aile arrière de l'oiseau |
| `parts/box/` | `body.stl` | Boîtier principal accueillant le XIAO, le SCD41 et la batterie |
| `parts/box/` | `case.stl` | Façade / couvercle avant ajouré |
| `parts/box/` | `axe.stl` | Axe d'entraînement mécanique reliant le palonnier SG90 à l'oiseau |
| `parts/box/` | `box-code.scad` | Code source OpenSCAD paramétrique du boîtier |
| `parts/support/` | `pied.stl` | Support incliné pour poser le Birdie sur un meuble ou un bureau |
| `parts/support/` | `pied-code.scad` | Code source OpenSCAD du pied de support |

> **Paramètres d'impression conseillés** : PLA ou PETG, hauteur de couche 0.20 mm, remplissage 20% (remplissage 100% conseillé pour `axe.stl`), supports recommandés pour le boîtier.

### 📸 Aperçu du montage réel et intégration interne

<p align="center">
  <img src="docs/images/birdie_interior_top.jpg" alt="Vue de dessus intérieure du boîtier" width="48%">
  &nbsp;
  <img src="docs/images/birdie_interior_angle.jpg" alt="Vue d'angle du montage PCB et de la batterie 18650" width="48%">
</p>

L'intégration mécanique et électronique tire pleinement parti du boîtier cylindrique :
* **Plaque PCB verticale sur glissières** : Tous les composants principaux (XIAO ESP32-C6, régulateur élévateur MT3608, pont diviseur de tension) sont soudés sur une plaque de prototypage perforée découpée aux dimensions (~30 × 70 mm). Elle s'insère directement dans les glissières verticales moulées dans le boîtier.
* **Cellule Li-ion 18650** : Logée sur le côté pour offrir une autonomie record (3800 mAh).
* **Port de recharge USB-C (TP4056)** : Positionné au fond du boîtier avec la prise USB-C alignée avec la découpe extérieure pour recharger facilement sans démontage.
* **Capteur SCD41 & Servomoteur SG90** : Fixés au centre pour aligner l'axe mécanique d'entraînement avec l'oiseau extérieur et assurer une bonne circulation de l'air ambiant vers la chambre NDIR.
* **Fermeture par inserts M3** : 4 inserts filetés en laiton insérés à chaud au fer à souder garantissent un vissage propre et réversible de la façade avec des vis M3.

***

## 🔌 PCB Sur-Mesure (Carrier Board 71×30 mm) & Retour Terrain

Un **PCB double face sur-mesure (71 × 30 mm)** remplaçant les câbles volants et intégrant la coupure matérielle P-MOSFET (AO3401A sur `GPIO1`) est disponible dans [`hardware/PCB_CARRIER_BOARD.md`](./hardware/PCB_CARRIER_BOARD.md). Le dossier [`hardware/`](./hardware/) inclut les fichiers Gerber prêts pour JLCPCB ([`gerber_birdie_carrier_71x30.zip`](./hardware/gerber_birdie_carrier_71x30.zip)), le script générateur Gerber, la BOM/CPL ainsi que le firmware de validation [`arduino/birdie_hardware_test/birdie_hardware_test.ino`](./arduino/birdie_hardware_test/birdie_hardware_test.ino).

### 🧪 Retour terrain (prototype en cours de finalisation)

* **✅ Ce qui fonctionne bien en conditions réelles :**
  * Insertion mécanique du PCB 71 × 30 mm dans les glissières du boîtier 3D
  * Capteur CO2 **Sensirion SCD41** sur bus I2C (`D4/D5`, adresse `0x62`)
  * **Servomoteur SG90** (`D2/GPIO2`, désormais piloté via PWM LEDC natif ESP32 Core 3.x)
  * **Buzzer passif** (`D3/GPIO21`)
  * Appairage et fonctionnement **Zigbee 3.0** (`birdie_zigbee.ino`)
  * Mesure de tension batterie **ADC** (`A0/GPIO0`, pont 100 kΩ / 100 kΩ)
* **⚠️ Ce qui reste à finaliser / Point de vigilance (Boost 5V) :**
  * Le montage final sur batterie n'a pas encore pu être terminé suite à un souci sur le mini-module élévateur 5V **TPS61023** utilisé lors du test (surchauffe, sortie écroulée à ~0.24 V et chute de tension batterie lorsque la broche **`EN`** reste flottante ou si le brochage diffère de l'empreinte du PCB).
  * **Conseil :** vérifiez systématiquement la sérigraphie de votre module boost avant soudure par rapport à l'empreinte du PCB (`VIN / G / 5V / G`), et **reliez impérativement `EN` à `VIN`** sur tout module TPS61023 dépourvu de résistance de pull-up interne (ne jamais laisser `EN` flottante).
  * En attendant la fin du montage sur batterie, les autonomies indiquées dans la section précédente restent des **estimations théoriques calculées**.

***

## 📁 Structure du dépôt

```
birdie-diy/
├── README.md                            ← Ce document récapitulatif complet
├── README.en.md                         ← Version anglaise de ce document
├── platformio.ini                       ← Configuration de compilation VS Code / PlatformIO
├── esphome/
│   ├── v1.yaml                          ← Firmware v1 officiel (Wi-Fi + Home Assistant, cycle dynamique + batterie)
│   ├── v2.yaml                          ← Firmware v2 (Wi-Fi + Home Assistant, règle 10 min consécutives + batterie)
│   └── standalone.yaml                  ← Firmware ESPHome 100% hors-ligne (sans Wi-Fi ni BLE)
├── arduino/
│   ├── birdie_bthome/
│   │   └── birdie_bthome.ino            ← Firmware BLE BTHome V2 (Auto-découverte HA + buzzer, ~10–14 mois avec MOSFET) 📡
│   ├── birdie_standalone_v2/
│   │   └── birdie_standalone_v2.ino     ← Firmware Arduino C++ autonome (v2 + alerte batterie + FRC + buzzer, ~12–16 mois avec MOSFET) ⭐
│   ├── birdie_zigbee/
│   │   └── birdie_zigbee.ino            ← Firmware Zigbee 3.0 Natif ESP32-C6 (ZHA / Zigbee2MQTT, ~10–14 mois avec MOSFET) 📻
│   ├── birdie_standalone/
│   │   └── birdie_standalone.ino        ← Firmware Arduino C++ autonome (cycle v1 + monitoring batterie, ~18 mois avec MOSFET)
│   └── birdie_hardware_test/
│       └── birdie_hardware_test.ino     ← Banc d'essai matériel sans Deep-Sleep (validation I2C, ADC, MOSFET, servo, buzzer) 🧪
├── hardware/
│   ├── PCB_CARRIER_BOARD.md             ← Guide fabrication, soudure et brochage du PCB 71×30 mm
│   ├── gerber_birdie_carrier_71x30.zip  ← Archive Gerber prête pour JLCPCB
│   ├── make_perfect_gerber.py           ← Script générateur des fichiers Gerber & Excellon
│   ├── bom_birdie_carrier.csv           ← Nomenclature (BOM)
│   └── cpl_birdie_carrier.csv           ← Placement composants (CPL)
├── homeassistant/
│   └── templates.yaml                   ← Template sensors HA (CO2, Temp, Humidité, Tension & % Batterie)
├── docker/
│   └── docker-compose.yml               ← Déploiement du serveur ESPHome Dashboard
└── parts/
    ├── birdie.3mf                       ← Projet 3MF complet Bambu Studio / OrcaSlicer (plateaux multi-pièces)
    ├── bird/                            ← Fichiers 3MF individuels de l'oiseau (corps, ailes)
    │   ├── corp.3mf
    │   ├── aile1.3mf
    │   └── aile2.3mf
    ├── box/                             ← Boîtier principal, façade, axe et sources OpenSCAD
    │   ├── body.stl
    │   ├── case.stl
    │   ├── axe.stl
    │   ├── box-code.scad
    │   ├── pcb_test_template.scad       ← Gabarit OpenSCAD de vérification des glissières PCB
    │   └── pcb_test_template.stl        ← Gabarit 3D STL du PCB 71×30 mm
    └── support/                         ← Support de table et source OpenSCAD
        ├── pied.stl
        └── pied-code.scad
```

***

## 🆚 Birdie DIY vs Birdie® original

| Aspect | Birdie® original | Birdie DIY |
|---|---|---|
| **Prix** | ~149 € | ~15–25 € (composants) |
| **Capteur CO2** | Sensirion (NDIR suisse) | Sensirion SCD41 (même fabricant suisse) |
| **Connectivité** | Bluetooth propriétaire fermé | **Multi-protocoles au choix** : Wi-Fi (ESPHome), BLE ouvert (BTHome V2), Zigbee 3.0, ou 100% Hors-Ligne (0 RF) |
| **Application** | App Birdie® propriétaire | Home Assistant (open source), Apple Home, Alexa ou autonome |
| **Seuil descente** | > 1000 ppm pendant 10 min | Identique ✅ (`v2.yaml`, `standalone_v2.ino`, `bthome.ino`, `zigbee.ino`) |
| **Seuil remontée** | < 950 ppm (hystérésis) | Identique ✅ (toutes versions) |
| **Mouvement oiseau** | Mécanisme propriétaire silencieux | Servomoteur SG90 (discret, désactivé après 1.5s) |
| **Signal sonore** | Aucun | Gazouillis d'oiseau mélodieux (Buzzer passif optionnel) 🎵 |
| **Étalonnage SCD41** | Automatique (ASC) uniquement | Calibration forcée FRC (400 ppm) via bouton physique BOOT 🎯 |
| **Alimentation** | 3x piles AAA ou secteur | Batterie LiPo rechargeable USB-C ou USB permanent |
| **Design boîtier** | Plastique recyclé danois | Fichiers 3D imprimables + OpenSCAD modifiable + 3MF multi-plateaux |
| **Personnalisation** | Aucune | Firmware 100% open source et modifiable |
| **Autonomie sur batterie** | ~6 mois (piles AAA) | **~1–2 semaines** (montage standard) ou **~10–18 mois** avec coupure MOSFET 5V (estimations) 🏆 |

La principale force de cette version DIY réside dans sa **flexibilité totale** : vous pouvez l'utiliser aussi bien en objet nomade totalement déconnecté sans onde (idéal pour les écoles ou chambres), qu'en balise ultra-basse consommation connectée à Home Assistant en Bluetooth/Zigbee, ou encore en Wi-Fi classique.

***

## 🔮 Axes d'amélioration & Évolutions futures

Voici les pistes d'optimisation matérielle envisagées pour les prochaines évolutions du projet :

### 1. 🌙 Détection du cycle Jour/Nuit sans Wi-Fi (Photorésistance LDR)
* **Constat** : Sur les versions autonomes hors-ligne, l'ESP32 ne dispose pas d'horloge NTP et ignore l'heure réelle de la nuit.
* **Solution** : Ajouter une petite photorésistance LDR (référence **GL5516** ou **GL5528**, ~0.10 €) associée à une résistance de **10 kΩ** sur la broche analogique libre `GPIO1 (A1)`.
* **Bénéfice** : Bloque automatiquement les mouvements mécaniques du servo dans l'obscurité pour un silence total la nuit et allonge le Deep-Sleep pour maximiser l'autonomie.

### 2. ⚡ Coupure matérielle complète du Boost 5V (MOSFET Canal P)
* **Constat** : Le convertisseur élévateur 5V présente un courant de fuite à vide (0.2 à 0.5 mA) et le servo SG90 consomme ~5 à 8 mA même immobile.
* **Solution** : Intercaler un transistor MOSFET canal P (ex: **AO3401A** ou **IRLML6402**) piloté par `GPIO1` pour couper le 5V en dehors des 2 secondes de rotation — **désormais implémenté sur le [PCB Carrier Board](./hardware/PCB_CARRIER_BOARD.md)** (validation finale du boost 5V en cours).
* **Bénéfice** : Consommation en veille réduite à 0.0 µA sur la ligne moteur, portant l'autonomie estimée à **~10 à 18 mois sur batterie 18650** (2600 mAh).

### 3. 🪛 Boîtier 3D clipsable sans visserie (Fermeture Snap-fit)
* **Constat** : Tout le monde ne dispose pas d'un fer à souder pour insérer les inserts filetés en laiton M3.
* **Solution** : Proposer dans [`parts/box/box-code.scad`](./parts/box/box-code.scad) une variante de façade avec des ergots flexibles (clips) ou un verrouillage quart-de-tour.

***

## 📝 Licence

Ce projet est open source sous licence **MIT**.  
Il n'est pas affilié à Birdie® ou Birdie Design ApS.  
Pour le produit original : [birdie.design](https://birdie.design/fr)

***

## 🙏 Crédits

- Concept original : [Birdie® Fresh Air Monitor™](https://birdie.design/fr) — Birdie Design ApS (Danemark)
- Capteur CO2 : [Sensirion SCD41](https://sensirion.com/products/catalog/SCD41) (Suisse)
- Firmware : [ESPHome](https://esphome.io)
- Home Assistant : [home-assistant.io](https://www.home-assistant.io)
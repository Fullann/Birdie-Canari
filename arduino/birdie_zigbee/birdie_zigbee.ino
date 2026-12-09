/*
 * 🐦 Birdie DIY — Firmware Zigbee 3.0 Natif pour Seeed Studio XIAO ESP32-C6
 * 
 * Basé sur la bibliothèque officielle Arduino Zigbee d'Espressif (Core 3.x) :
 * - Compatible nativement avec Zigbee2MQTT et Home Assistant (ZHA)
 * - Capteur de CO2 (ppm) via ZigbeeCarbonDioxideSensor
 * - Capteur Température (°C) et Humidité (%) via ZigbeeTempSensor
 * - Niveau de batterie (%)
 * - Règle officielle Birdie : descente après 10 min > 1000 ppm, remontée < 950 ppm
 * 
 * ── Deux modes d'alimentation configurables ──────────────────────────────────
 * 1. Mode Batterie (PERMANENT_POWERED = false) :
 *    - Deep-Sleep basse consommation (12-18 mois d'autonomie)
 *    - Mesure SCD41 avant tout démarrage radio (élimine les chutes à 0)
 *    - Initialisation des clusters avec les vraies valeurs mesurées
 *    - Pas d'envoi en cas d'erreur de lecture I2C (conserve la valeur dans HA)
 * 
 * 2. Mode Secteur USB permanent (PERMANENT_POWERED = true) :
 *    - Zigbee connecté EN PERMANENCE (0 déconnexion, réactivité instantanée)
 *    - Mesures fluides et régulières dans loop() sans redémarrage à froid
 * 
 * Appairage (Pairing) :
 * - Au premier allumage, le Birdie entre automatiquement en mode appairage.
 * - Maintien du bouton BOOT (GPIO9) pendant 3 secondes = Réinitialisation usine & nouvel appairage.
 */

#include <Arduino.h>
#include <time.h>
#include <sys/time.h>
#ifndef ZIGBEE_MODE_ED
#define ZIGBEE_MODE_ED
#endif

#include <Wire.h>
#include <SensirionI2CScd4x.h>
#include "Zigbee.h"

// ── Configuration du mode d'alimentation ─────────────────────────────────────
// Mettez à 'true' si vous laissez le Birdie branché en USB sur secteur :
// Le Zigbee restera connecté en continu (0 déconnexion, réactivité maximale).
// Mettez à 'false' si vous utilisez une batterie LiPo (mode Deep-Sleep 5 min).
#define PERMANENT_POWERED       false

// Intervalles de sommeil en mode Batterie (Smart Eco Mode officiel) :
#define INTERVAL_NORMAL_SEC     300   // 5 minutes en air sain (< 1000 ppm)
#define INTERVAL_ALERT_SEC      60    // 1 minute pendant l'alerte (> 1000 ppm) pour compter les 10 min réelles
#define INTERVAL_DOWN_SEC       300   // 5 minutes quand l'oiseau est penché (évite 30 réveils/h la nuit !)

// ── Mode Nuit Basse Consommation (1 mesure / heure de 22h à 7h) ─────────────
#define NIGHT_MODE_ENABLED      true
#define NIGHT_START_HOUR        22    // Heure de début de la nuit (22h00)
#define NIGHT_END_HOUR          7     // Heure de fin de la nuit (07h00)
#define INTERVAL_NIGHT_SEC      3600  // 1 heure (3600 secondes) de veille entre 22h et 7h

// Intervalle de mesure en mode Secteur USB permanent (secondes)
#define MAINS_INTERVAL_SEC      30    // 30 secondes

// Offset de calibration de température (en °C) si besoin d'ajustement
// (ex: -1.5f pour baisser de 1.5°C, 0.0f par défaut)
#define TEMP_OFFSET_DEG_C       0.0f

// ── Broches matérielles ──────────────────────────────────────────────────────
#define PIN_I2C_SDA             22
#define PIN_I2C_SCL             23
#define PIN_SERVO               2
#define PIN_POWER_SERVO         1   // GPIO1 (D1 sur XIAO) - Coupure MOSFET 5V (0 µA en veille)
#define PIN_ADC_BATTERY         0   // GPIO0 (A0)
#define PIN_BOOT_BUTTON         9   // Bouton BOOT sur XIAO ESP32-C6

// ── Endpoints Zigbee ────────────────────────────────────────────────────────
#define ED_CO2_ENDPOINT         10
#define ED_TEMP_ENDPOINT        11

// ── Angles et seuils physiques Birdie ────────────────────────────────────────
// Mettez à 'true' si dans votre montage le sens est inversé
#define SERVO_INVERT            false

#if !SERVO_INVERT
  #define SERVO_ANGLE_UP        180 // Poussé au maximum pour redresser l'oiseau
  #define SERVO_ANGLE_DOWN      0   // Poussé au maximum pour la descente
#else
  #define SERVO_ANGLE_UP        0   // Inversé : 0° en haut
  #define SERVO_ANGLE_DOWN      180 // Inversé : 180° en bas
#endif

#define THRESHOLD_CO2_HIGH      1000
#define THRESHOLD_CO2_LOW       950
#define MINUTES_TO_DROP         10

// ── Variables d'état persistantes en mémoire RTC ────────────────────────────
RTC_DATA_ATTR bool bird_is_down = false;
RTC_DATA_ATTR bool is_first_boot = true;
RTC_DATA_ATTR int  consecutive_minutes_above = 0;
RTC_DATA_ATTR float last_valid_battery_volts = 0.0f;
RTC_DATA_ATTR bool rtc_clock_initialized = false;

SensirionI2CScd4x scd4x;

// Contrôle natif du servomoteur sans bibliothèque externe (ESP32 Core 3.x - LEDC)
void moveServoNative(int angleDeg) {
  uint32_t us = map(angleDeg, 0, 180, 500, 2500);
  uint32_t duty = (us * 16383) / 20000;
  ledcWrite(PIN_SERVO, duty);
}

// Instanciation des capteurs Zigbee
ZigbeeCarbonDioxideSensor zbCO2Sensor = ZigbeeCarbonDioxideSensor(ED_CO2_ENDPOINT);
ZigbeeTempSensor zbTempSensor = ZigbeeTempSensor(ED_TEMP_ENDPOINT);

// ── Mouvement du servomoteur (Sécurisé avec 2.5s d'alimentation) ─────────────
void moveBird(bool down) {
  if (bird_is_down == down && !is_first_boot) return;

  int targetAngle = down ? SERVO_ANGLE_DOWN : SERVO_ANGLE_UP;
  Serial.printf("[SERVO] 🔄 Actionnement servomoteur -> %s (Angle cible: %d°)\n",
                down ? "BAS (Aérer !)" : "HAUT (Air sain)",
                targetAngle);

  digitalWrite(PIN_POWER_SERVO, LOW); // Allume l'alimentation 5V Boost (P-MOSFET passant)
  delay(50); // Temps de stabilisation du 5V Boost

  ledcAttach(PIN_SERVO, 50, 14);
  moveServoNative(targetAngle);
  delay(2500); // 2.5 secondes complètes pour vaincre la friction et aller au bout
  ledcDetach(PIN_SERVO); // Coupe le PWM
  digitalWrite(PIN_POWER_SERVO, HIGH); // Coupe l'alimentation 5V Boost (0.0 µA en veille !)
  bird_is_down = down;
}

// ── Test visuel de la course au tout premier démarrage ──────────────────────
void testServoSwing() {
  Serial.println("\n[SERVO TEST] 🧪 Test de calibration de course complète...");
  digitalWrite(PIN_POWER_SERVO, LOW); // Allume l'alimentation 5V Boost
  delay(50);
  ledcAttach(PIN_SERVO, 50, 14);

  Serial.printf("[SERVO TEST] 1. Vers position HAUT (%d°)...\n", SERVO_ANGLE_UP);
  moveServoNative(SERVO_ANGLE_UP);
  delay(2000);

  Serial.printf("[SERVO TEST] 2. Vers position BAS (%d°)...\n", SERVO_ANGLE_DOWN);
  moveServoNative(SERVO_ANGLE_DOWN);
  delay(2500);

  Serial.printf("[SERVO TEST] 3. Retour position HAUT (%d°)...\n", SERVO_ANGLE_UP);
  moveServoNative(SERVO_ANGLE_UP);
  delay(2500);

  ledcDetach(PIN_SERVO);
  digitalWrite(PIN_POWER_SERVO, HIGH); // Coupe l'alimentation 5V Boost (0.0 µA !)
  bird_is_down = false;
  Serial.println("[SERVO TEST] ✅ Test terminé avec succès ! Oiseau prêt en HAUT.\n");
}

// ── Mesure lissée de la tension batterie (Multi-échantillonnage + Anti-spikes) ──
float readBatteryVoltage() {
  // 16 échantillons espacés de 2 ms pour éliminer le bruit haute fréquence de l'ADC
  uint32_t total_mv = 0;
  for (int i = 0; i < 16; i++) {
    total_mv += analogReadMilliVolts(PIN_ADC_BATTERY);
    delay(2);
  }
  uint32_t avg_mv = total_mv / 16;
  float v = (avg_mv * 2.0f) / 1000.0f; // Pont diviseur 100k/100k (facteur 2)

  // Filtre de plausibilité physique :
  // Une batterie chimique LiPo ne peut pas chuter brutalement de plus de 0.25V en 2 min
  // sans charge active. Si c'est le cas (bruit de commutation RF), on ignore le pic.
  if (last_valid_battery_volts > 2.8f && (last_valid_battery_volts - v > 0.25f)) {
    Serial.printf("[BATTERY] ⚠️ Pic parasite détecté (%.2f V ignoré, maintien %.2f V)\n", v, last_valid_battery_volts);
    return last_valid_battery_volts;
  }

  last_valid_battery_volts = v;
  return v;
}

int getBatteryPercentage(float v) {
  if (v >= 4.15f) return 100;
  if (v <= 3.25f) return 0;
  if (v > 3.80f)  return 60 + (int)((v - 3.80f) * (40.0f / (4.15f - 3.80f)));
  if (v > 3.65f)  return 20 + (int)((v - 3.65f) * (40.0f / (3.80f - 3.65f)));
  return (int)((v - 3.25f) * (20.0f / (3.65f - 3.25f)));
}

// ── Lecture robuste du capteur SCD41 (Anti-valeurs à 0) ──────────────────────
bool readSCD41(uint16_t &co2, float &temp, float &hum) {
#if PERMANENT_POWERED
  // En mode secteur permanent : lecture périodique en continu
  bool dataReady = false;
  uint16_t drErr = scd4x.getDataReadyFlag(dataReady);
  if (drErr != 0 || !dataReady) {
    return false;
  }
#else
  // En mode batterie : déclenchement Single-Shot
  uint16_t err = scd4x.measureSingleShot();
  if (err) {
    Serial.printf("[SCD41] ⚠️ Erreur measureSingleShot (%u), tentative périodique...\n", err);
    scd4x.startPeriodicMeasurement();
    delay(5000);
  } else {
    delay(5000); // 5000 ms nécessaires pour la conversion photo-acoustique NDIR
  }

  bool dataReady = false;
  for (int i = 0; i < 20; i++) {
    uint16_t drErr = scd4x.getDataReadyFlag(dataReady);
    if (drErr == 0 && dataReady) break;
    delay(100);
  }

  if (!dataReady) {
    Serial.println("[SCD41] ❌ Données non prêtes après timeout.");
    return false;
  }
#endif

  uint16_t rawCo2 = 0;
  float rawTemp = 0.0f;
  float rawHum = 0.0f;
  uint16_t readErr = scd4x.readMeasurement(rawCo2, rawTemp, rawHum);

  if (readErr != 0) {
    Serial.printf("[SCD41] ❌ Erreur lecture I2C/CRC (code %u)\n", readErr);
    return false;
  }

  // Contrôle de vraisemblance physique strict (élimine tout zéro accidentel)
  if (rawCo2 < 350 || rawCo2 > 10000 || rawTemp < -20.0f || rawTemp > 70.0f || rawHum < 0.0f || rawHum > 100.0f) {
    Serial.printf("[SCD41] ❌ Données physiques aberrantes ignorées (CO2: %u ppm, Temp: %.1f °C)\n", rawCo2, rawTemp);
    return false;
  }

  co2 = rawCo2;
  temp = rawTemp;
  hum = rawHum;
  return true;
}

// ── Envoi du rapport Zigbee ─────────────────────────────────────────────────
void sendDataReport(uint16_t co2, float temp, float hum, int batPct, float batVolts) {
  Serial.printf("[ZIGBEE REPORT] CO2: %u ppm | Temp: %.1f °C | Hum: %.1f %% | Bat: %d %% (%.2f V)\n",
                co2, temp, hum, batPct, batVolts);

  // Mise à jour et rapport CO2
  zbCO2Sensor.setCarbonDioxide((float)co2);
  zbCO2Sensor.report();

  // Mise à jour et rapport Température / Humidité / Batterie
  zbTempSensor.setTemperature(temp);
  zbTempSensor.setHumidity(hum);
  zbTempSensor.setBatteryPercentage(batPct);
  zbTempSensor.setBatteryVoltage((uint8_t)(batVolts * 10.0f)); // en 100mV (ex: 41 pour 4.1V)
  zbTempSensor.report();
  zbTempSensor.reportBatteryPercentage();
}

// ── Gestion du bouton BOOT (Appairage & Réinitialisation Usine) ──────────────
void checkBootButtonReset() {
  if (digitalRead(PIN_BOOT_BUTTON) == LOW) {
    delay(100);
    unsigned long pressStart = millis();
    while (digitalRead(PIN_BOOT_BUTTON) == LOW) {
      delay(50);
      if (millis() - pressStart > 3000) {
        Serial.println("\n[ZIGBEE] 🔄 Réinitialisation usine Zigbee demandée !");
        Zigbee.factoryReset();
        ESP.restart();
      }
    }
  }
}

// ── Gestion de l'horloge interne RTC & Mode Nuit (22h - 7h) ──────────────────
time_t getBuildEpoch() {
  const char *date_str = __DATE__; // "Mmm dd yyyy"
  const char *time_str = __TIME__; // "hh:mm:ss"

  char s_month[5];
  int day, year;
  int hour, minute, second;
  static const char month_names[] = "JanFebMarAprMayJunJulAugSepOctNovDec";

  sscanf(date_str, "%s %d %d", s_month, &day, &year);
  sscanf(time_str, "%d:%d:%d", &hour, &minute, &second);

  char *p = strstr(month_names, s_month);
  int month = p ? (p - month_names) / 3 : 0;

  struct tm t;
  memset(&t, 0, sizeof(t));
  t.tm_mon  = month;
  t.tm_mday = day;
  t.tm_year = year - 1900;
  t.tm_hour = hour;
  t.tm_min  = minute;
  t.tm_sec  = second;
  t.tm_isdst = -1;

  return mktime(&t);
}

void initClockIfNeeded() {
  if (!rtc_clock_initialized) {
    time_t build_epoch = getBuildEpoch();
    struct timeval tv = { .tv_sec = build_epoch, .tv_usec = 0 };
    settimeofday(&tv, NULL);
    rtc_clock_initialized = true;
    struct tm *t = localtime(&build_epoch);
    if (t) {
      Serial.printf("[CLOCK] 🕒 Horloge initialisée à l'heure locale de téléversement : %02d:%02d:%02d\n",
                    t->tm_hour, t->tm_min, t->tm_sec);
    }
  } else {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    if (t) {
      Serial.printf("[CLOCK] 🕒 Heure locale courante (RTC) : %02d:%02d:%02d\n",
                    t->tm_hour, t->tm_min, t->tm_sec);
    }
  }
}

bool isNightTime() {
#if NIGHT_MODE_ENABLED
  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  if (!t) return false;
  int h = t->tm_hour;
  if (NIGHT_START_HOUR > NIGHT_END_HOUR) {
    return (h >= NIGHT_START_HOUR || h < NIGHT_END_HOUR);
  } else {
    return (h >= NIGHT_START_HOUR && h < NIGHT_END_HOUR);
  }
#else
  return false;
#endif
}

// ── Logique officielle Birdie (10 min > 1000 ppm) avec Mode Nuit (22h - 7h) ──
void updateBirdLogic(uint16_t co2, uint32_t &next_sleep_sec) {
  // 🌙 1. Mode Nuit (22h00 à 07h00) : Mesure 1 fois par heure (3600s), moteur silencieux
  if (isNightTime()) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    Serial.printf("[NUIT] 🌙 Mode Nuit actif (%02d:%02d) : Sommeil d'1 heure (3600s), moteur silencieux.\n",
                  t ? t->tm_hour : 0, t ? t->tm_min : 0);
    next_sleep_sec = INTERVAL_NIGHT_SEC; // 3600 secondes = 1 heure
    return;
  }

  // ☀️ 2. Mode Jour : Comportement officiel Birdie
  if (!bird_is_down) {
    if (co2 > THRESHOLD_CO2_HIGH) {
      consecutive_minutes_above++;
      Serial.printf("[ALERTE] CO2 > 1000 ppm (%d/%d min)\n", consecutive_minutes_above, MINUTES_TO_DROP);
      if (consecutive_minutes_above >= MINUTES_TO_DROP) {
        Serial.println("[ACTION] 🚨 10 minutes consécutives dépassées -> Descente de l'oiseau !");
        moveBird(true);
        next_sleep_sec = INTERVAL_DOWN_SEC; // 5 min quand l'oiseau est penché
      } else {
        // En mode comptage alerte : on dort 60 secondes pour compter 1 min à la fois
        next_sleep_sec = INTERVAL_ALERT_SEC;
      }
    } else {
      if (consecutive_minutes_above > 0) {
        Serial.println("[INFO] Air repassé sous 1000 ppm. Compteur réinitialisé.");
      }
      consecutive_minutes_above = 0;
      next_sleep_sec = INTERVAL_NORMAL_SEC; // 5 min en air sain
    }
  } else {
    if (co2 < THRESHOLD_CO2_LOW) {
      Serial.printf("[INFO] Air assaini (< %d ppm). Remontée de l'oiseau.\n", THRESHOLD_CO2_LOW);
      moveBird(false);
      consecutive_minutes_above = 0;
      next_sleep_sec = INTERVAL_NORMAL_SEC; // 5 min en air sain
    } else {
      Serial.printf("[INFO] Air toujours pollué (%u ppm). Maintien en bas.\n", co2);
      next_sleep_sec = INTERVAL_DOWN_SEC;   // 5 min de veille
    }
  }
}

// ── Initialisation Zigbee avec valeurs par défaut valides ────────────────────
void configureAndStartZigbee(uint16_t initialCo2, float initialTemp, float initialHum) {
  // 1. Capteur CO2
  zbCO2Sensor.setManufacturerAndModel("Birdie-DIY", "Birdie-CO2-Monitor");
  zbCO2Sensor.setMinMaxValue(0, 5000);
  zbCO2Sensor.setDefaultValue((float)initialCo2); // Évite tout rapport initial à 0 !
  Zigbee.addEndpoint(&zbCO2Sensor);

  // 2. Capteur Temp / Hum / Batterie
  zbTempSensor.setManufacturerAndModel("Birdie-DIY", "Birdie-CO2-Monitor");
  zbTempSensor.setMinMaxValue(-10, 60);
  zbTempSensor.setDefaultValue(initialTemp);      // Évite tout rapport initial à 0.0 °C !
  zbTempSensor.addHumiditySensor(0, 100, 1, initialHum);
  zbTempSensor.setPowerSource(ZB_POWER_SOURCE_BATTERY, 100, 37);
  Zigbee.addEndpoint(&zbTempSensor);

  // 3. Démarrage de la pile Zigbee
  Serial.println("[ZIGBEE] Démarrage de la pile Zigbee...");
  if (!Zigbee.begin()) {
    Serial.println("[ZIGBEE] Erreur d'initialisation, redémarrage...");
    delay(1000);
    ESP.restart();
  }

  Serial.println("[ZIGBEE] Connexion / Recherche du réseau...");
  unsigned long startJoin = millis();
  while (!Zigbee.connected() && (millis() - startJoin < 45000)) {
    Serial.print(".");
    delay(500);
    checkBootButtonReset();
  }
  Serial.println();

  if (Zigbee.connected()) {
    Serial.println("[ZIGBEE] ✅ Connecté avec succès au coordinateur Zigbee !");
  } else {
    Serial.println("[ZIGBEE] ⚠️ Délai de connexion dépassé.");
  }
}

// ─────────────────────────────────────────────────────────────────────────────
// SETUP
// ─────────────────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(50);

  Serial.println("\n==========================================");
  Serial.printf("🐦 Birdie DIY — Zigbee 3.0 (Mode: %s)\n",
                PERMANENT_POWERED ? "Secteur Permanent (Toujours Connecté)" : "Batterie (Deep-Sleep)");
  Serial.println("==========================================");

  pinMode(PIN_BOOT_BUTTON, INPUT_PULLUP);
  pinMode(PIN_POWER_SERVO, OUTPUT);
  digitalWrite(PIN_POWER_SERVO, HIGH); // Éteint par défaut (0.0 µA en veille)

  // Initialisation de l'horloge interne RTC pour la gestion du mode nuit (22h - 7h)
  initClockIfNeeded();

  // 1. Initialisation I2C et stabilisation du bus
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  delay(100); // Laisse le temps aux lignes I2C de se stabiliser au réveil
  scd4x.begin(Wire);

#if PERMANENT_POWERED
  // En mode secteur : lancer les mesures périodiques automatiques
  scd4x.startPeriodicMeasurement();
#else
  // En mode batterie : réveiller le SCD41 de sa veille profonde (18 µA -> Idle)
  scd4x.wakeUp();
  // Arrêter d'éventuelles mesures périodiques pour single-shot
  scd4x.stopPeriodicMeasurement();
  delay(500); // 500 ms obligatoires selon la datasheet Sensirion
#endif

  if (TEMP_OFFSET_DEG_C != 0.0f) {
    scd4x.setTemperatureOffset(TEMP_OFFSET_DEG_C);
  }

  // Au premier démarrage physique (ou après flash / reset) :
  // Balancement complet Haut -> Bas -> Haut pour valider la course et vaincre la friction
  if (is_first_boot) {
    is_first_boot = false;
    consecutive_minutes_above = 0;
    testServoSwing();
  }

  // 2. Mesure physique AVANT de lancer la radio
  // (Ainsi, on a des données garanties et on ne rapporte JAMAIS 0)
  uint16_t co2 = 0;
  float temp = 0.0f, hum = 0.0f;
  bool measurementOk = false;

#if !PERMANENT_POWERED
  // En mode batterie, effectuer la mesure immédiatement
  measurementOk = readSCD41(co2, temp, hum);

  if (!measurementOk) {
    Serial.println("[AVERTISSEMENT] ❌ Échec mesure SCD41. Pas d'envoi radio pour préserver l'historique.");
    // Sommeil court de 60s pour retenter sans polluer Home Assistant avec des 0
    scd4x.powerDown();
    Wire.end();
    esp_sleep_enable_timer_wakeup(60ULL * 1000000ULL);
    esp_deep_sleep_start();
    return;
  }
#else
  // En mode secteur permanent : valeurs par défaut saines en attendant la 1ère mesure de loop()
  co2 = 450;
  temp = 20.0f;
  hum = 50.0f;
#endif

  // 3. Mesure de la batterie
  float batVolts = readBatteryVoltage();
  int batPercent = getBatteryPercentage(batVolts);

  // 4. Initialisation et connexion Zigbee
  configureAndStartZigbee(co2, temp, hum);

#if !PERMANENT_POWERED
  // ── Cycle Mode Batterie (Deep-Sleep) ───────────────────────────────────────
  if (Zigbee.connected()) {
    sendDataReport(co2, temp, hum, batPercent, batVolts);
    // 500 ms suffisent pour que la trame APS soit transmise sans gaspiller la batterie
    delay(500);
  }

  // Mise à jour de la mécanique de l'oiseau et durée du prochain sommeil
  uint32_t next_sleep_sec = INTERVAL_NORMAL_SEC;
  updateBirdLogic(co2, next_sleep_sec);

  // Extinction propre et mise en sommeil ultra basse consommation
  Serial.printf("[SLEEP] Mise en veille profonde pour %u secondes...\n", next_sleep_sec);
  Serial.flush();
  // Placer le capteur SCD41 en mode Low-Power Sleep (18 µA au lieu de 3.5 mA !)
  scd4x.powerDown();
  Wire.end();
  digitalWrite(PIN_POWER_SERVO, HIGH);
  gpio_hold_en((gpio_num_t)PIN_POWER_SERVO);
  esp_sleep_enable_timer_wakeup((uint64_t)next_sleep_sec * 1000000ULL);
  esp_deep_sleep_start();
#endif
}

// ─────────────────────────────────────────────────────────────────────────────
// LOOP (Actif uniquement en mode Secteur Permanent)
// ─────────────────────────────────────────────────────────────────────────────
void loop() {
#if PERMANENT_POWERED
  static unsigned long lastMeasureTime = 0;
  checkBootButtonReset();

  unsigned long currentInterval = isNightTime()
    ? ((unsigned long)INTERVAL_NIGHT_SEC * 1000UL)
    : ((unsigned long)MAINS_INTERVAL_SEC * 1000UL);

  if (millis() - lastMeasureTime >= currentInterval) {
    lastMeasureTime = millis();

    uint16_t co2 = 0;
    float temp = 0.0f, hum = 0.0f;

    if (readSCD41(co2, temp, hum)) {
      float batVolts = readBatteryVoltage();
      int batPercent = 100; // Toujours 100% sur secteur USB

      if (Zigbee.connected()) {
        sendDataReport(co2, temp, hum, batPercent, batVolts);
      }
      uint32_t dummy_sleep = 0;
      updateBirdLogic(co2, dummy_sleep);
    } else {
      Serial.println("[SCD41] En attente de nouvelles données prêtes...");
    }
  }

  delay(100);
#endif
}

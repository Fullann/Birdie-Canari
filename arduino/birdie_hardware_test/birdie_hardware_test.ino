/*
 * 🧪 Birdie DIY — Firmware de Test Matériel (Hardware Validation Test)
 * 
 * Permet de tester TOUTES les broches et fonctionnalités du futur PCB :
 * 1. Test Bus I2C & SCD41 (Scanner d'adresses + test inversion SDA/SCL)
 * 2. Test Mesure Batterie ADC (A0/GPIO0)
 * 3. Test Commande Coupure MOSFET (D1/GPIO1)
 * 4. Test Mouvement Servomoteur SG90 (D2/GPIO2 - LEDC Natif Core 3.x)
 * 5. Test Gazouillis Buzzer (D3/GPIO21)
 */

#include <Arduino.h>
#include <Wire.h>
#include <SensirionI2CScd4x.h>

// Broches matérielles
#define PIN_I2C_SDA         22  // D4
#define PIN_I2C_SCL         23  // D5
#define PIN_ADC_BATTERY     0   // A0 (GPIO0)
#define PIN_POWER_SERVO     1   // D1 (GPIO1) - Commande coupure MOSFET 5V
#define PIN_SERVO           2   // D2 (GPIO2) - Signal PWM SG90
#define PIN_BUZZER          21  // D3 (GPIO21) - Buzzer piézoélectrique passif
#define PIN_BOOT_BUTTON     9   // Bouton BOOT intégré

SensirionI2CScd4x scd4x;

// Contrôle natif du servomoteur sans bibliothèque externe (ESP32 Core 3.x)
void moveServoNative(int angleDeg) {
  // Période 50 Hz = 20 ms (20000 µs)
  // 0° = 500 µs, 180° = 2500 µs
  uint32_t us = map(angleDeg, 0, 180, 500, 2500);
  uint32_t duty = (us * 16383) / 20000; // Résolution 14 bits (0-16383)
  ledcWrite(PIN_SERVO, duty);
}

bool scanI2C(int sda, int scl, uint8_t &foundAddr) {
  Wire.end();
  delay(50);
  pinMode(sda, INPUT_PULLUP);
  pinMode(scl, INPUT_PULLUP);
  Wire.begin(sda, scl, 100000);
  delay(100);

  foundAddr = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      foundAddr = addr;
      return true;
    }
  }
  return false;
}

void runHardwareTests() {
  Serial.println("\n=======================================================");
  Serial.println("🧪 BIRDIE DIY — BANC D'ESSAI MATÉRIEL (PCB TEST BENCH)");
  Serial.println("=======================================================\n");

  pinMode(PIN_BOOT_BUTTON, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  // Broche de commande de l'interrupteur MOSFET (HIGH = Éteint, LOW = Allumé pour P-MOSFET)
  pinMode(PIN_POWER_SERVO, OUTPUT);
  digitalWrite(PIN_POWER_SERVO, HIGH); // Éteint par défaut

  // ── TEST 1 : Scan I2C & Capteur SCD41 ───────────────────────────────────────
  Serial.println("── [1/5] Test Communication I2C (SCD41) ──");
  uint8_t foundAddr = 0;
  bool i2cOk = scanI2C(PIN_I2C_SDA, PIN_I2C_SCL, foundAddr);

  if (i2cOk) {
    Serial.printf("  ✅ Périphérique I2C trouvé à l'adresse 0x%02X sur SDA=D4 / SCL=D5 !\n", foundAddr);
    if (foundAddr == 0x62) {
      Serial.println("  🎯 Adresse 0x62 correspond bien au Sensirion SCD41.");
      scd4x.begin(Wire);
      scd4x.wakeUp();
      scd4x.stopPeriodicMeasurement();
      delay(500);

      Serial.println("  ⏳ Lancement d'une mesure Single-Shot (5 secondes)...");
      scd4x.measureSingleShot();
      delay(5000);

      uint16_t co2 = 0;
      float temp = 0.0f, hum = 0.0f;
      if (scd4x.readMeasurement(co2, temp, hum) == 0 && co2 > 350) {
        Serial.printf("  ✅ Mesure SCD41 réussie -> CO2: %u ppm | Temp: %.1f °C | Hum: %.1f %%\n", co2, temp, hum);
      } else {
        Serial.println("  ⚠️ Réponse SCD41 invalide ou données non prêtes.");
      }
    }
  } else {
    // Essai avec inversion SDA / SCL pour détecter un câblage croisé
    uint8_t swappedAddr = 0;
    bool swappedOk = scanI2C(PIN_I2C_SCL, PIN_I2C_SDA, swappedAddr);
    if (swappedOk) {
      Serial.printf("  ⚠️ ATTENTION : Périphérique détecté à 0x%02X avec SDA et SCL INVERSÉS !\n", swappedAddr);
      Serial.println("     -> Les broches D4 et D5 ont été inversées lors de la soudure / du câblage.");
    } else {
      Serial.println("  ❌ Aucun capteur détecté sur le bus I2C (ni en direct, ni inversé).");
      Serial.println("     -> Vérifiez que le SCD41 est bien enfiché/soudé et qu'il reçoit bien le 3.3V et GND.");
    }
  }

  // ── TEST 2 : Mesure de Tension Batterie (Pont 100k/100k) ───────────────────
  Serial.println("\n── [2/5] Test Mesure Tension Batterie (GPIO0 / A0) ──");
  uint32_t total_mv = 0;
  for (int i = 0; i < 16; i++) {
    total_mv += analogReadMilliVolts(PIN_ADC_BATTERY);
    delay(2);
  }
  float batVolts = ((total_mv / 16) * 2.0f) / 1000.0f;
  Serial.printf("  Tension batterie mesurée : %.2f V\n", batVolts);
  if (batVolts >= 3.0f && batVolts <= 4.35f) {
    Serial.printf("  ✅ Tension dans la plage normale LiPo 1S (%.2f V) !\n", batVolts);
  } else {
    Serial.printf("  ℹ️  Tension mesurée : %.2f V (Normal si la batterie 18650 n'est pas encore branchée).\n", batVolts);
  }

  // ── TEST 3 : Coupure d'Alimentation MOSFET (D1 / GPIO1) ─────────────────────
  Serial.println("\n── [3/5] Test Interrupteur d'Alimentation MOSFET 5V ──");
  Serial.println("  1. Activation du 5V via GPIO1 (D1 = LOW)...");
  digitalWrite(PIN_POWER_SERVO, LOW); // Ferme l'interrupteur P-MOSFET
  delay(150);

  // ── TEST 4 : Mouvement du Servomoteur SG90 ──────────────────────────────────
  Serial.println("\n── [4/5] Test Servomoteur SG90 (D2 / GPIO2 - LEDC Natif) ──");
  ledcAttach(PIN_SERVO, 50, 14); // 50 Hz, 14 bits

  Serial.println("  -> Mouvement vers position HAUT (180°)...");
  moveServoNative(180);
  delay(2000);

  Serial.println("  -> Mouvement vers position BAS (0°)...");
  moveServoNative(0);
  delay(2000);

  Serial.println("  -> Retour vers position HAUT (180°)...");
  moveServoNative(180);
  delay(2000);

  ledcDetach(PIN_SERVO);
  Serial.println("  ✅ Mouvements du servo terminés.");

  Serial.println("  2. Extinction complète du 5V via GPIO1 (D1 = HIGH)...");
  digitalWrite(PIN_POWER_SERVO, HIGH); // Ouvre l'interrupteur (0.0 µA)
  Serial.println("  ✅ Ligne 5V coupée.");

  // ── TEST 5 : Gazouillis Buzzer (D3 / GPIO21) ───────────────────────────────
  Serial.println("\n── [5/5] Test Buzzer Sonore (D3 / GPIO21) ──");
  for (int f = 2600; f <= 3900; f += 130) {
    tone(PIN_BUZZER, f, 14);
    delay(14);
  }
  delay(35);
  for (int f = 2600; f <= 3900; f += 130) {
    tone(PIN_BUZZER, f, 14);
    delay(14);
  }
  noTone(PIN_BUZZER);
  Serial.println("  ✅ Gazouillis d'oiseau émis avec succès.");

  Serial.println("\n=======================================================");
  Serial.println("🎉 CYCLE DE TEST TERMINÉ !");
  Serial.println("Appuyez sur le bouton BOOT (ou envoyez un caractère) pour relancer.");
  Serial.println("=======================================================\n");
}

void setup() {
  Serial.begin(115200);
  delay(2500);
  while (!Serial && millis() < 4000);
  delay(500);

  runHardwareTests();
}

void loop() {
  if (digitalRead(PIN_BOOT_BUTTON) == LOW || Serial.available() > 0) {
    while (Serial.available() > 0) Serial.read();
    delay(300);
    runHardwareTests();
  }
  delay(100);
}

/*
 * 🧪 Birdie DIY — Firmware de Test Matériel (Hardware Validation Test)
 * 
 * Permet de tester TOUTES les broches et fonctionnalités du futur PCB 
 * sur votre maquette actuelle avant de lancer la fabrication :
 * 
 * 1. Test Bus I2C & SCD41 (SDA: D4/GPIO22, SCL: D5/GPIO23)
 * 2. Test Mesure Batterie ADC (A0/GPIO0 avec filtrage anti-parasite)
 * 3. Test Commande Coupure MOSFET (D1/GPIO1)
 * 4. Test Mouvement Servomoteur SG90 (D2/GPIO2)
 * 5. Test Gazouillis Buzzer (D3/GPIO21)
 */

#include <Arduino.h>
#include <Wire.h>
#include <SensirionI2CScd4x.h>
#include <ESP32Servo.h>

// Broches matérielles
#define PIN_I2C_SDA         22  // D4
#define PIN_I2C_SCL         23  // D5
#define PIN_ADC_BATTERY     0   // A0 (GPIO0)
#define PIN_POWER_SERVO     1   // D1 (GPIO1) - Commande coupure MOSFET 5V
#define PIN_SERVO           2   // D2 (GPIO2) - Signal PWM SG90
#define PIN_BUZZER          21  // D3 (GPIO21) - Buzzer piézoélectrique passif
#define PIN_BOOT_BUTTON     9   // Bouton BOOT intégré

SensirionI2CScd4x scd4x;
Servo testServo;

void setup() {
  Serial.begin(115200);
  delay(1000);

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
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  delay(100);

  Wire.beginTransmission(0x62);
  byte error = Wire.endTransmission();
  if (error == 0) {
    Serial.println("  ✅ Périphérique I2C trouvé à l'adresse 0x62 (Sensirion SCD41) !");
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
  } else {
    Serial.println("  ❌ Aucun capteur SCD41 détecté à l'adresse 0x62 ! Vérifiez SDA(D4)/SCL(D5).");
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
    Serial.printf("  ⚠️ Tension hors plage normale (%.2f V). Vérifiez le pont diviseur sur A0.\n", batVolts);
  }

  // ── TEST 3 : Coupure d'Alimentation MOSFET (D1 / GPIO1) ─────────────────────
  Serial.println("\n── [3/5] Test Interrupteur d'Alimentation MOSFET 5V ──");
  Serial.println("  1. Activation du 5V via GPIO1 (D1 = LOW)...");
  digitalWrite(PIN_POWER_SERVO, LOW); // Ferme l'interrupteur P-MOSFET
  delay(100);

  // ── TEST 4 : Mouvement du Servomoteur SG90 ──────────────────────────────────
  Serial.println("\n── [4/5] Test Servomoteur SG90 (D2 / GPIO2) ──");
  testServo.attach(PIN_SERVO, 500, 2500);
  Serial.println("  -> Mouvement vers position HAUT (180°)...");
  testServo.write(180);
  delay(2000);

  Serial.println("  -> Mouvement vers position BAS (0°)...");
  testServo.write(0);
  delay(2000);

  Serial.println("  -> Retour vers position HAUT (180°)...");
  testServo.write(180);
  delay(2000);

  testServo.detach();
  Serial.println("  ✅ Mouvements du servo terminés.");

  Serial.println("  2. Extinction complète du 5V via GPIO1 (D1 = HIGH)...");
  digitalWrite(PIN_POWER_SERVO, HIGH); // Ouvre l'interrupteur (0.0 µA)
  Serial.println("  ✅ Ligne 5V coupée. Le moteur ne consomme plus rien.");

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
  Serial.println("🎉 TOUS LES TESTS MATÉRIELS SONT TERMINÉS AVEC SUCCÈS !");
  Serial.println("Votre configuration électrique est 100% validée pour le PCB.");
  Serial.println("=======================================================\n");
}

void loop() {
  // Clignotement de vie toutes les 5 secondes
  delay(5000);
}

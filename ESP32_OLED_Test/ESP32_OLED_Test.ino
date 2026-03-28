/*
 * ============================================================
 *  ESP32 - TEST COMPLET AVEC ÉCRAN OLED SSD1306 128x64
 * ============================================================
 *
 * Bibliothèques requises (à installer via le Gestionnaire de bibliothèques) :
 *   - Adafruit SSD1306
 *   - Adafruit GFX Library
 *   - WiFi (incluse avec esp32 board package)
 *
 * Connexions OLED (I2C) :
 *   OLED VCC  → 3.3V
 *   OLED GND  → GND
 *   OLED SDA  → GPIO 21
 *   OLED SCL  → GPIO 22
 *
 * LED de test intégrée : GPIO 2 (LED bleue intégrée sur la plupart des ESP32)
 *
 * Tests effectués :
 *   1. OLED - Affichage texte, formes, animation
 *   2. WiFi  - Scan des réseaux disponibles
 *   3. GPIO  - Clignotement LED
 *   4. ADC   - Lecture analogique (GPIO 34)
 *   5. Mémoire - Heap libre
 *   6. Température interne (si disponible)
 *   7. Timer  - Mesure de temps
 * ============================================================
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include "esp_system.h"

// ── Définitions OLED ──────────────────────────────────────────
#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT   64
#define OLED_RESET      -1   // Pas de broche RESET
#define OLED_ADDRESS  0x3C   // Adresse I2C (0x3C ou 0x3D)

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ── Définitions GPIO ──────────────────────────────────────────
#define LED_BUILTIN_PIN   2   // LED bleue intégrée
#define ADC_TEST_PIN     34   // Entrée analogique (GPIO 34 = ADC1_CH6)

// ── Variables globales ────────────────────────────────────────
int  currentTest  = 0;
int  totalTests   = 7;
bool testPassed[7];

// ── Prototypes ────────────────────────────────────────────────
void showSplash();
void showTestHeader(const char* name, int num);
void showResult(bool ok, const char* detail = "");
bool testOLED();
bool testGPIO();
bool testADC();
bool testMemory();
bool testWiFiScan();
bool testTemperature();
bool testTimer();
void showSummary();
void progressBar(int percent);

// ═════════════════════════════════════════════════════════════
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n\n========== ESP32 TEST COMPLET ==========");

  pinMode(LED_BUILTIN_PIN, OUTPUT);
  digitalWrite(LED_BUILTIN_PIN, LOW);

  // Init OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("ERREUR : OLED SSD1306 non détecté !");
    Serial.println("Vérifiez le câblage SDA=21, SCL=22");
    // Clignotement d'erreur
    while (true) {
      digitalWrite(LED_BUILTIN_PIN, HIGH); delay(200);
      digitalWrite(LED_BUILTIN_PIN, LOW);  delay(200);
    }
  }

  showSplash();
  delay(2500);

  // ── Exécution des tests ──────────────────────────────────────
  testPassed[0] = testOLED();
  testPassed[1] = testGPIO();
  testPassed[2] = testADC();
  testPassed[3] = testMemory();
  testPassed[4] = testWiFiScan();
  testPassed[5] = testTemperature();
  testPassed[6] = testTimer();

  showSummary();
}

// ═════════════════════════════════════════════════════════════
void loop() {
  // Animation idle : compteur de cycles + affichage heap
  static uint32_t lastUpdate = 0;
  static uint32_t cycleCount = 0;

  if (millis() - lastUpdate > 2000) {
    lastUpdate = millis();
    cycleCount++;

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);
    display.println("  === ESP32 IDLE ===");
    display.drawLine(0, 9, 127, 9, SSD1306_WHITE);

    display.setCursor(0, 14);
    display.printf("Heap libre : %u B", ESP.getFreeHeap());

    display.setCursor(0, 26);
    display.printf("Uptime  : %lu s", millis() / 1000);

    display.setCursor(0, 38);
    display.printf("Cycle   : %lu", cycleCount);

    display.setCursor(0, 50);
    display.printf("ADC34   : %d", analogRead(ADC_TEST_PIN));

    display.display();

    // Clignote la LED à chaque cycle
    digitalWrite(LED_BUILTIN_PIN, HIGH); delay(50);
    digitalWrite(LED_BUILTIN_PIN, LOW);

    Serial.printf("[Cycle %lu] Heap=%u  Uptime=%lus  ADC=%d\n",
                  cycleCount, ESP.getFreeHeap(),
                  millis() / 1000, analogRead(ADC_TEST_PIN));
  }
}

// ═════════════════════════════════════════════════════════════
//  ÉCRAN D'ACCUEIL
// ═════════════════════════════════════════════════════════════
void showSplash() {
  display.clearDisplay();

  // Bordure
  display.drawRect(0, 0, 128, 64, SSD1306_WHITE);

  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(14, 4);
  display.println("ESP32");

  display.setTextSize(1);
  display.setCursor(10, 24);
  display.println("TEST COMPLET OLED");

  display.drawLine(0, 34, 127, 34, SSD1306_WHITE);

  display.setCursor(10, 38);
  display.println("SDA:21  SCL:22");
  display.setCursor(10, 50);
  display.println("Demarrage...");

  display.display();
  Serial.println("Écran OLED initialisé.");
}

// ═════════════════════════════════════════════════════════════
//  AFFICHAGE EN-TÊTE DE TEST
// ═════════════════════════════════════════════════════════════
void showTestHeader(const char* name, int num) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Barre de titre
  display.fillRect(0, 0, 128, 10, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(2, 1);
  display.printf("TEST %d/%d", num, totalTests);

  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 14);
  display.println(name);
  display.drawLine(0, 23, 127, 23, SSD1306_WHITE);

  display.display();

  Serial.printf("\n>>> TEST %d/%d : %s\n", num, totalTests, name);
}

// ═════════════════════════════════════════════════════════════
//  AFFICHAGE RÉSULTAT
// ═════════════════════════════════════════════════════════════
void showResult(bool ok, const char* detail) {
  display.setCursor(0, 50);
  if (ok) {
    display.setTextColor(SSD1306_WHITE);
    display.print("[OK]  ");
    Serial.printf("    => PASS : %s\n", detail);
  } else {
    // Inverse pour simuler rouge
    display.fillRect(0, 49, 128, 10, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.print("[FAIL]");
    Serial.printf("    => FAIL : %s\n", detail);
    display.setTextColor(SSD1306_WHITE);
  }
  display.print(" ");
  display.print(detail);
  display.display();
  delay(1500);
}

// ═════════════════════════════════════════════════════════════
//  TEST 1 : OLED – formes géométriques
// ═════════════════════════════════════════════════════════════
bool testOLED() {
  showTestHeader("1. OLED Affichage", 1);

  // Texte
  display.setCursor(0, 27);
  display.println("Texte, formes, pixels");
  display.display();
  delay(800);

  // Rectangle, cercle, triangle
  display.drawRect(0, 27, 40, 20, SSD1306_WHITE);
  display.drawCircle(64, 37, 9, SSD1306_WHITE);
  display.drawTriangle(90, 47, 105, 27, 120, 47, SSD1306_WHITE);
  display.display();
  delay(800);

  // Remplissage
  display.fillRect(0, 27, 40, 20, SSD1306_WHITE);
  display.fillCircle(64, 37, 9, SSD1306_WHITE);
  display.fillTriangle(90, 47, 105, 27, 120, 47, SSD1306_WHITE);
  display.display();
  delay(800);

  // Animation : barre de progression
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Animation barre...");
  for (int i = 0; i <= 100; i += 5) {
    display.fillRect(0, 30, (int)(1.28f * i), 10, SSD1306_WHITE);
    display.setCursor(50, 46);
    display.printf("%3d%%", i);
    display.display();
    delay(40);
  }

  showResult(true, "Formes OK");
  return true;
}

// ═════════════════════════════════════════════════════════════
//  TEST 2 : GPIO – clignotement LED
// ═════════════════════════════════════════════════════════════
bool testGPIO() {
  showTestHeader("2. GPIO LED Blink", 2);

  display.setCursor(0, 27);
  display.println("Clignotement GPIO 2");
  display.println("LED bleue integree");
  display.display();

  Serial.printf("    Clignotement LED GPIO %d...\n", LED_BUILTIN_PIN);
  for (int i = 0; i < 6; i++) {
    digitalWrite(LED_BUILTIN_PIN, HIGH);
    delay(200);
    digitalWrite(LED_BUILTIN_PIN, LOW);
    delay(200);
  }
  digitalWrite(LED_BUILTIN_PIN, LOW);

  showResult(true, "GPIO 2 OK");
  return true;
}

// ═════════════════════════════════════════════════════════════
//  TEST 3 : ADC – lecture analogique
// ═════════════════════════════════════════════════════════════
bool testADC() {
  showTestHeader("3. ADC Analogique", 3);

  analogReadResolution(12);          // 12 bits → 0..4095
  analogSetAttenuation(ADC_11db);    // 0–3.3 V

  int  samples[10];
  long sum = 0;
  for (int i = 0; i < 10; i++) {
    samples[i] = analogRead(ADC_TEST_PIN);
    sum += samples[i];
    delay(20);
  }
  int avg = sum / 10;
  float volt = avg * 3.3f / 4095.0f;

  display.setCursor(0, 27);
  display.printf("GPIO %d (ADC1_CH6)\n", ADC_TEST_PIN);
  display.printf("Valeur : %d / 4095\n", avg);
  display.printf("Tension : %.2f V\n", volt);
  display.display();

  Serial.printf("    ADC GPIO%d  moy=%d  tension=%.3fV\n",
                ADC_TEST_PIN, avg, volt);

  // Toujours PASS : on lit juste la tension (flottante ou 0)
  showResult(true, avg >= 0 ? "Lecture OK" : "FAIL");
  return (avg >= 0);
}

// ═════════════════════════════════════════════════════════════
//  TEST 4 : MÉMOIRE – Heap et Flash
// ═════════════════════════════════════════════════════════════
bool testMemory() {
  showTestHeader("4. Memoire", 4);

  uint32_t freeHeap    = ESP.getFreeHeap();
  uint32_t heapSize    = ESP.getHeapSize();
  uint32_t flashSize   = ESP.getFlashChipSize();
  uint32_t sketchSize  = ESP.getSketchSize();
  uint32_t freeSketch  = ESP.getFreeSketchSpace();

  display.setCursor(0, 27);
  display.printf("Heap  : %u / %u B\n", freeHeap, heapSize);
  display.printf("Flash : %u B\n",      flashSize);
  display.printf("Sketch: %u B\n",      sketchSize);
  display.display();

  Serial.printf("    Heap libre : %u / %u B\n",   freeHeap, heapSize);
  Serial.printf("    Flash      : %u B\n",          flashSize);
  Serial.printf("    Sketch     : %u B  (libre : %u B)\n",
                sketchSize, freeSketch);

  bool ok = (freeHeap > 10000);
  showResult(ok, ok ? "Heap OK" : "Heap bas");
  return ok;
}

// ═════════════════════════════════════════════════════════════
//  TEST 5 : WiFi – Scan réseaux
// ═════════════════════════════════════════════════════════════
bool testWiFiScan() {
  showTestHeader("5. WiFi Scan", 5);

  display.setCursor(0, 27);
  display.println("Scan en cours...");
  display.display();

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);

  int n = WiFi.scanNetworks();

  display.setCursor(0, 27);
  if (n == WIFI_SCAN_FAILED) {
    display.println("Scan echoue");
    showResult(false, "Scan FAIL");
    WiFi.scanDelete();
    return false;
  }

  display.printf("%d reseau(x) trouves\n", n);
  Serial.printf("    %d réseau(x) WiFi détecté(s)\n", n);

  // Affiche les 3 premiers réseaux
  for (int i = 0; i < min(n, 3); i++) {
    String ssid = WiFi.SSID(i);
    int    rssi = WiFi.RSSI(i);
    if (ssid.length() > 16) ssid = ssid.substring(0, 16);
    display.printf("%s %ddBm\n", ssid.c_str(), rssi);
    Serial.printf("      [%d] %-20s  %d dBm\n",
                  i + 1, WiFi.SSID(i).c_str(), rssi);
  }
  display.display();

  WiFi.scanDelete();
  WiFi.mode(WIFI_OFF);

  showResult(n >= 0, n > 0 ? "Reseaux OK" : "0 reseau");
  return (n >= 0);
}

// ═════════════════════════════════════════════════════════════
//  TEST 6 : TEMPÉRATURE INTERNE
// ═════════════════════════════════════════════════════════════
bool testTemperature() {
  showTestHeader("6. Temperature interne", 6);

  // esp_temp_sens_read_celsius() est disponible sur certains ESP32
  // Fallback : calcul approximatif
  float tempC = temperatureRead();   // Celsius, retourne ~53°C à vide

  display.setCursor(0, 27);
  display.printf("Capteur interne :\n");
  display.printf("Temp = %.1f degC\n", tempC);
  display.display();

  Serial.printf("    Température interne = %.1f °C\n", tempC);

  bool ok = (tempC > 0.0f && tempC < 120.0f);
  showResult(ok, ok ? "Temp OK" : "Hors plage");
  return ok;
}

// ═════════════════════════════════════════════════════════════
//  TEST 7 : TIMER – Précision millis()
// ═════════════════════════════════════════════════════════════
bool testTimer() {
  showTestHeader("7. Timer / Timing", 7);

  display.setCursor(0, 27);
  display.println("Mesure 1000ms...");
  display.display();

  uint32_t t0 = micros();
  delay(1000);
  uint32_t t1 = micros();
  uint32_t elapsed = t1 - t0;
  int      error   = (int)elapsed - 1000000;

  display.setCursor(0, 36);
  display.printf("Attendu : 1000000 us\n");
  display.printf("Mesure  : %lu us\n", elapsed);
  display.printf("Ecart   : %+d us\n", error);
  display.display();

  Serial.printf("    Delay 1000ms → %lu µs  (écart %+d µs)\n",
                elapsed, error);

  bool ok = abs(error) < 5000;   // tolérance ±5 ms
  showResult(ok, ok ? "Timer OK" : "Trop imprecis");
  return ok;
}

// ═════════════════════════════════════════════════════════════
//  RÉSUMÉ FINAL
// ═════════════════════════════════════════════════════════════
void showSummary() {
  int passed = 0;
  for (int i = 0; i < totalTests; i++) if (testPassed[i]) passed++;

  Serial.println("\n========== RÉSUMÉ ==========");
  const char* names[] = {
    "OLED", "GPIO", "ADC", "Memoire", "WiFi", "Temp", "Timer"
  };
  for (int i = 0; i < totalTests; i++) {
    Serial.printf("  [%s] %s\n", testPassed[i] ? "OK  " : "FAIL", names[i]);
  }
  Serial.printf("\nRésultat : %d / %d tests passés\n", passed, totalTests);
  Serial.println("=============================\n");

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // En-tête
  display.fillRect(0, 0, 128, 10, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(20, 1);
  display.printf("RESUME %d/%d OK", passed, totalTests);
  display.setTextColor(SSD1306_WHITE);

  // Grille de résultats (2 colonnes)
  for (int i = 0; i < totalTests; i++) {
    int col = i % 2;
    int row = i / 2;
    int x   = col * 64;
    int y   = 12 + row * 12;
    display.setCursor(x, y);
    display.printf("%s %s", testPassed[i] ? "+" : "-", names[i]);
  }

  // Note globale
  display.drawLine(0, 56, 127, 56, SSD1306_WHITE);
  display.setCursor(10, 57);
  if (passed == totalTests) {
    display.println("TOUS LES TESTS OK !");
  } else {
    display.printf("%d test(s) en echec", totalTests - passed);
  }

  display.display();

  // Signal LED
  for (int i = 0; i < passed; i++) {
    digitalWrite(LED_BUILTIN_PIN, HIGH); delay(100);
    digitalWrite(LED_BUILTIN_PIN, LOW);  delay(100);
  }
}

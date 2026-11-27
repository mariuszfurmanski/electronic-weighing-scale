
/*
ESP8266-12E + HX711 + OLED SSD1306 (128x64)
WEIGHING SCALE – GRAMS ONLY

Button:
    GPIO14 -> TARE (to GND)

Wiring:
    HX711 DOUT -> GPIO12
    HX711 SCK -> GPIO13
    OLED SDA -> GPIO04
    OLED SCL -> GPIO05
    VCC 3.3 V, common GND
*/

// Libraries for Arduino, I2C, HX711, OLED and NVS storage
#include <Arduino.h>
#include <Wire.h>
#include <HX711.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>

// =====================================================
// PINS
// =====================================================
// HX711 pin definitions
const int PIN_HX_DOUT    = 12; // HX711 data pin
const int PIN_HX_SCK     = 13; // HX711 clock pin

// I2C pins for the OLED display
const int PIN_SDA        = 4; // I2C data pin (SDA)
const int PIN_SCL        = 5; // I2C clock pin (SCL)

// Tare button pin
const int PIN_BTN_TARE = 14; // Button connected to GND
// =====================================================
// OLED
// =====================================================
// OLED display parameters
#define SCREEN_WIDTH 128 // Display width in pixels
#define SCREEN_HEIGHT 64 // Display height in pixels
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1); // Display object
// =====================================================
// HX711
// =====================================================
HX711 scale; // HX711 scale object

// =====================================================
// NVS
// =====================================================
// Non-volatile storage for the calibration factor
Preferences prefs; // NVS storage object
const char* PREF_NS    = "scale"; // NVS namespace
const char* PREF_CAL_K = "cal"; // Calibration factor key

// =====================================================
// TIMING
// =====================================================
// Display refresh timing variables
unsigned long lastOled = 0; // Last OLED refresh time (ms)
const unsigned long OLED_PERIOD_MS = 80; // Display refresh period (80 ms = approx. 12.5 Hz)

// =====================================================
// FILTERS
// =====================================================
// Scale signal filtering parameters
const float EMA_ALPHA        = 0.28f; // EMA coefficient (Exponential Moving Average)
const float DISPLAY_STEP_G = 0.1f; // Display quantization step (0.1 g)
const float DISPLAY_HYST_G = 0.03f; // Display hysteresis to reduce flickering

// Median filter buffer
const int MED_N = 5; // Median buffer size (5 samples)
float medBuf[MED_N] = {0}; // Buffer holding the latest measurements
int   medIdx = 0; // Current circular buffer index
int   medCount = 0; // Number of collected samples (up to buffer capacity)

// EMA filter variables
bool emaInited = false; // EMA initialization flag
float gEMA      = 0.0f; // Current EMA value
float lastShown = 0.0f; // Last displayed value
// =====================================================
// CALIBRATION
// =====================================================
// Scale calibration variables
float calFactor = 0.0f; // Calibration factor (ADC units per gram)
bool hasCal      = false; // Calibration status flag

// =====================================================
// TARE BUTTON
// =====================================================
// Tare button debounce variables
unsigned long lastTarePress = 0; // Last tare button press time
const unsigned long DEBOUNCE_DELAY = 300; // Debounce delay (ms)
bool lastTareState = HIGH; // Previous button state (HIGH = released)

// =====================================================
// HELPER FUNCTIONS
// =====================================================

/**
* Displays horizontally centered text on the OLED
* s - text to display
* y - vertical text position
* size - font size
*/
void drawCenteredText(const String& s, int y, int size = 2) {
  int16_t x1, y1;
  uint16_t w, h;
  display.setTextSize(size);
  display.getTextBounds(s, 0, y, &x1, &y1, &w, &h); // Calculate text dimensions
  display.setCursor((SCREEN_WIDTH - w) / 2, y); // Center the cursor
  display.print(s);
}

/**
* Displays a message on the OLED
* msg1 - first message line
* msg2 - second message line
*/
void displayMessage(const String& msg1, const String& msg2 = "") {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  drawCenteredText(msg1, 25, 1);
  drawCenteredText(msg2, 40, 1);
  display.display();
}

/**
* Displays current weight on the OLED
* grams - weight to display in grams
*/
void showWeight(float grams) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // WAGA header
  drawCenteredText("WAGA", 0, 1);

  // Main weight value
  display.setTextSize(3);
  display.setCursor(0, 22);

  char buf[16];
  dtostrf(grams, 0, 1, buf); // Convert float to string with one decimal place
  display.print(buf);

  // Unit (g)
  display.setTextSize(2);
  display.print(" g");

  // Calibration status at the bottom of the display
  display.setTextSize(1);
  display.setCursor(0, 56);
  display.print(hasCal ? "CAL OK" : "BRAK CAL");

  display.display();
}

/**
* Calculates the median of the measurement buffer
* buf - measurement buffer
* n - number of measurements in the buffer
*/
float medianFromBuffer(const float* buf, int n) {
  float tmp[MED_N];
  // Copy data to a temporary array
  for (int i = 0; i < n; i++) tmp[i] = buf[i];

  // Sort using insertion sort
  for (int i = 1; i < n; i++) {
    float key = tmp[i];
    int j = i - 1;
    while (j >= 0 && tmp[j] > key) {
      tmp[j + 1] = tmp[j];
      j--;
    }
    tmp[j + 1] = key;
  }

  // Calculate the median
  if (n == 0) return 0.0f;
  return (n % 2) ? tmp[n / 2] : 0.5f * (tmp[n / 2 - 1] + tmp[n / 2]);
}

/**
* Performs tare (zeroing)
* Resets the sensor reference and filters
*/
void performTare() {
  scale.tare(10); // Zero the sensor (average 10 readings)
  displayMessage("WYZEROWANO");

  // Reset all filters
  emaInited = false;
  medIdx = 0;
  medCount = 0;
  lastShown = 0.0f;

  delay(800);
  lastOled = 0;
}

/**
* Handles the tare button with debouncing
* Performs tare when the button is pressed
*/
void handleButtons() {
  unsigned long now = millis();

  bool tareState = digitalRead(PIN_BTN_TARE);

  // Detect a falling edge (button press) with debouncing
  if (tareState == LOW && lastTareState == HIGH &&
    (now - lastTarePress > DEBOUNCE_DELAY)) {
    lastTarePress = now;
    performTare();
  }
  lastTareState = tareState;
}

/**
* Scale calibration procedure via serial interface
* Step 1: Zero the unloaded scale
* Step 2: Place a reference mass on the scale
* Step 3: Enter the reference mass and calculate the calibration factor
*/
void runCalibration() {
  displayMessage("KALIBRACJA", "Patrz Serial");
  Serial.println("\n=== KALIBRACJA ===");

  // Step 1: Zeroing
  Serial.println("1) Zdejmij wszystko z wagi. Zerowanie...");
  scale.tare(30);
  Serial.println("OK.");

  // Clear the serial buffer
  while (Serial.available()) Serial.read();

  // Step 2: Wait for the reference mass
  Serial.println("2) Poloz wzorzec. a nastepnie nacisnij Enter (lub 'q' aby przerwac).");
  Serial.print("> ");

  while (true) {
    if (Serial.available()) {
      String line = Serial.readStringUntil('\n');
      line.trim();
      if (line.equalsIgnoreCase("q")) {
        Serial.println("Kalibracja przerwana.");
        displayMessage("CAL PRZERW.");
        delay(800);
        return;
      }
      break; // Enter pressed
    }
    delay(10);
  }

  // Measure the sensor output for the reference mass
  Serial.println("Mierze...");
  long delta = scale.get_value(10); // Read raw value (average 10 readings)
  Serial.print("Zebrane odczyty: ");
  Serial.println(delta);

  // Step 3: Enter reference mass
  Serial.println("3) Podaj mase wzorca w gramach i Enter (lub 'q' aby przerwac):");
  Serial.print("> ");

  float known_g = NAN;
  while (true) {
    if (Serial.available()) {
      String line = Serial.readStringUntil('\n');
      line.trim();
      if (line.equalsIgnoreCase("q")) {
        Serial.println("Kalibracja przerwana.");
        displayMessage("CAL PRZERW.");
        delay(800);
        return;
      }
      known_g = line.toFloat();
      if (isfinite(known_g) && known_g > 0.0f) break;
      Serial.println("Podaj dodatnia liczbe (g):");
      Serial.print("> ");
    }
    delay(10);
  }

  // Calculate the calibration factor
  float newCal = delta / known_g;
  if (!isfinite(newCal) || newCal <= 0.0f) {
    Serial.println("Blad kalibracji.");
    displayMessage("CAL BLAD");
    delay(1000);
    return;
  }

  // Save the calibration factor
  scale.set_scale(newCal);
  calFactor = newCal;
  hasCal = true;
  prefs.putFloat(PREF_CAL_K, calFactor); // Save to NVS

  Serial.print("CAL_FACTOR = ");
  Serial.println(calFactor, 6);
  Serial.println("Zapisano w NVS.");

  displayMessage("CAL OK", "Zapisano");
  delay(800);

  // Reset filters after calibration
  emaInited = false;
  medIdx = 0;
  medCount = 0;
  lastShown = 0.0f;
}

// =====================================================
// SETUP
// =====================================================
/**
* Initialization function executed once at startup
* Configures pins, I2C, display and sensor, and loads calibration from memory
*/
void setup() {
  Serial.begin(115200); // Initialize serial communication
  delay(150);

  pinMode(PIN_BTN_TARE, INPUT_PULLUP); // Configure the button with internal pull-up

  // Initialize I2C bus
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(100000); // I2C clock frequency: 100 kHz

  // Initialize OLED display
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for (;;); // Stop on initialization failure
  }

  // Display the welcome screen
  displayMessage("Waga Elektryczna", "Furmanski/Gasiecki");

  // Initialize HX711
  scale.begin(PIN_HX_DOUT, PIN_HX_SCK);
  delay(200);
  scale.tare(10); // Initial tare

  // Load calibration factor from NVS
  prefs.begin(PREF_NS, false);
  calFactor = prefs.getFloat(PREF_CAL_K, 0.0f);
  if (calFactor > 0 && isfinite(calFactor)) {
    scale.set_scale(calFactor);
    hasCal = true;
  }

  printHelp(); // Display available commands
}

/**
* Displays available commands in the serial monitor
*/
void printHelp() {
  Serial.println("\nKomendy:");
  Serial.println("t = tare");
  Serial.println("c = kalibracja");
}

// =====================================================
// LOOP
// =====================================================
/**
* Main program loop, executed continuously
* Handles buttons, serial commands, sensor readings,
* signal filtering and display updates
*/
void loop() {
  handleButtons(); // Check button state

  // Handle serial commands
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 't') performTare(); // Tare command
    else if (c == 'c') runCalibration(); // Calibration command
    else if (c == '?') printHelp(); // Help command
  }

  // Read raw sensor measurement
  float gRaw = scale.get_units(1);
  if (!isfinite(gRaw)) gRaw = 0.0f;

  // Add measurement to median buffer
  medBuf[medIdx++] = gRaw;
  if (medIdx >= MED_N) medIdx = 0; // Circular buffer
  if (medCount < MED_N) medCount++; // Buffer fill count

  // Calculate median of the buffer
  float gMed = medianFromBuffer(medBuf, medCount);

  // Apply exponential moving average (EMA) filter
  if (!emaInited) {
    gEMA = gMed; // Initialize EMA with the first median value
    emaInited = true;
  } else {
    gEMA = EMA_ALPHA * gMed + (1.0f - EMA_ALPHA) * gEMA; // EMA filtering
  }

  // Quantize value to DISPLAY_STEP_G increments
  float gQuant = roundf(gEMA / DISPLAY_STEP_G) * DISPLAY_STEP_G;

  // Display hysteresis to reduce flickering
  float gShow =
    (fabsf(gQuant - lastShown) < DISPLAY_HYST_G) ? lastShown : (lastShown = gQuant);

  // Refresh display according to OLED_PERIOD_MS
  unsigned long now = millis();
  if (now - lastOled >= OLED_PERIOD_MS) {
    lastOled = now;
    showWeight(gShow); // Display current weight
  }

  delay(5); // Short delay for loop stability
}

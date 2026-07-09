/*
 * Wemos D1 Mini Fan Speed Control with Thermistor and PWM
 * 
 * Components:
 * - Thermistor (NTC 10K) in voltage divider with 10K resistor
 * - Thermistor output to A0 (analog input)
 * - N-Channel MOSFET (IRF540N or similar) gate to D8 (GPIO15, PWM pin)
 * - MOSFET source to GND, drain to fan negative
 * - Fan positive to 12V
 * - 1K resistor between Wemos pin and MOSFET gate (protective)
 * - 10µF capacitor across MOSFET source-drain (optional, for smoothing)
 */

#include <ESP8266WiFi.h>

// ============ Pin Definitions (Wemos D1 Mini) ============
const int THERMISTOR_PIN = A0;      // ADC input (single ADC on ESP8266)
const int MOSFET_PIN = D8;          // GPIO15 - PWM output pin

// ============ Thermistor Coefficients ============
// Steinhart-Hart coefficients for NTC 10K thermistor
const float A = 1.009249522e-03;    // Coefficient A
const float B = 2.378405444e-04;    // Coefficient B
const float C = 2.019202697e-07;    // Coefficient C

const float SERIES_RESISTOR = 10000.0;  // 10K ohm series resistor
const float REF_VOLTAGE = 3.3;          // Wemos reference voltage (3.3V, not 5V)

// ============ Temperature Control Parameters ============
const float TEMP_MIN = 20.0;        // Temperature to start fan (°C)
const float TEMP_MAX = 50.0;        // Temperature for full fan speed (°C)
const int PWM_MIN = 128;            // Minimum PWM value (0-1023 for ESP8266)
const int PWM_MAX = 1023;           // Maximum PWM value (0-1023 for ESP8266)

// ============ PWM Configuration ============
const int PWM_FREQUENCY = 1000;     // PWM frequency in Hz (1kHz recommended for fans)
const int PWM_RESOLUTION = 10;      // 10-bit PWM (0-1023)

// ============ Serial & Timing ============
unsigned long lastDisplayTime = 0;
const unsigned long DISPLAY_INTERVAL = 1000;  // Update display every 1000ms

void setup() {
  // Initialize serial communication
  Serial.begin(115200);
  delay(100);
  
  // Set pin modes
  pinMode(THERMISTOR_PIN, INPUT);
  pinMode(MOSFET_PIN, OUTPUT);
  
  // Configure PWM
  analogWriteFreq(PWM_FREQUENCY);
  analogWriteRange(1023);  // 10-bit resolution
  
  // Set initial PWM to 0
  analogWrite(MOSFET_PIN, 0);
  
  Serial.println("\n\n=== Wemos D1 Mini Fan Controller ===");
  Serial.println("Initializing thermistor and MOSFET...");
  Serial.println("PWM Frequency: " + String(PWM_FREQUENCY) + " Hz");
  Serial.println("ADC Reference: 3.3V");
  delay(2000);
}

void loop() {
  // Read analog value from thermistor
  int rawValue = analogRead(THERMISTOR_PIN);
  
  // Convert analog reading to temperature
  float temperature = getTemperature(rawValue);
  
  // Calculate PWM value based on temperature
  int pwmValue = calculatePWM(temperature);
  
  // Apply PWM to MOSFET
  analogWrite(MOSFET_PIN, pwmValue);
  
  // Display values every DISPLAY_INTERVAL milliseconds
  if (millis() - lastDisplayTime >= DISPLAY_INTERVAL) {
    displayData(rawValue, temperature, pwmValue);
    lastDisplayTime = millis();
  }
  
  // Small delay to prevent overwhelming the ADC
  delay(10);
}

// ============ Temperature Calculation ============
float getTemperature(int rawValue) {
  // Convert analog reading to voltage (0-1023 maps to 0-3.3V on Wemos)
  float voltage = (rawValue / 1023.0) * REF_VOLTAGE;
  
  // Convert voltage to thermistor resistance using voltage divider formula
  // V_out = Vin * R_thermistor / (R_thermistor + R_series)
  // Solving for R_thermistor:
  // R_thermistor = R_series * (V_in - V_out) / V_out
  
  if (voltage <= 0 || voltage >= REF_VOLTAGE) {
    return -999;  // Error condition
  }
  
  float thermistorResistance = SERIES_RESISTOR * (REF_VOLTAGE - voltage) / voltage;
  
  // Convert resistance to temperature using Steinhart-Hart equation
  // 1/T = A + B*ln(R) + C*(ln(R))^3
  float logR = log(thermistorResistance);
  float invT = A + (B * logR) + (C * logR * logR * logR);
  float tempKelvin = 1.0 / invT;
  
  // Convert Kelvin to Celsius
  float tempCelsius = tempKelvin - 273.15;
  
  return tempCelsius;
}

// ============ PWM Calculation ============
int calculatePWM(float temperature) {
  // If temperature is below minimum, fan off
  if (temperature < TEMP_MIN) {
    return 0;
  }
  
  // If temperature is above maximum, full speed
  if (temperature >= TEMP_MAX) {
    return PWM_MAX;
  }
  
  // Linear interpolation between TEMP_MIN and TEMP_MAX
  float range = TEMP_MAX - TEMP_MIN;
  float offset = temperature - TEMP_MIN;
  float ratio = offset / range;
  
  // Map ratio to PWM range (0-1023 for ESP8266)
  int pwmValue = PWM_MIN + (int)(ratio * (PWM_MAX - PWM_MIN));
  
  // Ensure PWM value is within bounds
  pwmValue = constrain(pwmValue, 0, 1023);
  
  return pwmValue;
}

// ============ Display Data ============
void displayData(int rawValue, float temperature, int pwmValue) {
  Serial.print("ADC: ");
  Serial.print(rawValue);
  Serial.print("\tTemp: ");
  Serial.print(temperature, 2);
  Serial.print("°C\tPWM: ");
  Serial.print(pwmValue);
  Serial.print("/1023 (");
  Serial.print((pwmValue / 1023.0) * 100.0, 1);
  Serial.println("%)");
}

// ============ Optional: WiFi & Web Interface ============
/*
#include <ESP8266WebServer.h>

const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

ESP8266WebServer server(80);

void setupWiFi() {
  WiFi.begin(ssid, password);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  }
}

void handleRoot() {
  float temperature = getTemperature(analogRead(THERMISTOR_PIN));
  String html = "<html><body>";
  html += "<h1>Wemos D1 Mini Fan Controller</h1>";
  html += "<p>Current Temperature: " + String(temperature, 2) + "°C</p>";
  html += "<p>TEMP_MIN: " + String(TEMP_MIN) + "°C</p>";
  html += "<p>TEMP_MAX: " + String(TEMP_MAX) + "°C</p>";
  html += "</body></html>";
  server.send(200, "text/html", html);
}

void setupWebServer() {
  server.on("/", handleRoot);
  server.begin();
}
*/

// ============ Optional: Smoothing Function ============
/*
const int SMOOTHING_SAMPLES = 5;
int sensorReadings[SMOOTHING_SAMPLES];
int readIndex = 0;
int total = 0;

int getSmoothedReading() {
  total = total - sensorReadings[readIndex];
  sensorReadings[readIndex] = analogRead(THERMISTOR_PIN);
  total = total + sensorReadings[readIndex];
  readIndex = (readIndex + 1) % SMOOTHING_SAMPLES;
  return total / SMOOTHING_SAMPLES;
}
*/
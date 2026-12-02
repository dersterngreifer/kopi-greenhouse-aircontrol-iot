///////////////////////COPYRIGHT INOVOKASI 2024////////////////
#include <Arduino.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecureBearSSL.h>

#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Missing include/secrets.h. Copy include/secrets.example.h to include/secrets.h and fill in your credentials."
#endif

#define DHTPIN D7
#define PINMQ A0
#define PINRELAY D6
#define PIN_LED_RED D1
#define PIN_LED_BLUE D2
#define PIN_LED_GREEN D5
#define LED_INTERNAL LED_BUILTIN // ESP8266 LED_BUILTIN is active-low (LOW = ON, HIGH = OFF)

#define DHTTYPE DHT21
DHT dht(DHTPIN, DHTTYPE);

bool DHTCondition = false;

float humidity = NAN;
float temperature = NAN;

unsigned long previousMillis = 0;
const unsigned long interval = 60000UL; // 1-minute interval (60000 ms)

unsigned long lastWiFiAttemptMillis = 0;
const unsigned long wifiRetryInterval = 15000UL; // Retry every 15 seconds if disconnected

void handleAllLed(bool ledRed, bool ledBlue, bool ledGreen)
{
  digitalWrite(PIN_LED_RED, ledRed ? HIGH : LOW);
  digitalWrite(PIN_LED_BLUE, ledBlue ? HIGH : LOW);
  digitalWrite(PIN_LED_GREEN, ledGreen ? HIGH : LOW);
}

void blinkLed(uint8_t pin, int times, unsigned long durationMs)
{
  for (int i = 0; i < times; i++)
  {
    digitalWrite(pin, HIGH);
    delay(durationMs);
    digitalWrite(pin, LOW);
    delay(durationMs);
  }
}

void readDHT21()
{
  humidity = dht.readHumidity();
  temperature = dht.readTemperature();

  if (isnan(humidity) || isnan(temperature))
  {
    Serial.println(F("Failed to read from DHT sensor!"));
    DHTCondition = false;
    return;
  }

  DHTCondition = true;
  Serial.print(F("humidity : "));
  Serial.println(humidity, 2);
  Serial.print(F("temperature : "));
  Serial.println(temperature, 2);
}

void showSensorError()
{
  if (DHTCondition)
  {
    digitalWrite(PIN_LED_RED, HIGH);
    Serial.println(F("AllSensor OK"));
    return;
  }

  for (int i = 0; i < 4; i++)
  {
    digitalWrite(PIN_LED_BLUE, HIGH);
    digitalWrite(PIN_LED_RED, HIGH);
    delay(200);
    digitalWrite(PIN_LED_BLUE, LOW);
    digitalWrite(PIN_LED_RED, LOW);
    delay(200);
  }
}

void updateWiFiStatusLED()
{
  digitalWrite(PIN_LED_BLUE, (WiFi.status() == WL_CONNECTED) ? HIGH : LOW);
}

bool connectWiFi(unsigned long timeoutMs = 20000UL)
{
  if (WiFi.status() == WL_CONNECTED)
  {
    updateWiFiStatusLED();
    return true;
  }

  Serial.print(F("Connecting to : "));
  Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - startAttempt) < timeoutMs)
  {
    digitalWrite(PIN_LED_BLUE, HIGH);
    delay(200);
    digitalWrite(PIN_LED_BLUE, LOW);
    delay(200);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED)
  {
    digitalWrite(PIN_LED_BLUE, HIGH);
    Serial.print(F("Connected to WiFi network with IP Address: "));
    Serial.println(WiFi.localIP());
    return true;
  }

  digitalWrite(PIN_LED_BLUE, LOW);
  Serial.println(F("WiFi connection timed out, will retry later."));
  return false;
}

bool sendDataHandle(int deviceId, float sensorValue, const char *URL)
{
  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println(F("HTTP POST skipped: WiFi disconnected."));
    return false;
  }

  char postData[64];
  int written = snprintf(postData, sizeof(postData), "id_alat=%d&nilai=%.2f", deviceId, sensorValue);
  if (written < 0 || static_cast<size_t>(written) >= sizeof(postData))
  {
    Serial.println(F("HTTP POST aborted: payload buffer too small."));
    return false;
  }

  BearSSL::WiFiClientSecure client;
  // Security note: setInsecure() disables TLS certificate verification.
  // For production, replace with client.setTrustAnchors(...) or client.setFingerprint(...).
  client.setInsecure();

  HTTPClient http;
  http.setTimeout(10000);

  if (!http.begin(client, URL))
  {
    Serial.print(F("HTTP begin failed for URL: "));
    Serial.println(URL);
    return false;
  }

  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  http.addHeader("X-API-Key", API_KEY);

  int httpCode = http.POST(postData);
  Serial.println(URL);
  Serial.println(postData);

  bool success = false;
  if (httpCode > 0)
  {
    String payload = http.getString();
    Serial.print(F("HTTP Code: "));
    Serial.println(httpCode);
    Serial.println(payload);
    success = (httpCode >= 200 && httpCode < 300);
  }
  else
  {
    Serial.print(F("HTTP POST failed, error: "));
    Serial.println(http.errorToString(httpCode));
  }

  http.end();
  return success;
}

// Sends a single sensor reading and flashes the status LED based on the HTTP outcome.
void sendAndIndicate(int deviceId, float sensorValue, const char *url)
{
  if (sendDataHandle(deviceId, sensorValue, url))
  {
    blinkLed(PIN_LED_GREEN, 1, 200);
  }
  else
  {
    blinkLed(PIN_LED_RED, 2, 150);
  }
}

void setup()
{
  Serial.begin(115200);
  Serial.println(F("Start Program"));

  dht.begin();
  pinMode(PINMQ, INPUT);

  pinMode(LED_INTERNAL, OUTPUT);
  digitalWrite(LED_INTERNAL, LOW); // Active-low: ON during boot

  // Note: match the default relay state (HIGH/LOW) to your relay module (active-low/active-high).
  pinMode(PINRELAY, OUTPUT);
  digitalWrite(PINRELAY, HIGH);

  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_BLUE, OUTPUT);
  pinMode(PIN_LED_GREEN, OUTPUT);
  handleAllLed(false, false, false);
  digitalWrite(PIN_LED_RED, HIGH); // Startup indicator

  connectWiFi(20000UL);

  digitalWrite(LED_INTERNAL, HIGH); // Active-low: turn OFF internal LED when boot finishes
  delay(500);
}

void loop()
{
  Serial.println(F("Run Loop Program"));

  if (WiFi.status() != WL_CONNECTED)
  {
    unsigned long now = millis();
    if (now - lastWiFiAttemptMillis >= wifiRetryInterval)
    {
      lastWiFiAttemptMillis = now;
      connectWiFi(10000UL);
    }
  }
  updateWiFiStatusLED();

  readDHT21();
  delay(2000);

  showSensorError();

  if (DHTCondition)
  {
    unsigned long currentMillis = millis();
    if (currentMillis - previousMillis >= interval)
    {
      previousMillis = currentMillis;

      sendAndIndicate(DEVICE_ID, temperature, URL_TEMPERATURE);
      sendAndIndicate(DEVICE_ID, humidity, URL_HUMIDITY);

      // Keep the standby Red LED ON while sensor readings are healthy
      digitalWrite(PIN_LED_RED, HIGH);
    }
  }
}

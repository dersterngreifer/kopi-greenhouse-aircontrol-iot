///////////////////////COPYRIGHT INOVOKASI 2024////////////////
#include <Arduino.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>

#define DHTPIN D7
#define PINMQ A0
#define PINRELAY D6
#define PINLEDMerah D1
#define PINLEDBiru D2
#define PINLEDHijau D5
#define LED_INTERNAL LED_BUILTIN

#define DHTTYPE 21
DHT dht(DHTPIN, DHTTYPE);

bool DHTCondition = false;

float humidity;
float temperature;

unsigned long previousMillis = 0;
const long interval = 60000; // Interval 1 menit (60000 ms)

// HTTP client Config
const char *ssid = "SSID13";
const char *password = "1sampai8";
const int id_device = 1;

// Server URLs using const char arrays instead of String
const char URL_temperature[] = "https://is4ac-nursery.research-ai.my.id/public/temperature_data.php";
const char URL_humidity[] = "https://is4ac-nursery.research-ai.my.id/public/humidity_data.php";

void readDHT21()
{
  delay(1);
  humidity = dht.readHumidity();
  temperature = dht.readTemperature();

  if (isnan(humidity) || isnan(temperature))
  {
    Serial.println(F("Failed to read from DHT sensor!"));
    DHTCondition = false;
    return;
  }
  else
  {
    DHTCondition = true;
  }

  Serial.println("humidity :" + String(humidity));
  Serial.println("temperature :" + String(temperature));
  delay(1);
}

void showSensorError()
{
  if (DHTCondition == true)
  {
    Serial.println("AllSensor OK");
  }
  else
  {
    for (int i = 0; i < 4; i++)
    {
      digitalWrite(PINLEDBiru, HIGH);
      digitalWrite(PINLEDMerah, HIGH);
      delay(200);
      digitalWrite(PINLEDBiru, LOW);
      digitalWrite(PINLEDMerah, LOW);
      delay(200);
    }
  }
}

void handleAllLed(bool ledMerah, bool ledKuning, bool ledBiru)
{
  digitalWrite(PINLEDMerah, ledMerah);
  digitalWrite(PINLEDBiru, ledKuning);
  digitalWrite(PINLEDHijau, ledBiru);
  delay(1);
}

// Mengirim data menggunakan char array alih-alih String
void sendDataHandle(const int idalat, float nilaisensor, const char *URL)
{
  char postData[50]; // Memastikan buffer cukup untuk menampung data
  snprintf(postData, sizeof(postData), "id_alat=%d&nilai=%.2f", idalat, nilaisensor);

  WiFiClient client;
  HTTPClient http;
  http.begin(client, URL);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");

  int httpCode = http.POST(postData);
  String payload = http.getString();
  Serial.println(URL);
  Serial.println(postData);
  Serial.println(payload);

  http.end();
}

void handleLEDState()
{
  bool redLedState = digitalRead(PINLEDMerah);
  bool blueLedState = digitalRead(PINLEDBiru);
  bool greenLedState = digitalRead(PINLEDHijau);

  if (redLedState)
  {
    digitalWrite(PINLEDMerah, HIGH);
    delay(1);
  }
  if (blueLedState)
  {
    digitalWrite(PINLEDBiru, HIGH);
    delay(1);
  }
  if (greenLedState)
  {
    digitalWrite(PINLEDHijau, HIGH);
    delay(1);
  }
}

void setup()
{
  Serial.begin(115200);
  Serial.println("Start Program");
  delay(1);

  dht.begin();
  pinMode(PINMQ, INPUT);
  pinMode(LED_INTERNAL, OUTPUT);
  digitalWrite(LED_INTERNAL, HIGH);
  pinMode(PINRELAY, OUTPUT);
  digitalWrite(PINRELAY, HIGH);
  delay(1);

  pinMode(PINLEDMerah, OUTPUT);
  pinMode(PINLEDBiru, OUTPUT);
  pinMode(PINLEDHijau, OUTPUT);
  handleAllLed(0, 0, 0);
  digitalWrite(PINLEDMerah, HIGH);

  WiFi.begin(ssid, password);
  Serial.println(String("Connecting to :") + ssid);
  while (WiFi.status() != WL_CONNECTED)
  {
    digitalWrite(PINLEDBiru, HIGH);
    delay(200);
    digitalWrite(PINLEDBiru, LOW);
    delay(200);
    Serial.print(".");
  }
  Serial.println("");

  if (WiFi.status() == WL_CONNECTED)
  {
    digitalWrite(PINLEDBiru, HIGH);
  }

  Serial.print("Connected to WiFi network with IP Address: ");
  Serial.println(WiFi.localIP());
  delay(1);
  digitalWrite(LED_INTERNAL, LOW);
  delay(500);
}

void loop()
{
  Serial.println("Run Loop Program");
  readDHT21();
  delay(2000);

  handleLEDState();
  showSensorError();

  if (DHTCondition)
  {
    unsigned long currentMillis = millis();
    if (currentMillis - previousMillis >= interval)
    {
      previousMillis = currentMillis;

      sendDataHandle(id_device, temperature, URL_temperature);
      digitalWrite(PINLEDHijau, HIGH);
      delay(200);
      digitalWrite(PINLEDHijau, LOW);
      delay(200);

      sendDataHandle(id_device, humidity, URL_humidity);
      digitalWrite(PINLEDHijau, HIGH);
      delay(200);
      digitalWrite(PINLEDHijau, LOW);
      delay(200);
    }
  }
}
#include <WiFi.h>
#include <HTTPClient.h>
#include <DHT.h>

#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASSWORD ""

#define DHTPIN 4
#define DHTTYPE DHT22

#define MQ2_PIN 34

#define FIREBASE_LED 2
#define GAS_LED 5

String firebaseHost = "https://temperature-604d6-default-rtdb.firebaseio.com/";

DHT dht(DHTPIN, DHTTYPE);

void setup() {

  Serial.begin(115200);

  pinMode(FIREBASE_LED, OUTPUT);
  pinMode(GAS_LED, OUTPUT);

  digitalWrite(FIREBASE_LED, LOW);
  digitalWrite(GAS_LED, LOW);

  dht.begin();

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected");
}

void loop() {

  if (WiFi.status() == WL_CONNECTED) {

    HTTPClient http;

    //---------------------------------
    // LED CONTROL FROM FIREBASE
    //---------------------------------

    http.begin(firebaseHost + "/led.json");

    int code = http.GET();

    if (code == HTTP_CODE_OK) {

      String payload = http.getString();
      payload.trim();

      Serial.print("Firebase LED : ");
      Serial.println(payload);

      if (payload == "1")
        digitalWrite(FIREBASE_LED, HIGH);
      else
        digitalWrite(FIREBASE_LED, LOW);
    }

    http.end();

    //---------------------------------
    // DHT22
    //---------------------------------

    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    //---------------------------------
    // MQ2
    //---------------------------------

    int gasValue = analogRead(MQ2_PIN);

    Serial.print("Gas Value : ");
    Serial.println(gasValue);

    String gasStatus;

    // Adjust this threshold after checking Serial Monitor
    if (gasValue > 2500) {

      digitalWrite(GAS_LED, HIGH);

      gasStatus = "SMOKE DETECTED";

      Serial.println("SMOKE DETECTED");

    } else {

      digitalWrite(GAS_LED, LOW);

      gasStatus = "SAFE";

      Serial.println("SAFE");
    }

    //---------------------------------
    // Upload Temperature
    //---------------------------------

    http.begin(firebaseHost + "/temperature.json");
    http.addHeader("Content-Type", "application/json");
    http.PUT(String(temperature));
    http.end();

    //---------------------------------
    // Upload Humidity
    //---------------------------------

    http.begin(firebaseHost + "/humidity.json");
    http.addHeader("Content-Type", "application/json");
    http.PUT(String(humidity));
    http.end();

    //---------------------------------
    // Upload Gas Value
    //---------------------------------

    http.begin(firebaseHost + "/gasValue.json");
    http.addHeader("Content-Type", "application/json");
    http.PUT(String(gasValue));
    http.end();

    //---------------------------------
    // Upload Gas Status
    //---------------------------------

    http.begin(firebaseHost + "/gasStatus.json");
    http.addHeader("Content-Type", "application/json");
    http.PUT("\"" + gasStatus + "\"");
    http.end();

  }

  delay(3000);
}
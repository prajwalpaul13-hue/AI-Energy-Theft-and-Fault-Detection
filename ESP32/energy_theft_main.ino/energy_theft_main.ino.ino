
#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <math.h>

#include <MycilaPZEM.h>
#include <LiquidCrystal_I2C.h>

const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";


const char* THINGSPEAK_WRITE_API_KEY = "YOUR_WRITE_API_KEY";

const char* THINGSPEAK_URL =
  "http://api.thingspeak.com/update";


const char* ML_API_URL = "http://YOUR_LAPTOP_IP:5000/predict";


#define PZEM1_RX 16
#define PZEM1_TX 17

#define PZEM2_RX 18
#define PZEM2_TX 19

#define PZEM_ADDRESS 0xF8

// -------- LCD --------
#define LCD_SDA 21
#define LCD_SCL 22
#define LCD_ADDRESS 0x27

// -------- INDICATORS --------
#define GREEN_LED 25
#define YELLOW_LED 26
#define RED_LED 27
#define BUZZER_PIN 32

// Relay switching deliberately disabled.
#define RELAY1_PIN 23
#define RELAY2_PIN 33

Mycila::PZEM pzemSupply;
Mycila::PZEM pzemLoad;

Mycila::PZEM::Data supplyData;
Mycila::PZEM::Data loadData;


bool supplyReceived = false;
bool loadReceived = false;

float currentDifference = 0.0;

int systemStatus = -1;
int mlStatus = -1;



unsigned long lastDisplay = 0;
unsigned long lastSerial = 0;
unsigned long lastThingSpeak = 0;
unsigned long lastMLRequest = 0;
unsigned long lastWiFiAttempt = 0;

int displayPage = 0;

void supplyCallback(
  Mycila::PZEM::EventType eventType,
  const Mycila::PZEM::Data& data
) {
  if (eventType == Mycila::PZEM::EventType::EVT_READ) {

    supplyData = data;
    supplyReceived = true;

    Serial.printf(
      "SUPPLY: %.2f V | %.3f A | %.2f W\n",
      data.voltage,
      data.current,
      data.activePower
    );

  } else {

    Serial.printf(
      "SUPPLY PZEM event: %d\n",
      static_cast<int>(eventType)
    );
  }
}



void loadCallback(
  Mycila::PZEM::EventType eventType,
  const Mycila::PZEM::Data& data
) {
  if (eventType == Mycila::PZEM::EventType::EVT_READ) {

    loadData = data;
    loadReceived = true;

    Serial.printf(
      "LOAD: %.2f V | %.3f A | %.2f W\n",
      data.voltage,
      data.current,
      data.activePower
    );

  } else {

    Serial.printf(
      "LOAD PZEM event: %d\n",
      static_cast<int>(eventType)
    );
  }
}


void connectWiFi() {

  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  Serial.println("Connecting to WiFi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  lastWiFiAttempt = millis();
}

void maintainWiFi() {

  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  if (millis() - lastWiFiAttempt >= 15000) {
    connectWiFi();
  }
}



void detectStatus() {

  if (!supplyReceived || !loadReceived) {
    systemStatus = -1;
    return;
  }

  if (supplyData.voltage < 100 ||
      loadData.voltage < 100) {

    systemStatus = -1;
    return;
  }

  currentDifference =
    fabsf(supplyData.current - loadData.current);

  float threshold =
    fmaxf(0.15f, supplyData.current * 0.15f);

  if (currentDifference > threshold) {
    systemStatus = 1;
  } else {
    systemStatus = 0;
  }
}



void updateIndicators() {

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW);

  // Default: buzzer OFF.
  digitalWrite(BUZZER_PIN, LOW);

  if (systemStatus == -1) {

    
    digitalWrite(YELLOW_LED, HIGH);

  } else if (systemStatus == 0) {

    digitalWrite(GREEN_LED, HIGH);

  } else if (systemStatus == 1) {

    digitalWrite(RED_LED, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
  }
}



void updateLCD() {

  lcd.clear();

  if (displayPage == 0) {

    lcd.setCursor(0, 0);
    lcd.print("SUPPLY METER");

    lcd.setCursor(0, 1);

    if (supplyReceived) {

      lcd.print(supplyData.voltage, 1);
      lcd.print("V ");

      lcd.print(supplyData.current, 2);
      lcd.print("A");

    } else {

      lcd.print("Waiting...");
    }

  } else if (displayPage == 1) {

    lcd.setCursor(0, 0);
    lcd.print("LOAD METER");

    lcd.setCursor(0, 1);

    if (loadReceived) {

      lcd.print(loadData.voltage, 1);
      lcd.print("V ");

      lcd.print(loadData.current, 2);
      lcd.print("A");

    } else {

      lcd.print("Waiting...");
    }

  } else {

    lcd.setCursor(0, 0);
    lcd.print("SYSTEM STATUS");

    lcd.setCursor(0, 1);

    if (systemStatus == -1) {
      lcd.print("WAITING DATA");
    } else if (systemStatus == 0) {
      lcd.print("STATUS: NORMAL");
    } else {
      lcd.print("ANOMALY ALERT!");
    }
  }

  displayPage++;

  if (displayPage > 2) {
    displayPage = 0;
  }
}


void sendPythonData() {

  if (!supplyReceived || !loadReceived) {
    return;
  }

  Serial.print("DATA,");

  Serial.print(supplyData.voltage, 2);
  Serial.print(",");

  Serial.print(supplyData.current, 3);
  Serial.print(",");

  Serial.print(supplyData.activePower, 2);
  Serial.print(",");

  Serial.print(loadData.voltage, 2);
  Serial.print(",");

  Serial.print(loadData.current, 3);
  Serial.print(",");

  Serial.print(loadData.activePower, 2);
  Serial.print(",");

  Serial.print(currentDifference, 3);
  Serial.print(",");

  Serial.println(systemStatus);
}


void sendToML() {

  if (WiFi.status() != WL_CONNECTED) {
    mlStatus = -1;
    return;
  }

  if (!supplyReceived || !loadReceived ||
      systemStatus < 0) {

    mlStatus = -1;
    return;
  }

  HTTPClient http;

  http.setTimeout(3000);

  if (!http.begin(ML_API_URL)) {
    mlStatus = -1;
    Serial.println("ML API connection failed.");
    return;
  }

  http.addHeader("Content-Type", "application/json");

  JsonDocument doc;

  doc["supply_voltage"] = supplyData.voltage;
  doc["supply_current"] = supplyData.current;
  doc["supply_power"] = supplyData.activePower;

  doc["load_voltage"] = loadData.voltage;
  doc["load_current"] = loadData.current;
  doc["load_power"] = loadData.activePower;

  doc["current_difference"] = currentDifference;

  String payload;
  serializeJson(doc, payload);

  int response = http.POST(payload);

  if (response == 200) {

    String result = http.getString();

    JsonDocument responseDoc;

    DeserializationError error =
      deserializeJson(responseDoc, result);

    if (!error &&
        responseDoc["status_code"].is<int>()) {

      int prediction = responseDoc["status_code"];

      if (prediction >= 0 && prediction <= 2) {

        mlStatus = prediction;

        Serial.print("ML prediction: ");
        Serial.println(
          responseDoc["status"].as<String>()
        );

      } else {
        mlStatus = -1;
      }

    } else {
      mlStatus = -1;
      Serial.println("Invalid ML response.");
    }

  } else {

    mlStatus = -1;

    Serial.print("ML API unavailable. HTTP: ");
    Serial.println(response);
  }

  http.end();
}


void uploadThingSpeak() {

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("ThingSpeak: WiFi unavailable.");
    return;
  }

  if (!supplyReceived || !loadReceived ||
      systemStatus < 0) {

    Serial.println("ThingSpeak: Waiting for readings.");
    return;
  }

  HTTPClient http;

  http.setTimeout(5000);

  String url = String(THINGSPEAK_URL);

  url += "?api_key=" + String(THINGSPEAK_API_KEY);

  url += "&field1=" + String(supplyData.voltage, 2);
  url += "&field2=" + String(supplyData.current, 3);
  url += "&field3=" + String(supplyData.activePower, 2);

  url += "&field4=" + String(loadData.voltage, 2);
  url += "&field5=" + String(loadData.current, 3);
  url += "&field6=" + String(loadData.activePower, 2);

  url += "&field7=" + String(currentDifference, 3);
  url += "&field8=" + String(systemStatus);

  if (!http.begin(url)) {
    Serial.println("ThingSpeak initialization failed.");
    return;
  }

  int response = http.GET();

  if (response == 200) {

    String entryID = http.getString();

    Serial.print("ThingSpeak entry ID: ");
    Serial.println(entryID);

    if (entryID.toInt() == 0) {
      Serial.println(
        "Upload not accepted. Check channel/key/rate."
      );
    }

  } else {

    Serial.print("ThingSpeak HTTP error: ");
    Serial.println(response);
  }

  http.end();
}


void setup() {

  Serial.begin(115200);
  delay(1500);

  Serial.println();
  Serial.println("==================================");
  Serial.println("AI ENERGY THEFT DETECTION");
  Serial.println("ESP32 - TWO PZEM METERS");
  Serial.println("TEMPERATURE SENSOR DISABLED");
  Serial.println("==================================");

  // Indicators
  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, HIGH);
  digitalWrite(RED_LED, LOW);
  digitalWrite(BUZZER_PIN, LOW);


  Wire.begin(LCD_SDA, LCD_SCL);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("AI ENERGY THEFT");

  lcd.setCursor(0, 1);
  lcd.print("Starting...");

  // Supply PZEM
  pzemSupply.begin(
    Serial1,
    PZEM1_RX,
    PZEM1_TX,
    PZEM_ADDRESS,
    true
  );

  pzemSupply.setCallback(supplyCallback);

  // Load PZEM
  pzemLoad.begin(
    Serial2,
    PZEM2_RX,
    PZEM2_TX,
    PZEM_ADDRESS,
    true
  );

  pzemLoad.setCallback(loadCallback);


  connectWiFi();

  Serial.println("Setup completed.");
}



void loop() {

  unsigned long now = millis();

  maintainWiFi();

  // Preliminary threshold detection
  detectStatus();

  // Indicators
  updateIndicators();

  // LCD every 3 seconds
  if (now - lastDisplay >= 3000) {

    lastDisplay = now;
    updateLCD();
  }

  // Serial data every 5 seconds
  if (now - lastSerial >= 5000) {

    lastSerial = now;

    sendPythonData();

    Serial.print("Threshold status: ");
    Serial.println(systemStatus);
  }

  // Flask ML request every 5 seconds
  if (now - lastMLRequest >= 5000) {

    lastMLRequest = now;
    sendToML();
  }

  // ThingSpeak every 20 seconds
  if (now - lastThingSpeak >= 20000) {

    lastThingSpeak = now;
    uploadThingSpeak();
  }

  delay(10);
}

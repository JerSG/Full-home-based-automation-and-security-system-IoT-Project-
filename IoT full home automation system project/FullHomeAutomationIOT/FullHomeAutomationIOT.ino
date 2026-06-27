#include <LiquidCrystal_I2C.h>
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <DHT.h>
#include <ESP8266WebServer.h>
#include <ArduinoJson.h>

#define BLYNK_TEMPLATE_ID "TMPL6mtkDWAam"
#define BLYNK_TEMPLATE_NAME "Full Home Automation IoT"

LiquidCrystal_I2C lcd(0x27, 16, 2);
ESP8266WebServer server(80);

char auth[] = "AVDGKIHhCNIr2nQo9Db9zyAaRVmBEu_7";
char ssid[] = "SGEORGE24";
char pass[] = "Royalton21*";

DHT dht(D3, DHT22);
BlynkTimer timer;
bool pirbutton = 0;

#define Buzzer D0
#define MQ2 A0
#define trig D4
#define echo D5
#define PIR D6
#define relay1 D7
#define relay2 D8

BLYNK_WRITE(V0) {
  pirbutton = param.asInt();
}

void handleDashboard() {
  StaticJsonDocument<200> json;
  int gasValue = analogRead(MQ2);
  gasValue = map(gasValue, 0, 1024, 0, 100);  // Map the gas value

  json["gas_level"] = gasValue;  // Send mapped value

  json["temperature"] = dht.readTemperature();
  json["humidity"] = dht.readHumidity();
  json["motion_detected"] = digitalRead(PIR);
  json["water_level"] = pulseIn(echo, HIGH) / 29 / 2;
  json["relay1"] = digitalRead(relay1) == LOW ? "ON" : "OFF";
  json["relay2"] = digitalRead(relay2) == LOW ? "ON" : "OFF";

  String response;
  serializeJson(json, response);

  String html = "<html><head>";
  html += "<style>";
  html += "body { font-family: Arial, sans-serif; background-color: #f4f4f9; color: #333; margin: 0; padding: 0; text-align: center; }";
  html += "table { width: 80%; margin: 20px auto; border-collapse: collapse; border: 1px solid #ddd; }";
  html += "th, td { padding: 12px; text-align: center; border: 1px solid #ddd; }";
  html += "th { background-color: #4CAF50; color: white; }";
  html += "td { background-color: #f2f2f2; }";
  html += "h1 { color: #333; }";
  html += "p { font-size: 18px; }";
  html += "</style>";
  html += "</head><body>";
  html += "<h1>Full Home Automation Dashboard</h1>";
  html += "<table>";
  html += "<tr><th>Parameter</th><th>Value</th></tr>";
  html += "<tr><td>Gas Level</td><td>" + String(gasValue) + "</td></tr>";  // Show mapped gas value
  html += "<tr><td>Temperature (°C)</td><td>" + String(json["temperature"].as<float>()) + "</td></tr>";
  html += "<tr><td>Humidity (%)</td><td>" + String(json["humidity"].as<float>()) + "</td></tr>";
  html += "<tr><td>Motion Detected</td><td>" + String(json["motion_detected"].as<int>() == 1 ? "Yes" : "No") + "</td></tr>";
  html += "<tr><td>Water Level</td><td>" + String(json["water_level"].as<float>()) + " cm</td></tr>";
  html += "<tr><td>Relay 1</td><td>" + String(json["relay1"].as<String>()) + "</td></tr>";
  html += "<tr><td>Relay 2</td><td>" + String(json["relay2"].as<String>()) + "</td></tr>";
  html += "</table>";
  html += "</body></html>";

  server.send(200, "text/html", html); // Send the formatted HTML response
}

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();

  pinMode(Buzzer, OUTPUT);
  pinMode(PIR, INPUT);
  pinMode(trig, OUTPUT);
  pinMode(echo, INPUT);
  pinMode(relay1, OUTPUT);
  pinMode(relay2, OUTPUT);

  digitalWrite(relay1, HIGH);
  digitalWrite(relay2, HIGH);

  Blynk.begin(auth, ssid, pass, "blynk.cloud", 80);
  dht.begin();

  lcd.setCursor(0, 0);
  lcd.print("Home Automation");
  lcd.setCursor(4, 1);
  lcd.print("System");
  delay(2000);
  lcd.clear();

  // Print the ESP IP address to the Serial Monitor
  Serial.print("ESP IP Address: ");
  Serial.println(WiFi.localIP());

  timer.setInterval(1000L, gassensor);
  timer.setInterval(2000L, DHT22sensor);
  timer.setInterval(1500L, pirsensor);
  timer.setInterval(2000L, ultrasonic);

  server.on("/dashboard", HTTP_GET, handleDashboard);
  server.begin();
}

void loop() {
  Blynk.run();
  timer.run();
  server.handleClient();

  // Print temperature, humidity, and PIR motion status to the Serial Monitor
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  bool motionDetected = digitalRead(PIR);

  if (isnan(h) || isnan(t)) {
    Serial.println("Failed to read from DHT sensor!");
  } else {
    Serial.print("Temperature: ");
    Serial.print(t);
    Serial.print(" °C, Humidity: ");
    Serial.print(h);
    Serial.print(" %, Motion Detected: ");
    Serial.println(motionDetected ? "Yes" : "No");
  }

  delay(2000); // Delay for 2 seconds before printing again
}

void gassensor() {
  int value = analogRead(MQ2);
  value = map(value, 0, 1024, 0, 100);

  Serial.print("Gas Level: ");
  Serial.println(value);

  if (value > 55) {
    Blynk.notify("Warning! Gas leak detected");
    digitalWrite(Buzzer, HIGH);
  } else {
    digitalWrite(Buzzer, LOW);
  }

  Blynk.virtualWrite(V1, value);
}

void DHT22sensor() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }

  Blynk.virtualWrite(V2, t);
  Blynk.virtualWrite(V3, h);
}

void pirsensor() {
  bool value = digitalRead(PIR);

  if (pirbutton == 1 && value == 1) {
    Blynk.notify("Warning! Motion detected");
    digitalWrite(Buzzer, HIGH);
  } else {
    digitalWrite(Buzzer, LOW);
  }
}

void ultrasonic() {
  digitalWrite(trig, LOW);
  delayMicroseconds(4);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);
  long t = pulseIn(echo, HIGH);
  long cm = t / 29 / 2;

  Blynk.virtualWrite(V4, cm);
}

BLYNK_WRITE(V5) {
  bool RelayOne = param.asInt();
  digitalWrite(relay1, RelayOne ? LOW : HIGH);
}

BLYNK_WRITE(V6) {
  bool RelayTwo = param.asInt();
  digitalWrite(relay2, RelayTwo ? LOW : HIGH);
}

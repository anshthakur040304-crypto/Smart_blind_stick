#define BLYNK_TEMPLATE_ID "TMPL3U1rZWElT"
#define BLYNK_TEMPLATE_NAME "Blind Stick Alert"
#define BLYNK_AUTH_TOKEN "zMmDRovygw1qwEl_q7rr4EiukPsVwsak"

#include <SoftwareSerial.h>
#include <TinyGPSPlus.h>
#include <DFRobotDFPlayerMini.h>
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>

// ---- Wi-Fi ----
char ssid[] = "donttouch";
char pass[] = "987654321";

// ---- GPS Pins ----
#define RX_PIN D6   // GPS TX → NodeMCU D6
#define TX_PIN D5   // GPS RX → NodeMCU D5 (optional)
#define BUTTON_PIN D4  // Push button to GND

// ---- DFPlayer + Ultrasonic + Motor ----
#define DF_TX D2    // NodeMCU TX → DFPlayer RX
#define DF_RX D7    // NodeMCU RX ← DFPlayer TX (optional)
#define TRIG_PIN D1 // Ultrasonic Trigger
#define ECHO_PIN D8 // Ultrasonic Echo
#define MOTOR_PIN D3 // L298N IN1 (motor control)

// ---- Objects ----
SoftwareSerial gpsSerial(RX_PIN, TX_PIN);
SoftwareSerial dfSerial(DF_RX, DF_TX); // (RX, TX)
TinyGPSPlus gps;
DFRobotDFPlayerMini player;

// ---- Variables ----
bool lastButtonState = HIGH;
unsigned long lastPrint = 0;
long duration;
float distance;

void setup() {
  Serial.begin(115200);
  gpsSerial.begin(9600);
  dfSerial.begin(9600);

  pinMode(BUTTON_PIN, INPUT_PULLUP); // one leg → D4, other → GND
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(MOTOR_PIN, OUTPUT);

  // ---- Wi-Fi + Blynk ----
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // ---- DFPlayer Setup ----
  Serial.println("Testing DFPlayer...");
  if (!player.begin(dfSerial)) {
    Serial.println("❌ DFPlayer not detected!");
  } else {
    Serial.println("✅ DFPlayer connected!");
    player.volume(25);  // Set volume (0–30)
  }

  Serial.println("\n🚀 GPS + DFPlayer + Ultrasonic + Motor + Blynk System Starting...");
}

void loop() {
  Blynk.run();

  // ---- GPS Reading ----
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }

  // ---- Print GPS data every 3 seconds ----
  if (millis() - lastPrint > 3000) {
    printGPSData();
    lastPrint = millis();
  }

  // ---- Button press detection ----
  bool currentState = digitalRead(BUTTON_PIN);
  if (currentState == LOW && lastButtonState == HIGH) {
    Serial.println("🟢 Button Pressed! Sending Alert...");
    sendBlynkAlert();
    delay(2000); // debounce
  }
  lastButtonState = currentState;

  // ---- Ultrasonic Distance Measurement ----
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  duration = pulseIn(ECHO_PIN, HIGH, 30000);
  distance = duration * 0.034 / 2;

  Serial.print("📏 Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  // ---- DFPlayer + Motor Control ----
  if (distance > 0 && distance < 100) {
    Serial.println("⚠️ Object very close (<10cm) — playing 001.mp3 and vibrating");
    player.play(1);           // Play alert audio
    digitalWrite(MOTOR_PIN, HIGH);  // Turn motor ON
    delay(3000);
    digitalWrite(MOTOR_PIN, LOW);   // Turn motor OFF after alert
  } 
  else if (distance > 100 && distance < 150) {
    Serial.println("🔊 Playing 002.mp3...");
    player.play(2);   // Play normal audio
    delay(5000);
    Serial.println("🔁 Replaying 002.mp3...");
  }

  delay(500);
}

// ------------------------------------------------------
// 🛰️ Print live GPS data
// ------------------------------------------------------
void printGPSData() {
  if (gps.location.isValid()) {
    Serial.print("📍 Latitude: ");
    Serial.print(gps.location.lat(), 6);
    Serial.print(" | Longitude: ");
    Serial.print(gps.location.lng(), 6);
    Serial.print(" | Satellites: ");
    Serial.println(gps.satellites.value());
  } else {
    Serial.println("⚠️ Waiting for valid GPS signal...");
  }
}

// ------------------------------------------------------
// 🚨 Send Blynk Event (Triggers Email Notification)
// ------------------------------------------------------
void sendBlynkAlert() {
  if (gps.location.isValid()) {
    String lat = String(gps.location.lat(), 6);
    String lon = String(gps.location.lng(), 6);
    String link = "https://maps.google.com/?q=" + lat + "," + lon;

    String message = "🚨 Emergency Alert!\nLatitude: " + lat +
                     "\nLongitude: " + lon +
                     "\nGoogle Maps: " + link;

    Serial.println("\n===== ALERT SENT =====");
    Serial.println(message);
    Serial.println("======================\n");

    Blynk.logEvent("button_pressed", message);
    Serial.println("✅ Alert event sent to Blynk!");
  } else {
    Serial.println("⚠️ Cannot send alert — GPS not ready!");
  }
}

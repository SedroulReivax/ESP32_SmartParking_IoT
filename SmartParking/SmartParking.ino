#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <U8g2lib.h>

// OLED Display Configuration using U8g2
// For SH1106 128x64 I2C display with explicit pin specification
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE, /* clock=*/ 22, /* data=*/ 21);

// Alternative constructors for different display types:
// For SSD1306: U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE, /* clock=*/ 22, /* data=*/ 21);
// For software I2C: U8G2_SH1106_128X64_NONAME_F_SW_I2C u8g2(U8G2_R0, /* clock=*/ 22, /* data=*/ 21, /* reset=*/ U8X8_PIN_NONE);

// IR Sensor Pins
#define IR_SENSOR_1 2
#define IR_SENSOR_2 4
#define IR_SENSOR_3 5
#define IR_SENSOR_4 18

// WiFi Configuration
const char* ssid = "No Internet";
const char* password = "244466666";

// ThingSpeak Configuration
const char* server = "api.thingspeak.com";
String writeAPIKey = "OEVXHENYPBMLJOY9";

// Variables
bool slot1_occupied = false;
bool slot2_occupied = false;
bool slot3_occupied = false;
bool slot4_occupied = false;

unsigned long lastUpdate = 0;
const unsigned long updateInterval = 15000; // Update ThingSpeak every 15 seconds

void setup() {
  Serial.begin(115200);
  
  // Initialize IR sensors
  pinMode(IR_SENSOR_1, INPUT);
  pinMode(IR_SENSOR_2, INPUT);
  pinMode(IR_SENSOR_3, INPUT);
  pinMode(IR_SENSOR_4, INPUT);
  
  // Initialize U8g2 display
  u8g2.begin();
  u8g2.enableUTF8Print();  // Enable UTF8 support for better text rendering
  delay(1000); // Give display time to initialize
  
  // Display startup message
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 15, "Starting...");
  u8g2.sendBuffer();
  delay(2000);
  
  // Connect to WiFi
  WiFi.begin(ssid, password);
  u8g2.clearBuffer();
  u8g2.drawStr(0, 15, "Connecting WiFi...");
  u8g2.sendBuffer();
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }
  
  Serial.println("WiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  
  u8g2.clearBuffer();
  u8g2.drawStr(0, 15, "WiFi Connected!");
  u8g2.drawStr(0, 30, WiFi.localIP().toString().c_str());
  u8g2.sendBuffer();
  delay(2000);
}

void loop() {
  // Read IR sensors (LOW = object detected, HIGH = no object)
  slot1_occupied = !digitalRead(IR_SENSOR_1);
  slot2_occupied = !digitalRead(IR_SENSOR_2);
  slot3_occupied = !digitalRead(IR_SENSOR_3);
  slot4_occupied = !digitalRead(IR_SENSOR_4);
  
  // Display parking status on OLED
  displayParkingStatus();
  
  // Update ThingSpeak every 15 seconds
  if (millis() - lastUpdate >= updateInterval) {
    if (WiFi.status() == WL_CONNECTED) {
      updateThingSpeak();
      lastUpdate = millis();
    } else {
      checkWiFiConnection();
    }
  }
  
  delay(1000); // Update display every second
}

void displayParkingStatus() {
  u8g2.clearBuffer();
  
  // Title
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(25, 10, "PARKING STATUS");
  
  // Draw parking slots
  int slotWidth = 25;
  int slotHeight = 20;
  int startX = 10;
  int startY = 15;
  int spacing = 27; // Adjusted for better fit
  
  // Slot 1
  u8g2.drawFrame(startX, startY, slotWidth, slotHeight);
  if (slot1_occupied) {
    u8g2.drawBox(startX + 2, startY + 2, slotWidth - 4, slotHeight - 4);
  }
  u8g2.drawStr(startX + 10, startY + 45, "1");
  
  // Slot 2
  u8g2.drawFrame(startX + spacing, startY, slotWidth, slotHeight);
  if (slot2_occupied) {
    u8g2.drawBox(startX + spacing + 2, startY + 2, slotWidth - 4, slotHeight - 4);
  }
  u8g2.drawStr(startX + spacing + 10, startY + 45, "2");
  
  // Slot 3
  u8g2.drawFrame(startX + (2 * spacing), startY, slotWidth, slotHeight);
  if (slot3_occupied) {
    u8g2.drawBox(startX + (2 * spacing) + 2, startY + 2, slotWidth - 4, slotHeight - 4);
  }
  u8g2.drawStr(startX + (2 * spacing) + 10, startY + 45, "3");
  
  // Slot 4
  u8g2.drawFrame(startX + (3 * spacing), startY, slotWidth, slotHeight);
  if (slot4_occupied) {
    u8g2.drawBox(startX + (3 * spacing) + 2, startY + 2, slotWidth - 4, slotHeight - 4);
  }
  u8g2.drawStr(startX + (3 * spacing) + 10, startY + 45, "4");
  
  // Status text
  int available = 0;
  if (!slot1_occupied) available++;
  if (!slot2_occupied) available++;
  if (!slot3_occupied) available++;
  if (!slot4_occupied) available++;
  
  String availableText = "Available: " + String(available) + "/4";
  u8g2.drawStr(0, 55, availableText.c_str());
  
  // WiFi status
  if (WiFi.status() == WL_CONNECTED) {
    u8g2.drawStr(80, 55, "WiFi: OK");
  } else {
    u8g2.drawStr(80, 55, "WiFi: ERR");
  }
  
  u8g2.sendBuffer();
}

void updateThingSpeak() {
  HTTPClient http;
  
  // Prepare ThingSpeak URL with data
  String url = "http://api.thingspeak.com/update?api_key=" + writeAPIKey;
  url += "&field1=" + String(slot1_occupied ? 1 : 0);
  url += "&field2=" + String(slot2_occupied ? 1 : 0);
  url += "&field3=" + String(slot3_occupied ? 1 : 0);
  url += "&field4=" + String(slot4_occupied ? 1 : 0);
  
  // Calculate available slots
  int available_slots = 0;
  if (!slot1_occupied) available_slots++;
  if (!slot2_occupied) available_slots++;
  if (!slot3_occupied) available_slots++;
  if (!slot4_occupied) available_slots++;
  
  url += "&field5=" + String(available_slots);
  
  http.begin(url);
  int httpResponseCode = http.GET();
  
  if (httpResponseCode > 0) {
    String response = http.getString();
    Serial.println("ThingSpeak update successful");
    Serial.println("Response: " + response);
  } else {
    Serial.println("Error updating ThingSpeak");
    Serial.println("HTTP Response code: " + String(httpResponseCode));
  }
  
  http.end();
}

// Function to check WiFi connection and reconnect if needed
void checkWiFiConnection() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected. Reconnecting...");
    
    // Show reconnection status on display
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(0, 15, "WiFi Reconnecting...");
    u8g2.sendBuffer();
    
    WiFi.begin(ssid, password);
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
      delay(500);
      Serial.print(".");
      attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
      Serial.println("\nWiFi reconnected!");
    } else {
      Serial.println("\nFailed to reconnect to WiFi");
    }
  }
}
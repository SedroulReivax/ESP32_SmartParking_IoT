#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED Display Configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// IR Sensor Pins
#define IR_SENSOR_1 2
#define IR_SENSOR_2 4
#define IR_SENSOR_3 5
#define IR_SENSOR_4 18

// WiFi Configuration
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// ThingSpeak Configuration
const char* server = "api.thingspeak.com";
String writeAPIKey = "YOUR_WRITE_API_KEY";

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
  
  // Initialize OLED display
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }
  
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,0);
  display.println("Starting...");
  display.display();
  delay(2000);
  
  // Connect to WiFi
  WiFi.begin(ssid, password);
  display.clearDisplay();
  display.setCursor(0,0);
  display.println("Connecting WiFi...");
  display.display();
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }
  
  Serial.println("WiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  
  display.clearDisplay();
  display.setCursor(0,0);
  display.println("WiFi Connected!");
  display.println(WiFi.localIP());
  display.display();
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
    }
  }
  
  delay(1000); // Update display every second
}

void displayParkingStatus() {
  display.clearDisplay();
  
  // Title
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(25, 0);
  display.println("PARKING STATUS");
  
  // Draw parking slots
  int slotWidth = 25;
  int slotHeight = 20;
  int startX = 10;
  int startY = 15;
  int spacing = 30;
  
  // Slot 1
  display.drawRect(startX, startY, slotWidth, slotHeight, SSD1306_WHITE);
  if (slot1_occupied) {
    display.fillRect(startX + 2, startY + 2, slotWidth - 4, slotHeight - 4, SSD1306_WHITE);
  }
  display.setCursor(startX + 8, startY + 25);
  display.setTextSize(1);
  display.println("1");
  
  // Slot 2
  display.drawRect(startX + spacing, startY, slotWidth, slotHeight, SSD1306_WHITE);
  if (slot2_occupied) {
    display.fillRect(startX + spacing + 2, startY + 2, slotWidth - 4, slotHeight - 4, SSD1306_WHITE);
  }
  display.setCursor(startX + spacing + 8, startY + 25);
  display.println("2");
  
  // Slot 3
  display.drawRect(startX + (2 * spacing), startY, slotWidth, slotHeight, SSD1306_WHITE);
  if (slot3_occupied) {
    display.fillRect(startX + (2 * spacing) + 2, startY + 2, slotWidth - 4, slotHeight - 4, SSD1306_WHITE);
  }
  display.setCursor(startX + (2 * spacing) + 8, startY + 25);
  display.println("3");
  
  // Slot 4
  display.drawRect(startX + (3 * spacing), startY, slotWidth, slotHeight, SSD1306_WHITE);
  if (slot4_occupied) {
    display.fillRect(startX + (3 * spacing) + 2, startY + 2, slotWidth - 4, slotHeight - 4, SSD1306_WHITE);
  }
  display.setCursor(startX + (3 * spacing) + 8, startY + 25);
  display.println("4");
  
  // Status text
  display.setCursor(0, 45);
  display.print("Available: ");
  int available = 0;
  if (!slot1_occupied) available++;
  if (!slot2_occupied) available++;
  if (!slot3_occupied) available++;
  if (!slot4_occupied) available++;
  display.print(available);
  display.print("/4");
  
  // WiFi status
  display.setCursor(0, 55);
  if (WiFi.status() == WL_CONNECTED) {
    display.print("WiFi: OK");
  } else {
    display.print("WiFi: ERROR");
  }
  
  display.display();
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

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <HTTPClient.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Button pins
const int BTN_CHEST = 32;   // Button 1 - Press on chest (down position)
const int BTN_BACK  = 25;   // Button 2 - Press on back (up position)
const int BTN_UPLOAD = 12;  // Button 3 - Upload to cloud

// WiFi credentials - CHANGE THESE
const char* ssid = "6853";
const char* password = "12345678";

// Google Apps Script Web App URL - CHANGE THIS TO YOUR DEPLOYED URL
const char* scriptUrl = "https://script.google.com/macros/s/YOUR_DEPLOYMENT_ID/exec";

// Device ID (if multiple devices)
const char* deviceId = "Device1";

// Push-up counting
unsigned long localCount = 0;
bool chestPressed = false;
bool waitingForBack = false;

// Button debouncing
unsigned long lastChestTime = 0;
unsigned long lastBackTime = 0;
unsigned long lastUploadTime = 0;
int lastChestState = LOW;
int lastBackState = LOW;
int lastUploadState = LOW;
const unsigned long DEBOUNCE_MS = 50;

// Display
bool displayFound = false;

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("=================================");
  Serial.println("Salesians 120th Anniversary");
  Serial.println("43,800 Push-ups Challenge");
  Serial.println("=================================");

  // Initialize I2C and OLED
  Wire.begin(21, 22);
  
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found!");
    displayFound = false;
  } else {
    displayFound = true;
    Serial.println("OLED initialized");
    
    // Show welcome screen
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("Salesians 120th");
    display.println("Push-up Challenge");
    display.println();
    display.println("Target: 43,800");
    display.println();
    display.println("Connecting WiFi...");
    display.display();
  }

  // Setup buttons
  pinMode(BTN_CHEST, INPUT);
  pinMode(BTN_BACK, INPUT);
  pinMode(BTN_UPLOAD, INPUT);

  // Connect to WiFi
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi Connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi Failed! Will work offline.");
  }

  delay(1000);
  displayStatus();
  
  Serial.println("\nInstructions:");
  Serial.println("1. Press CHEST button (going down)");
  Serial.println("2. Press BACK button (going up)");
  Serial.println("3. Press UPLOAD button to send data to cloud");
  Serial.println();
}

void loop() {
  unsigned long now = millis();
  
  // Read button states with debouncing
  int chestReading = digitalRead(BTN_CHEST);
  int backReading = digitalRead(BTN_BACK);
  int uploadReading = digitalRead(BTN_UPLOAD);
  
  // CHEST BUTTON - Start push-up (going down)
  if (chestReading == HIGH && lastChestState == LOW && (now - lastChestTime) > DEBOUNCE_MS) {
    lastChestTime = now;
    
    if (!waitingForBack) {
      waitingForBack = true;
      chestPressed = true;
      Serial.println(">> Chest pressed - waiting for back press...");
      
      if (displayFound) {
        display.clearDisplay();
        display.setTextSize(2);
        display.setCursor(0, 0);
        display.println("DOWN");
        display.setTextSize(1);
        display.setCursor(0, 20);
        display.println("Press back button");
        display.println("to complete!");
        display.display();
      }
    }
  }
  lastChestState = chestReading;
  
  // BACK BUTTON - Complete push-up (going up)
  if (backReading == HIGH && lastBackState == LOW && (now - lastBackTime) > DEBOUNCE_MS) {
    lastBackTime = now;
    
    if (waitingForBack && chestPressed) {
      // Valid push-up completed!
      localCount++;
      waitingForBack = false;
      chestPressed = false;
      
      Serial.print("✓ Push-up #");
      Serial.print(localCount);
      Serial.println(" completed!");
      
      displayStatus();
    }
  }
  lastBackState = backReading;
  
  // UPLOAD BUTTON - Upload to cloud
  if (uploadReading == HIGH && lastUploadState == LOW && (now - lastUploadTime) > DEBOUNCE_MS) {
    lastUploadTime = now;
    uploadToCloud();
  }
  lastUploadState = uploadReading;
  
  delay(10);
}

void displayStatus() {
  if (!displayFound) return;
  
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  
  // Title
  display.setCursor(0, 0);
  display.println("Push-up Counter");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);
  
  // Current count (large)
  display.setTextSize(3);
  display.setCursor(0, 15);
  display.print(localCount);
  
  // Target info
  display.setTextSize(1);
  display.setCursor(0, 40);
  display.print("Target: 43,800");
  
  // Progress percentage
  float percent = (localCount / 43800.0) * 100;
  display.setCursor(0, 50);
  display.print("Progress: ");
  display.print(percent, 2);
  display.println("%");
  
  display.display();
}

void uploadToCloud() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("! WiFi not connected - cannot upload");
    
    if (displayFound) {
      display.clearDisplay();
      display.setCursor(0, 20);
      display.println("WiFi not");
      display.println("connected!");
      display.display();
      delay(2000);
      displayStatus();
    }
    return;
  }
  
  Serial.println("\n>>> Uploading to cloud...");
  
  if (displayFound) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 20);
    display.println("Uploading...");
    display.display();
  }
  
  HTTPClient http;
  
  // Build URL with parameters
  String url = String(scriptUrl);
  url += "?device=";
  url += deviceId;
  url += "&count=";
  url += String(localCount);
  
  Serial.print("URL: ");
  Serial.println(url);
  
  http.begin(url);
  http.setTimeout(15000); // 15 second timeout
  
  int httpCode = http.GET();
  
  if (httpCode > 0) {
    Serial.print("HTTP Response: ");
    Serial.println(httpCode);
    
    if (httpCode == 200) {
      String response = http.getString();
      Serial.println("Response: " + response);
      Serial.println("✓ Upload successful!");
      
      if (displayFound) {
        display.clearDisplay();
        display.setTextSize(1);
        display.setCursor(0, 10);
        display.println("Upload Success!");
        display.println();
        display.print("Sent: ");
        display.print(localCount);
        display.println(" push-ups");
        display.display();
        delay(3000);
        displayStatus();
      }
    } else {
      Serial.println("! Upload failed - wrong response code");
      showError("Upload failed!");
    }
  } else {
    Serial.print("! HTTP Error: ");
    Serial.println(http.errorToString(httpCode));
    showError("Connection error!");
  }
  
  http.end();
}

void showError(const char* message) {
  if (!displayFound) return;
  
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 20);
  display.println(message);
  display.println("Check connection");
  display.display();
  delay(2000);
  displayStatus();
}

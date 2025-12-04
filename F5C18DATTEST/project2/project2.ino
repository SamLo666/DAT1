#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// WiFi credentials - CHANGE THESE TO YOUR NETWORK
const char* ssid = "6853";
const char* password = "12345678";

// Open-Meteo API (no API key needed!)
const char* latitude = "22.2006";
const char* longitude = "113.5461";

// Button pins - using your existing buttons
const int BTN_NEXT = 32;    // Button 1 - Next day
const int BTN_PREV = 25;    // Button 2 - Previous day

// Debounce variables
unsigned long lastDebounceNext = 0;
unsigned long lastDebouncePrev = 0;
int lastReadingNext = HIGH;
int lastReadingPrev = HIGH;
bool btnNextState = false;
bool btnPrevState = false;
bool lastBtnNextState = false;
bool lastBtnPrevState = false;
const unsigned long DEBOUNCE_MS = 50;

// Current day being displayed (0 = today, 1 = tomorrow, ... 7 = day 7)
int currentDay = 0;
const int MAX_DAYS = 8; // 0-7 (today + 7 future days)

// Weather data structure
struct WeatherData {
  String date;              // Date
  String condition;         // Weather condition
  int tempHigh;            // High temperature
  int tempLow;             // Low temperature
  int humidity;            // Humidity %
  int rainChance;          // Rain chance %
};

// 7-day weather forecast (Today + 7 future days)
WeatherData forecast[8];

bool displayFound = false;
bool weatherFetched = false;
unsigned long lastWeatherUpdate = 0;
const unsigned long WEATHER_UPDATE_INTERVAL = 1800000; // 30 minutes

void setup() {
  Serial.begin(115200);
  delay(50);
  Serial.println("7-Day Weather Forecast Display");

  // Initialize I2C for OLED (SDA=21, SCL=22)
  Wire.begin(21, 22);

  // Initialize OLED display
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found at 0x3C");
    displayFound = false;
  } else {
    displayFound = true;
    Serial.println("OLED initialized successfully");
    
    // Show connecting message
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 20);
    display.println("Connecting WiFi...");
    display.display();
  }

  // Connect to WiFi
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.println("WiFi connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    
    if (displayFound) {
      display.clearDisplay();
      display.setCursor(0, 20);
      display.println("WiFi Connected!");
      display.println("Fetching weather...");
      display.display();
    }
    
    // Fetch weather data
    fetchWeatherData();
  } else {
    Serial.println();
    Serial.println("WiFi connection failed!");
    
    if (displayFound) {
      display.clearDisplay();
      display.setCursor(0, 20);
      display.println("WiFi Failed!");
      display.println("Check credentials");
      display.display();
    }
  }

  // Setup buttons (active HIGH - press = HIGH)
  pinMode(BTN_NEXT, INPUT);
  pinMode(BTN_PREV, INPUT);
  
  lastReadingNext = digitalRead(BTN_NEXT);
  lastReadingPrev = digitalRead(BTN_PREV);

  // Display initial weather (today)
  if (weatherFetched) {
    displayWeather();
  }
  
  Serial.println("System ready!");
  Serial.println("Button 1 (Pin 32): Next day");
  Serial.println("Button 2 (Pin 25): Previous day");
}

void loop() {
  unsigned long now = millis();
  
  // Update weather data periodically
  if (weatherFetched && (now - lastWeatherUpdate > WEATHER_UPDATE_INTERVAL)) {
    Serial.println("Updating weather data...");
    fetchWeatherData();
    if (displayFound) {
      displayWeather();
    }
  }
  
  // Read and debounce Button 1 (Next)
  int readingNext = digitalRead(BTN_NEXT);
  if (readingNext != lastReadingNext) {
    lastDebounceNext = now;
  }
  if ((now - lastDebounceNext) > DEBOUNCE_MS) {
    btnNextState = (readingNext == HIGH);
  }
  lastReadingNext = readingNext;

  // Read and debounce Button 2 (Previous)
  int readingPrev = digitalRead(BTN_PREV);
  if (readingPrev != lastReadingPrev) {
    lastDebouncePrev = now;
  }
  if ((now - lastDebouncePrev) > DEBOUNCE_MS) {
    btnPrevState = (readingPrev == HIGH);
  }
  lastReadingPrev = readingPrev;

  // Button 1 pressed - go to next day
  if (btnNextState && !lastBtnNextState) {
    if (currentDay < MAX_DAYS - 1) {
      currentDay++;
      Serial.print("Next day: ");
      Serial.println(forecast[currentDay].date);
      displayWeather();
    } else {
      Serial.println("Already at last day (Day 7)");
    }
  }

  // Button 2 pressed - go to previous day
  if (btnPrevState && !lastBtnPrevState) {
    if (currentDay > 0) {
      currentDay--;
      Serial.print("Previous day: ");
      Serial.println(forecast[currentDay].date);
      displayWeather();
    } else {
      Serial.println("Already at today");
    }
  }

  // Store last button states
  lastBtnNextState = btnNextState;
  lastBtnPrevState = btnPrevState;
}

void displayWeather() {
  if (!displayFound) {
    Serial.println("Display not available");
    return;
  }

  WeatherData* weather = &forecast[currentDay];

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  
  // Title - Date
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(weather->date);
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

  // Weather condition (large text)
  display.setTextSize(2);
  display.setCursor(0, 14);
  display.println(weather->condition);

  // Temperature
  display.setTextSize(1);
  display.setCursor(0, 32);
  display.print("Temp: ");
  display.print(weather->tempHigh);
  display.print("/");
  display.print(weather->tempLow);
  display.println(" C");

  // Humidity
  display.setCursor(0, 42);
  display.print("Humidity: ");
  display.print(weather->humidity);
  display.println("%");

  // Rain chance
  display.setCursor(0, 52);
  display.print("Rain: ");
  display.print(weather->rainChance);
  display.println("%");

  display.display();

  // Print to Serial Monitor
  Serial.println("====================");
  Serial.print("日期: ");
  Serial.println(weather->date);
  Serial.print("天氣: ");
  Serial.println(weather->condition);
  Serial.print("溫度: ");
  Serial.print(weather->tempHigh);
  Serial.print("°C / ");
  Serial.print(weather->tempLow);
  Serial.println("°C");
  Serial.print("濕度: ");
  Serial.print(weather->humidity);
  Serial.println("%");
  Serial.print("降雨機率: ");
  Serial.print(weather->rainChance);
  Serial.println("%");
  Serial.println("====================");
}

void fetchWeatherData() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected!");
    return;
  }

  HTTPClient http;
  
  // Open-Meteo 7-day forecast API (free, no key needed!)
  String url = "http://api.open-meteo.com/v1/forecast?latitude=";
  url += latitude;
  url += "&longitude=";
  url += longitude;
  url += "&hourly=temperature_2m,rain,relative_humidity_2m";
  url += "&forecast_days=7";

  Serial.println("Fetching weather from Open-Meteo...");
  Serial.println(url);
  
  http.begin(url);
  int httpCode = http.GET();

  if (httpCode == 200) {
    String payload = http.getString();
    Serial.println("Weather data received!");
    
    // Parse JSON
    DynamicJsonDocument doc(30000);
    DeserializationError error = deserializeJson(doc, payload);
    
    if (error) {
      Serial.print("JSON parse error: ");
      Serial.println(error.c_str());
      http.end();
      return;
    }

    // Get hourly arrays
    JsonArray times = doc["hourly"]["time"];
    JsonArray temps = doc["hourly"]["temperature_2m"];
    JsonArray rains = doc["hourly"]["rain"];
    JsonArray humidities = doc["hourly"]["relative_humidity_2m"];
    
    // Process data day by day (24 hours per day)
    for (int day = 0; day < 8 && day < 7; day++) {
      int startHour = day * 24;
      int endHour = startHour + 24;
      
      if (startHour >= times.size()) break;
      
      // Calculate daily statistics
      float tempSum = 0;
      float tempMax = -999;
      float tempMin = 999;
      float rainSum = 0;
      float humiditySum = 0;
      int validHours = 0;
      
      for (int h = startHour; h < endHour && h < times.size(); h++) {
        float temp = temps[h];
        float rain = rains[h];
        float humidity = humidities[h];
        
        if (temp > tempMax) tempMax = temp;
        if (temp < tempMin) tempMin = temp;
        tempSum += temp;
        rainSum += rain;
        humiditySum += humidity;
        validHours++;
      }
      
      // Extract date from first hour of the day
      String timeStr = times[startHour].as<String>();
      String dateStr = timeStr.substring(5, 10); // "MM-DD"
      dateStr.replace("-", "/");
      
      // Add day label
      if (day == 0) dateStr += " Today";
      else dateStr += " Day+" + String(day);
      
      // Determine weather condition based on rain
      String condition = "Clear";
      if (rainSum > 10) condition = "Heavy Rain";
      else if (rainSum > 2) condition = "Rain";
      else if (rainSum > 0.5) condition = "Light Rain";
      else if (humiditySum / validHours > 80) condition = "Cloudy";
      else if (humiditySum / validHours > 60) condition = "Partly Cloudy";
      else condition = "Sunny";
      
      // Calculate rain chance (simplified based on rain amount)
      int rainChance = 0;
      if (rainSum > 0) {
        rainChance = min(100, (int)(rainSum * 20 + 20));
      }
      
      // Store forecast data
      forecast[day].date = dateStr;
      forecast[day].condition = condition;
      forecast[day].tempHigh = (int)(tempMax + 0.5);
      forecast[day].tempLow = (int)(tempMin + 0.5);
      forecast[day].humidity = (int)(humiditySum / validHours + 0.5);
      forecast[day].rainChance = rainChance;
      
      Serial.print("Day ");
      Serial.print(day);
      Serial.print(": ");
      Serial.print(dateStr);
      Serial.print(" - ");
      Serial.print(condition);
      Serial.print(" ");
      Serial.print((int)tempMin);
      Serial.print("/");
      Serial.print((int)tempMax);
      Serial.println("C");
    }
    
    weatherFetched = true;
    lastWeatherUpdate = millis();
    Serial.println("Weather data parsed successfully!");
    
  } else {
    Serial.print("HTTP error: ");
    Serial.println(httpCode);
  }
  
  http.end();
}

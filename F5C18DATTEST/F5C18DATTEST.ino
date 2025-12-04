#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Track whether OLED was initialized successfully
bool displayFound = false;

// Button pins (left to right): 32, 25, 12, 13
const int buttonPins[] = {32, 25, 12, 13};
const char* buttonNames[] = {"BTN1", "BTN2", "BTN3", "BTN4"};
const int BUTTON_COUNT = 4;

// RGB LED pins
const int RGB_R = 16;
const int RGB_G = 17;
const int RGB_B = 5;

// Game colors mapping to buttons (0=blue, 1=white, 2=yellow, 3=red)
// Button order: pin 32, 25, 12, 13 -> Blue, White, Yellow, Red
const char* colorNames[] = {"BLUE", "WHITE", "YELLOW", "RED"};

// Debounce
unsigned long lastDebounceTime[BUTTON_COUNT];
int lastReading[BUTTON_COUNT];
bool buttonState[BUTTON_COUNT];
bool lastButtonState[BUTTON_COUNT];
const unsigned long DEBOUNCE_MS = 50;

// If your buttons connect to GND when pressed, use INPUT_PULLUP and activeLow = true
const bool activeLow = false;

// Game state
enum GameState { WAITING_START, SHOWING_COLOR, WAITING_PRESS, SHOW_RESULT, GAME_OVER };
GameState gameState = WAITING_START;
int currentRound = 0;
int score = 0;
int targetColor = 0;
unsigned long colorShowTime = 0;
unsigned long reactionTime = 0;
const int TOTAL_ROUNDS = 10;
const unsigned long RESULT_DISPLAY_TIME = 1500; // ms
unsigned long resultShowTime = 0;
bool correctPress = false;

void setup() {
	Serial.begin(115200);
	delay(50);
	Serial.println("Reaction Time Game Starting...");

	// Start I2C on SDA=21, SCL=22
	Wire.begin(21, 22);

	// Initialize display
	if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
		Serial.println("OLED not found at 0x3C -- continuing without display.");
		displayFound = false;
	} else {
		displayFound = true;
		display.clearDisplay();
		display.setTextSize(1);
		display.setTextColor(SSD1306_WHITE);
		display.setCursor(0, 10);
		display.println("Reaction Game!");
		display.println();
		display.println("Blue-White-Yellow-Red");
		display.println();
		display.println("Press any button");
		display.println("to start");
		display.display();
	}

  // Setup buttons
  for (int i = 0; i < BUTTON_COUNT; ++i) {
    if (activeLow) pinMode(buttonPins[i], INPUT_PULLUP);
    else pinMode(buttonPins[i], INPUT);
    lastReading[i] = digitalRead(buttonPins[i]);
    buttonState[i] = activeLow ? (lastReading[i] == LOW) : (lastReading[i] == HIGH);
    lastButtonState[i] = buttonState[i];
    lastDebounceTime[i] = millis();
  }

  // Setup RGB LED
  pinMode(RGB_R, OUTPUT);
  pinMode(RGB_G, OUTPUT);
  pinMode(RGB_B, OUTPUT);
  setRGBColor(-1); // Turn off LED

  randomSeed(analogRead(0));
}

void loop() {
	unsigned long now = millis();

	// Read buttons with debounce
	for (int i = 0; i < BUTTON_COUNT; ++i) {
		int reading = digitalRead(buttonPins[i]);

		if (reading != lastReading[i]) {
			lastDebounceTime[i] = now;
		}

		if ((now - lastDebounceTime[i]) > DEBOUNCE_MS) {
			bool current = activeLow ? (reading == LOW) : (reading == HIGH);
			buttonState[i] = current;
		}

		lastReading[i] = reading;
	}

	// Game state machine
	switch (gameState) {
		case WAITING_START:
			// Wait for any button press to start
			for (int i = 0; i < BUTTON_COUNT; ++i) {
				if (buttonState[i] && !lastButtonState[i]) { // Button just pressed
					Serial.println("Game started!");
					currentRound = 1;
					score = 0;
					startNewRound();
					gameState = SHOWING_COLOR;
				}
			}
			break;

		case SHOWING_COLOR:
			// Wait a moment, then allow button press
			if (now - colorShowTime > 500) { // 500ms delay before accepting input
				gameState = WAITING_PRESS;
				Serial.print("Round ");
				Serial.print(currentRound);
				Serial.print("/");
				Serial.print(TOTAL_ROUNDS);
				Serial.print(" - Press ");
				Serial.println(colorNames[targetColor]);
			}
			break;

		case WAITING_PRESS:
			// Wait for button press
			for (int i = 0; i < BUTTON_COUNT; ++i) {
				if (buttonState[i] && !lastButtonState[i]) { // Button just pressed
					reactionTime = now - (colorShowTime + 500);
					correctPress = (i == targetColor);
					
					if (correctPress) {
						score++;
						Serial.print("Correct! Reaction time: ");
						Serial.print(reactionTime);
						Serial.println(" ms");
					} else {
						Serial.print("Wrong! Pressed ");
						Serial.print(colorNames[i]);
						Serial.print(" instead of ");
						Serial.println(colorNames[targetColor]);
					}
					
					gameState = SHOW_RESULT;
					resultShowTime = now;
					updateDisplay();
				}
			}
			break;

		case SHOW_RESULT:
			// Show result for a moment
			if (now - resultShowTime > RESULT_DISPLAY_TIME) {
				currentRound++;
				if (currentRound > TOTAL_ROUNDS) {
					gameState = GAME_OVER;
					Serial.print("Game Over! Final Score: ");
					Serial.print(score);
					Serial.print("/");
					Serial.println(TOTAL_ROUNDS);
					updateDisplay();
				} else {
					startNewRound();
					gameState = SHOWING_COLOR;
				}
			}
			break;

		case GAME_OVER:
			// Wait for button press to restart
			for (int i = 0; i < BUTTON_COUNT; ++i) {
				if (buttonState[i] && !lastButtonState[i]) { // Button just pressed
					Serial.println("Restarting game...");
					currentRound = 1;
					score = 0;
					startNewRound();
					gameState = SHOWING_COLOR;
				}
			}
			break;
	}

	// Store last button states
	for (int i = 0; i < BUTTON_COUNT; ++i) {
		lastButtonState[i] = buttonState[i];
	}
}

void startNewRound() {
	targetColor = random(0, 4); // Random color 0-3
	setRGBColor(targetColor);
	colorShowTime = millis();
	updateDisplay();
}

void updateDisplay() {
	if (!displayFound) return;

	display.clearDisplay();
	display.setTextSize(1);
	display.setTextColor(SSD1306_WHITE);
	
	if (gameState == GAME_OVER) {
		// Game over screen
		display.setCursor(0, 10);
		display.setTextSize(2);
		display.println("GAME OVER");
		display.setTextSize(1);
		display.println();
		display.print("Final Score: ");
		display.print(score);
		display.print("/");
		display.println(TOTAL_ROUNDS);
		display.println();
		display.println("Press any button");
		display.println("to play again");
	} else if (gameState == SHOW_RESULT) {
		// Show result
		display.setCursor(0, 5);
		display.print("Round: ");
		display.print(currentRound);
		display.print("/");
		display.println(TOTAL_ROUNDS);
		display.print("Score: ");
		display.println(score);
		display.println();
		
		if (correctPress) {
			display.setTextSize(2);
			display.println("CORRECT!");
			display.setTextSize(1);
			display.println();
			display.print("Time: ");
			display.print(reactionTime);
			display.println(" ms");
		} else {
			display.setTextSize(2);
			display.println("WRONG!");
		}
	} else {
		// Show current round info
		display.setCursor(0, 10);
		display.print("Round: ");
		display.print(currentRound);
		display.print("/");
		display.println(TOTAL_ROUNDS);
		display.print("Score: ");
		display.println(score);
		display.println();
		display.setTextSize(2);
		display.println(colorNames[targetColor]);
		display.setTextSize(1);
		display.println();
		display.println("Press button!");
	}
	
	display.display();
}

void setRGBColor(int color) {
	// Common cathode RGB LED: HIGH = on, LOW = off
	// If you have common anode, invert the logic (HIGH = off, LOW = on)
	switch (color) {
		case -1: // OFF
			digitalWrite(RGB_R, LOW);
			digitalWrite(RGB_G, LOW);
			digitalWrite(RGB_B, LOW);
			break;
		case 0: // BLUE
			digitalWrite(RGB_R, LOW);
			digitalWrite(RGB_G, LOW);
			digitalWrite(RGB_B, HIGH);
			break;
		case 1: // WHITE
			digitalWrite(RGB_R, HIGH);
			digitalWrite(RGB_G, HIGH);
			digitalWrite(RGB_B, HIGH);
			break;
		case 2: // YELLOW
			digitalWrite(RGB_R, HIGH);
			digitalWrite(RGB_G, HIGH);
			digitalWrite(RGB_B, LOW);
			break;
		case 3: // RED
			digitalWrite(RGB_R, HIGH);
			digitalWrite(RGB_G, LOW);
			digitalWrite(RGB_B, LOW);
			break;
	}
}
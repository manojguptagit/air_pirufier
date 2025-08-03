#include <LedControl.h>
#include <PID_v1.h>

// Pin definitions
#define DSM501A_PIN 2          // DSM501A dust sensor pin
#define FAN_PWM_PIN 9          // PWM pin for fan control
#define LDR_PIN A0             // LDR for ambient light sensing
#define BRIGHTNESS_BTN_PIN 3   // Button for display brightness control
#define FAN_BTN_PIN 4          // Button for fan control
#define DEBOUNCE_DELAY 50      // Button debounce delay

// MAX7219 display configuration
#define DIN_PIN 11
#define CLK_PIN 13
#define CS_PIN 10
#define NUM_DEVICES 4

// Create objects
LedControl lc = LedControl(DIN_PIN, CLK_PIN, CS_PIN, NUM_DEVICES);

// PID variables
double Setpoint, Input, Output;
double Kp = 2.0, Ki = 0.5, Kd = 0.1;
PID myPID(&Input, &Output, &Setpoint, Kp, Ki, Kd, DIRECT);

// Global variables
unsigned long lowpulseoccupancy = 0;
unsigned long lastmillis = 0;
float ratio = 0;
float concentration = 0;
int aqi = 0;
int fanSpeed = 0;
int displayBrightness = 8;
int fanMode = 0; // 0=auto, 1=low, 2=high
int brightnessMode = 0; // 0=auto, 1=off, 2=low, 3=high
bool lastBrightnessBtnState = HIGH;
bool lastFanBtnState = HIGH;
unsigned long lastBrightnessBtnTime = 0;
unsigned long lastFanBtnTime = 0;
unsigned long lastDisplayUpdate = 0;
unsigned long lastFanAnimation = 0;
unsigned long lastAqiAnimation = 0;
int fanAnimationFrame = 0;
int aqiAnimationFrame = 0;
bool startupComplete = false;
int scrollPosition = 0;
unsigned long lastScrollTime = 0;

// Mode display variables
bool showModeDisplay = false;
unsigned long modeDisplayStartTime = 0;
int currentModeDisplay = 0; // 0=none, 1=brightness, 2=fan

// Display brightness levels
int brightnessLevels[] = {0, 2, 8, 15};

// Character definitions for scrolling text
byte charH[] = {0x81, 0x81, 0xFF, 0x81, 0x81};
byte charI[] = {0x00, 0x81, 0xFF, 0x81, 0x00};
byte charM[] = {0xFF, 0x40, 0x20, 0x40, 0xFF};
byte charA[] = {0x7E, 0x11, 0x11, 0x11, 0x7E};
byte charN[] = {0xFF, 0x40, 0x20, 0x10, 0xFF};
byte charO[] = {0x7E, 0x81, 0x81, 0x81, 0x7E};
byte charJ[] = {0x00, 0x81, 0x81, 0x7F, 0x01};

// Fan animation frames
byte fanFrames[][8] = {
  {0x00, 0x00, 0x18, 0x3C, 0x3C, 0x18, 0x00, 0x00},
  {0x00, 0x18, 0x3C, 0x7E, 0x7E, 0x3C, 0x18, 0x00},
  {0x18, 0x3C, 0x7E, 0xFF, 0xFF, 0x7E, 0x3C, 0x18}
};

// AQI animation frames
byte aqiFrames[][8] = {
  {0x00, 0x00, 0x00, 0x18, 0x18, 0x00, 0x00, 0x00},
  {0x00, 0x00, 0x18, 0x3C, 0x3C, 0x18, 0x00, 0x00},
  {0x00, 0x18, 0x3C, 0x7E, 0x7E, 0x3C, 0x18, 0x00},
  {0x18, 0x3C, 0x7E, 0xFF, 0xFF, 0x7E, 0x3C, 0x18}
};

void setup() {
  // Initialize pins
  pinMode(DSM501A_PIN, INPUT);
  pinMode(FAN_PWM_PIN, OUTPUT);
  pinMode(LDR_PIN, INPUT);
  pinMode(BRIGHTNESS_BTN_PIN, INPUT_PULLUP);
  pinMode(FAN_BTN_PIN, INPUT_PULLUP);
  
  // Initialize serial communication
  Serial.begin(9600);
  
  // Initialize MAX7219 displays
  for (int i = 0; i < NUM_DEVICES; i++) {
    lc.shutdown(i, false);
    lc.setIntensity(i, displayBrightness);
    lc.clearDisplay(i);
  }
  
  // Initialize PID
  Setpoint = 50; // Target AQI
  myPID.SetMode(AUTOMATIC);
  myPID.SetOutputLimits(0, 255);
  
  // Startup animation
  startupAnimation();
}

void loop() {
  // Read dust sensor
  readDustSensor();
  
  // Calculate AQI
  calculateAQI();
  
  // Handle button inputs
  handleButtons();
  
  // Control fan based on mode
  controlFan();
  
  // Update display
  updateDisplay();
  
  // Handle startup scrolling message
  if (!startupComplete) {
    handleStartupMessage();
  }
  
  delay(100);
}

void readDustSensor() {
  unsigned long duration = pulseIn(DSM501A_PIN, LOW);
  lowpulseoccupancy += duration;
  
  if ((millis() - lastmillis) >= 30000) {
    ratio = lowpulseoccupancy / (30000.0 * 10.0);
    concentration = 1.1 * pow(ratio, 3) - 3.8 * pow(ratio, 2) + 520 * ratio + 0.62;
    lowpulseoccupancy = 0;
    lastmillis = millis();
  }
}

void calculateAQI() {
  // Convert concentration to AQI (simplified calculation)
  if (concentration <= 12.0) {
    aqi = map(concentration, 0, 12.0, 0, 50);
  } else if (concentration <= 35.4) {
    aqi = map(concentration, 12.1, 35.4, 51, 100);
  } else if (concentration <= 55.4) {
    aqi = map(concentration, 35.5, 55.4, 101, 150);
  } else if (concentration <= 150.4) {
    aqi = map(concentration, 55.5, 150.4, 151, 200);
  } else if (concentration <= 250.4) {
    aqi = map(concentration, 150.5, 250.4, 201, 300);
  } else {
    aqi = map(concentration, 250.5, 500.4, 301, 500);
  }
  aqi = constrain(aqi, 0, 500);
}

void handleButtons() {
  // Brightness button
  bool currentBrightnessBtnState = digitalRead(BRIGHTNESS_BTN_PIN);
  if (currentBrightnessBtnState == LOW && lastBrightnessBtnState == HIGH && 
      (millis() - lastBrightnessBtnTime) > DEBOUNCE_DELAY) {
    brightnessMode = (brightnessMode + 1) % 4;
    updateDisplayBrightness();
    showModeDisplay = true;
    currentModeDisplay = 1; // Brightness mode
    modeDisplayStartTime = millis();
    lastBrightnessBtnTime = millis();
  }
  lastBrightnessBtnState = currentBrightnessBtnState;
  
  // Fan button
  bool currentFanBtnState = digitalRead(FAN_BTN_PIN);
  if (currentFanBtnState == LOW && lastFanBtnState == HIGH && 
      (millis() - lastFanBtnTime) > DEBOUNCE_DELAY) {
    fanMode = (fanMode + 1) % 3;
    showModeDisplay = true;
    currentModeDisplay = 2; // Fan mode
    modeDisplayStartTime = millis();
    lastFanBtnTime = millis();
  }
  lastFanBtnState = currentFanBtnState;
}

void updateDisplayBrightness() {
  if (brightnessMode == 0) { // Auto mode
    int lightLevel = analogRead(LDR_PIN);
    if (lightLevel < 200) {
      displayBrightness = 2; // Low brightness in dark
    } else if (lightLevel < 400) {
      displayBrightness = 8; // Medium brightness
    } else {
      displayBrightness = 15; // High brightness in bright light
    }
  } else {
    displayBrightness = brightnessLevels[brightnessMode];
  }
  
  for (int i = 0; i < NUM_DEVICES; i++) {
    lc.setIntensity(i, displayBrightness);
  }
}

void controlFan() {
  if (fanMode == 0) { // Auto mode with PID
    Input = aqi;
    myPID.Compute();
    fanSpeed = Output;
  } else if (fanMode == 1) { // Low mode
    fanSpeed = 85; // ~33% speed
  } else { // High mode
    fanSpeed = 255; // 100% speed
  }
  
  analogWrite(FAN_PWM_PIN, fanSpeed);
}

void updateDisplay() {
  if (millis() - lastDisplayUpdate < 500) return; // Update every 500ms
  lastDisplayUpdate = millis();
  
  // Check if mode display should be shown
  if (showModeDisplay && (millis() - modeDisplayStartTime) < 2000) {
    displayModeInfo();
    return;
  } else if (showModeDisplay && (millis() - modeDisplayStartTime) >= 2000) {
    showModeDisplay = false;
    currentModeDisplay = 0;
  }
  
  // Clear displays
  for (int i = 0; i < NUM_DEVICES; i++) {
    lc.clearDisplay(i);
  }
  
  // Display AQI on first two displays
  displayNumber(0, aqi, "AQI");
  
  // Display fan speed on last two displays
  int fanSpeedPercent = map(fanSpeed, 0, 255, 0, 100);
  displayNumber(2, fanSpeedPercent, "FAN");
  
  // Animate fan icon
  if (millis() - lastFanAnimation > 200) {
    animateFan();
    lastFanAnimation = millis();
  }
  
  // Animate AQI icon
  if (millis() - lastAqiAnimation > 300) {
    animateAQI();
    lastAqiAnimation = millis();
  }
}

void displayNumber(int startDevice, int number, String label) {
  // Display label
  if (label == "AQI") {
    lc.setRow(startDevice, 0, 0x7E); // A
    lc.setRow(startDevice, 1, 0x11);
    lc.setRow(startDevice, 2, 0x11);
    lc.setRow(startDevice, 3, 0x7E);
  } else if (label == "FAN") {
    lc.setRow(startDevice, 0, 0x7F); // F
    lc.setRow(startDevice, 1, 0x09);
    lc.setRow(startDevice, 2, 0x09);
    lc.setRow(startDevice, 3, 0x01);
  }
  
  // Display number
  int hundreds = number / 100;
  int tens = (number % 100) / 10;
  int ones = number % 10;
  
  if (hundreds > 0) {
    displayDigit(startDevice + 1, 0, hundreds);
    displayDigit(startDevice + 1, 4, tens);
  } else {
    displayDigit(startDevice + 1, 2, tens);
    displayDigit(startDevice + 1, 6, ones);
  }
}

void displayDigit(int device, int position, int digit) {
  byte digitPatterns[10][8] = {
    {0x3C, 0x42, 0x42, 0x42, 0x42, 0x42, 0x3C, 0x00}, // 0
    {0x10, 0x30, 0x10, 0x10, 0x10, 0x10, 0x38, 0x00}, // 1
    {0x3C, 0x02, 0x02, 0x3C, 0x40, 0x40, 0x3C, 0x00}, // 2
    {0x3C, 0x02, 0x02, 0x3C, 0x02, 0x02, 0x3C, 0x00}, // 3
    {0x08, 0x18, 0x28, 0x48, 0x7C, 0x08, 0x08, 0x00}, // 4
    {0x3C, 0x40, 0x40, 0x3C, 0x02, 0x02, 0x3C, 0x00}, // 5
    {0x3C, 0x40, 0x40, 0x3C, 0x42, 0x42, 0x3C, 0x00}, // 6
    {0x3C, 0x02, 0x04, 0x08, 0x10, 0x10, 0x10, 0x00}, // 7
    {0x3C, 0x42, 0x42, 0x3C, 0x42, 0x42, 0x3C, 0x00}, // 8
    {0x3C, 0x42, 0x42, 0x3C, 0x02, 0x02, 0x3C, 0x00}  // 9
  };
  
  for (int i = 0; i < 8; i++) {
    lc.setRow(device, i, digitPatterns[digit][i] << position);
  }
}

void animateFan() {
  // Display fan animation on the last display
  for (int i = 0; i < 8; i++) {
    lc.setRow(3, i, fanFrames[fanAnimationFrame][i]);
  }
  fanAnimationFrame = (fanAnimationFrame + 1) % 3;
}

void animateAQI() {
  // Display AQI animation on the first display
  for (int i = 0; i < 8; i++) {
    lc.setRow(0, i, aqiFrames[aqiAnimationFrame][i]);
  }
  aqiAnimationFrame = (aqiAnimationFrame + 1) % 4;
}

void startupAnimation() {
  // Power-up animation
  for (int i = 0; i < NUM_DEVICES; i++) {
    for (int row = 0; row < 8; row++) {
      lc.setRow(i, row, 0xFF);
      delay(50);
    }
  }
  
  delay(500);
  
  for (int i = 0; i < NUM_DEVICES; i++) {
    lc.clearDisplay(i);
  }
  
  delay(500);
}

void handleStartupMessage() {
  if (millis() - lastScrollTime < 200) return; // Scroll speed
  lastScrollTime = millis();
  
  // Clear displays
  for (int i = 0; i < NUM_DEVICES; i++) {
    lc.clearDisplay(i);
  }
  
  // Display "Hi Manoj" scrolling message
  String message = "Hi Manoj";
  int messageLength = message.length();
  
  if (scrollPosition < messageLength * 6) {
    displayScrollingText(message, scrollPosition);
    scrollPosition++;
  } else {
    startupComplete = true;
    scrollPosition = 0;
  }
}

void displayScrollingText(String text, int position) {
  for (int i = 0; i < NUM_DEVICES; i++) {
    for (int row = 0; row < 8; row++) {
      byte pattern = 0;
      for (int col = 0; col < 8; col++) {
        int charPos = (position + col) / 6;
        int pixelPos = (position + col) % 6;
        
        if (charPos < text.length()) {
          char c = text.charAt(charPos);
          pattern |= getCharPixel(c, pixelPos, row) << (7 - col);
        }
      }
      lc.setRow(i, row, pattern);
    }
  }
}

byte getCharPixel(char c, int pixel, int row) {
  // Simplified character patterns for scrolling text
  switch (c) {
    case 'H': return (row == 0 || row == 7) ? 1 : (pixel == 0 || pixel == 5) ? 1 : 0;
    case 'i': return (row == 0) ? 0 : (row == 1) ? 1 : (pixel == 2) ? 1 : 0;
    case 'M': return (row == 0 || row == 7) ? 1 : (pixel == 0 || pixel == 5) ? 1 : 0;
    case 'a': return (row == 3 || row == 7) ? 1 : (pixel == 0 || pixel == 5) ? 1 : 0;
    case 'n': return (row == 7) ? 1 : (pixel == 0 || pixel == 5) ? 1 : 0;
    case 'o': return (row == 0 || row == 7) ? 1 : (pixel == 0 || pixel == 5) ? 1 : 0;
    case 'j': return (row == 0) ? 0 : (row == 7) ? 1 : (pixel == 2) ? 1 : 0;
    default: return 0;
  }
}

void displayModeInfo() {
  // Clear displays
  for (int i = 0; i < NUM_DEVICES; i++) {
    lc.clearDisplay(i);
  }
  
  if (currentModeDisplay == 1) { // Brightness mode
    // Display "BRIGHT" on first two displays
    displayText(0, "BRIGHT");
    
    // Display mode on last two displays
    String modeText = "";
    switch (brightnessMode) {
      case 0: modeText = "AUTO"; break;
      case 1: modeText = "OFF"; break;
      case 2: modeText = "LOW"; break;
      case 3: modeText = "HIGH"; break;
    }
    displayText(2, modeText);
    
  } else if (currentModeDisplay == 2) { // Fan mode
    // Display "FAN" on first two displays
    displayText(0, "FAN");
    
    // Display mode on last two displays
    String modeText = "";
    switch (fanMode) {
      case 0: modeText = "AUTO"; break;
      case 1: modeText = "LOW"; break;
      case 2: modeText = "HIGH"; break;
    }
    displayText(2, modeText);
  }
}

void displayText(int startDevice, String text) {
  // Simple text display for mode information
  if (text == "BRIGHT") {
    // Display "BR" on first display
    lc.setRow(startDevice, 0, 0x7F); // B
    lc.setRow(startDevice, 1, 0x40);
    lc.setRow(startDevice, 2, 0x40);
    lc.setRow(startDevice, 3, 0x7F);
    lc.setRow(startDevice, 4, 0x41);
    lc.setRow(startDevice, 5, 0x41);
    lc.setRow(startDevice, 6, 0x7F);
    
    // Display "IT" on second display
    lc.setRow(startDevice + 1, 0, 0x00); // I
    lc.setRow(startDevice + 1, 1, 0x41);
    lc.setRow(startDevice + 1, 2, 0x7F);
    lc.setRow(startDevice + 1, 3, 0x41);
    lc.setRow(startDevice + 1, 4, 0x00);
    lc.setRow(startDevice + 1, 5, 0x7F); // T
    lc.setRow(startDevice + 1, 6, 0x08);
    lc.setRow(startDevice + 1, 7, 0x08);
    
  } else if (text == "FAN") {
    // Display "FAN" on first two displays
    lc.setRow(startDevice, 0, 0x7F); // F
    lc.setRow(startDevice, 1, 0x09);
    lc.setRow(startDevice, 2, 0x09);
    lc.setRow(startDevice, 3, 0x01);
    lc.setRow(startDevice, 4, 0x7E); // A
    lc.setRow(startDevice, 5, 0x11);
    lc.setRow(startDevice, 6, 0x11);
    lc.setRow(startDevice, 7, 0x7E);
    
    lc.setRow(startDevice + 1, 0, 0x7E); // N
    lc.setRow(startDevice + 1, 1, 0x40);
    lc.setRow(startDevice + 1, 2, 0x20);
    lc.setRow(startDevice + 1, 3, 0x10);
    lc.setRow(startDevice + 1, 4, 0x7E);
    
  } else if (text == "AUTO") {
    // Display "AUTO" on last two displays
    lc.setRow(startDevice, 0, 0x7E); // A
    lc.setRow(startDevice, 1, 0x11);
    lc.setRow(startDevice, 2, 0x11);
    lc.setRow(startDevice, 3, 0x7E);
    lc.setRow(startDevice, 4, 0x7E); // U
    lc.setRow(startDevice, 5, 0x40);
    lc.setRow(startDevice, 6, 0x40);
    lc.setRow(startDevice, 7, 0x7E);
    
    lc.setRow(startDevice + 1, 0, 0x7F); // T
    lc.setRow(startDevice + 1, 1, 0x08);
    lc.setRow(startDevice + 1, 2, 0x08);
    lc.setRow(startDevice + 1, 3, 0x08);
    lc.setRow(startDevice + 1, 4, 0x7E); // O
    lc.setRow(startDevice + 1, 5, 0x41);
    lc.setRow(startDevice + 1, 6, 0x41);
    lc.setRow(startDevice + 1, 7, 0x7E);
    
  } else if (text == "OFF") {
    // Display "OFF" on last two displays
    lc.setRow(startDevice, 0, 0x7E); // O
    lc.setRow(startDevice, 1, 0x41);
    lc.setRow(startDevice, 2, 0x41);
    lc.setRow(startDevice, 3, 0x7E);
    lc.setRow(startDevice, 4, 0x7F); // F
    lc.setRow(startDevice, 5, 0x09);
    lc.setRow(startDevice, 6, 0x09);
    lc.setRow(startDevice, 7, 0x01);
    
    lc.setRow(startDevice + 1, 0, 0x7F); // F
    lc.setRow(startDevice + 1, 1, 0x09);
    lc.setRow(startDevice + 1, 2, 0x09);
    lc.setRow(startDevice + 1, 3, 0x01);
    
  } else if (text == "LOW") {
    // Display "LOW" on last two displays
    lc.setRow(startDevice, 0, 0x7F); // L
    lc.setRow(startDevice, 1, 0x40);
    lc.setRow(startDevice, 2, 0x40);
    lc.setRow(startDevice, 3, 0x40);
    lc.setRow(startDevice, 4, 0x7E); // O
    lc.setRow(startDevice, 5, 0x41);
    lc.setRow(startDevice, 6, 0x41);
    lc.setRow(startDevice, 7, 0x7E);
    
    lc.setRow(startDevice + 1, 0, 0x7F); // W
    lc.setRow(startDevice + 1, 1, 0x20);
    lc.setRow(startDevice + 1, 2, 0x10);
    lc.setRow(startDevice + 1, 3, 0x20);
    lc.setRow(startDevice + 1, 4, 0x7F);
    
  } else if (text == "HIGH") {
    // Display "HIGH" on last two displays
    lc.setRow(startDevice, 0, 0x7F); // H
    lc.setRow(startDevice, 1, 0x08);
    lc.setRow(startDevice, 2, 0x08);
    lc.setRow(startDevice, 3, 0x7F);
    lc.setRow(startDevice, 4, 0x00); // I
    lc.setRow(startDevice, 5, 0x41);
    lc.setRow(startDevice, 6, 0x7F);
    lc.setRow(startDevice, 7, 0x41);
    
    lc.setRow(startDevice + 1, 0, 0x7F); // G
    lc.setRow(startDevice + 1, 1, 0x41);
    lc.setRow(startDevice + 1, 2, 0x41);
    lc.setRow(startDevice + 1, 3, 0x7F);
    lc.setRow(startDevice + 1, 4, 0x7F); // H
    lc.setRow(startDevice + 1, 5, 0x08);
    lc.setRow(startDevice + 1, 6, 0x08);
    lc.setRow(startDevice + 1, 7, 0x7F);
  }
}

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// --- OLED Display Settings ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define SCREEN_ADDRESS 0x3C 
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

unsigned long lastDisplayTime = 0;
const int displayInterval = 100; 
String currentAction = "Stop";  

// --- I2C Slave Settings ---
#define UNO_I2C_ADDRESS 8 

// --- IR Sensor Pins ---
const int irFarLeft = 15;
const int irLeft = 19;
const int irCenter = 16;
const int irRight = 5;
const int irFarRight = 18;

// --- Front Obstacle Sensor & Buzzer ---
const int trigPinFront = 32;
const int echoPinFront = 33;
const int buzzerPin = 25;
const int OBSTACLE_DISTANCE = 15; 

// --- Conveyor Sensor Settings ---
const int trigPinConveyor = 26;
const int echoPinConveyor = 27;
const int LOAD_COMPLETE_DIST = 15;    // Loading complete if object is 8cm or closer
const int UNLOAD_COMPLETE_DIST = 42; // Unloading complete if object is further than 10cm
const unsigned long MAX_WAIT_TIME = 10000; // 10 second timeout so it doesn't get stuck forever

// --- System Variables ---
int intersectionCount = 0; 
int autoSpeed = 120;            
int sharpTurnSpeed = 150;       
const int LINE_DETECTED = HIGH; 

void setup() {
  Serial.begin(115200);
  Wire.begin(); 

  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
  } else {
    display.clearDisplay(); display.setTextSize(2);      
    display.setTextColor(SSD1306_WHITE); display.setCursor(0, 20);    
    display.println("Starting.."); display.display();
  }
  
  // Initialize IR Pins
  pinMode(irFarLeft, INPUT); pinMode(irLeft, INPUT);
  pinMode(irCenter, INPUT);  pinMode(irRight, INPUT);
  pinMode(irFarRight, INPUT);

  // Initialize Front Sensor & Buzzer
  pinMode(trigPinFront, OUTPUT);
  pinMode(echoPinFront, INPUT);
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW); 

  // Initialize Conveyor Sensor
  pinMode(trigPinConveyor, OUTPUT);
  pinMode(echoPinConveyor, INPUT);

  delay(2000); 
}

void loop() {
  int distanceFront = getDistanceFront();
  
  if (distanceFront > 0 && distanceFront <= OBSTACLE_DISTANCE) {
    stopMotors();
    digitalWrite(buzzerPin, HIGH); 
    currentAction = "OBSTACLE!";
    
    display.clearDisplay();
    display.setTextSize(2); display.setCursor(0, 20); display.println("OBSTACLE!");
    display.setTextSize(1); display.setCursor(0, 45); 
    display.print("Dist: "); display.print(distanceFront); display.println(" cm");
    display.display();
    delay(100); 
  } else {
    digitalWrite(buzzerPin, LOW); 
    followLine(); 
  }
}

// --- Front Ultrasonic Logic ---
int getDistanceFront() {
  digitalWrite(trigPinFront, LOW); delayMicroseconds(2);
  digitalWrite(trigPinFront, HIGH); delayMicroseconds(10);
  digitalWrite(trigPinFront, LOW);
  long duration = pulseIn(echoPinFront, HIGH, 30000); 
  if (duration == 0) return 999; 
  return duration * 0.034 / 2;
}

// --- Conveyor Ultrasonic Logic ---
int getDistanceConveyor() {
  digitalWrite(trigPinConveyor, LOW); delayMicroseconds(2);
  digitalWrite(trigPinConveyor, HIGH); delayMicroseconds(10);
  digitalWrite(trigPinConveyor, LOW);
  long duration = pulseIn(echoPinConveyor, HIGH, 30000); 
  if (duration == 0) return 999; // 999 means "Nothing detected"
  return duration * 0.034 / 2;
}

// --- Line Following Logic ---
void followLine() {
  int ll = digitalRead(irFarLeft);
  int l  = digitalRead(irLeft);
  int c  = digitalRead(irCenter); 
  int r  = digitalRead(irRight);
  int rr = digitalRead(irFarRight);

  if (ll == LINE_DETECTED && l == LINE_DETECTED && c == LINE_DETECTED && r == LINE_DETECTED && rr == LINE_DETECTED) {
    intersectionCount++; 
    
    if (intersectionCount % 2 != 0) {
      executeLoading();   
    } else {
      executeUnloading(); 
    }
    executeUTurn();
  }
  else if (c == LINE_DETECTED) { moveForward(autoSpeed); }
  else if (l == LINE_DETECTED) { turnLeft(autoSpeed); }
  else if (r == LINE_DETECTED) { turnRight(autoSpeed); }
  else if (ll == LINE_DETECTED){ turnLeft(sharpTurnSpeed); }
  else if (rr == LINE_DETECTED){ turnRight(sharpTurnSpeed); }
  else { stopMotors(); }

  updateScreenRealTime(ll, l, c, r, rr);
}

// --- Smart Conveyor Belt Functions ---
void executeLoading() {
  stopMotors();
  currentAction = "LOADING...";
  
  display.clearDisplay(); display.setTextSize(2);
  display.setCursor(0, 20); display.println("LOADING...");
  display.display();

  sendMotorCommand('B', 0); // Start conveyor backward
  
  unsigned long startTime = millis();
  // Keep looping UNTIL object is detected close to the sensor (< 8cm) OR 10 seconds pass
  while(true) {
    int currentDist = getDistanceConveyor();
    
    // Check if loading is complete
    if (currentDist > 0 && currentDist <= LOAD_COMPLETE_DIST) {
      break; // Box arrived! Break out of the loop
    }
    // Check for safety timeout
    if (millis() - startTime > MAX_WAIT_TIME) {
      break; // Took too long, give up and move on
    }
    delay(50); // Small delay to keep sensor readings clean
  }

  sendMotorCommand('H', 0); // Halt conveyor
  delay(500); // Brief pause to settle before U-Turn
}

void executeUnloading() {
  stopMotors();
  currentAction = "UNLOADING!";
  
  display.clearDisplay(); display.setTextSize(2);
  display.setCursor(0, 20); display.println("UNLOADING!");
  display.display();

  sendMotorCommand('C', 0); // Start conveyor forward
  
  unsigned long startTime = millis();
  // Keep looping UNTIL the object is gone (> 10cm) OR 10 seconds pass
  while(true) {
    int currentDist = getDistanceConveyor();
    
    // Check if unloading is complete (object is pushed away)
    if (currentDist > UNLOAD_COMPLETE_DIST || currentDist == 999) {
      break; // Box is gone! Break out of the loop
    }
    // Check for safety timeout
    if (millis() - startTime > MAX_WAIT_TIME) {
      break; // Took too long, give up and move on
    }
    delay(50); 
  }

  sendMotorCommand('H', 0); // Halt conveyor
  delay(500); // Brief pause to settle before U-Turn
}

// --- Real-Time OLED Updater ---
void updateScreenRealTime(int ll, int l, int c, int r, int rr) {
  if (millis() - lastDisplayTime >= displayInterval) {
    display.clearDisplay();
    display.setTextSize(1); display.setCursor(0, 0);
    display.println("Sensors: LL L C R RR");
    display.setCursor(0, 12); display.print("Values :  ");
    display.print(ll); display.print(" "); display.print(l); display.print(" ");
    display.print(c); display.print(" "); display.print(r); display.print("  ");
    display.println(rr);
    
    display.setTextSize(1); display.setCursor(0, 30);
    display.print("Count: "); display.println(intersectionCount);
    
    display.setTextSize(2); display.setCursor(0, 45); 
    display.println(currentAction);
    
    display.display();
    lastDisplayTime = millis(); 
  }
}

// --- Communication to Uno ---
void sendMotorCommand(char command, int speed) {
  Wire.beginTransmission(UNO_I2C_ADDRESS);
  Wire.write(command);
  Wire.write((byte)speed); 
  Wire.endTransmission();
}

// --- Drive Motor Functions ---
void moveForward(int speed) { currentAction = "Forward"; sendMotorCommand('F', speed); }
void turnLeft(int speed) { currentAction = "Left Turn"; sendMotorCommand('L', speed); }
void turnRight(int speed) { currentAction = "Right Turn"; sendMotorCommand('R', speed); }
void stopMotors() { currentAction = "Stop"; sendMotorCommand('S', 0); }

// --- U-Turn Logic ---
void executeUTurn() {
  display.clearDisplay(); display.setTextSize(2);
  display.setCursor(0, 20); display.println("U-TURN!");
  display.display();

  stopMotors(); delay(500); 
  turnRight(sharpTurnSpeed); 
  delay(800); 

  while (digitalRead(irCenter) != LINE_DETECTED) {}

  stopMotors(); delay(200);
  lastDisplayTime = millis(); 
}
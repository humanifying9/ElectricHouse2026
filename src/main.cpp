#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Stepper.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- Pin Configurations ---
const int BUTTON_PIN = 17; // Your exact button pin

// --- Stepper Configuration ---
const int stepsPerRev = 2048; 
Stepper myStepper(stepsPerRev, 4, 6, 5, 7); 

unsigned long previousStepperMillis = 0;
const long stepperInterval = 10000; // 10 seconds
bool clockwise = true;

// --- Game States ---
enum GameState { START_SCREEN, PLAYING, GAME_OVER };
GameState currentState = START_SCREEN;

// --- Game Variables ---
const int GROUND_Y = 55;
int score = 0;

// Dino variables
int dinoY = GROUND_Y - 12; 
int dinoX = 15;
int dinoVelocityY = 0;
bool isJumping = false;
const int GRAVITY = 2;
const int JUMP_FORCE = -10;

// Obstacle (Cactus) variables
int cactusX = 128;
int cactusY = GROUND_Y - 10; 
int cactusWidth = 6;
int cactusHeight = 10;
int gameSpeed = 4;

// --- Function Prototypes ---
void resetGame();
void updateGame();
void drawGame();
void drawStartScreen();
void drawGameOverScreen();

// --- Setup ---
void setup() {
  Wire.begin(8, 9); // SDA on 8, SCL on 9 for ESP32-S3
  
  pinMode(BUTTON_PIN, INPUT_PULLUP); // Internal pullup enabled
  
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for(;;); // Halt if OLED fails
  }

  myStepper.setSpeed(18); 
  display.clearDisplay();
  randomSeed(analogRead(0)); 
}

// --- Main Loop ---
void loop() {
  // --- 1. Background Stepper Motor Logic ---
  unsigned long currentMillis = millis();
  if (currentMillis - previousStepperMillis >= stepperInterval) {
    previousStepperMillis = currentMillis;
    clockwise = !clockwise; // Toggle direction every 10 seconds
  }
  myStepper.step(clockwise ? 10 : -10); 

  // --- 2. Game State Machine ---
  switch (currentState) {
    case START_SCREEN:
      drawStartScreen();
      // Changed to HIGH: Start game when Normally Closed button breaks circuit (pushed off)
      if (digitalRead(BUTTON_PIN) == HIGH) { 
        resetGame();
        currentState = PLAYING;
        delay(300); // Debounce transition
      }
      break;

    case PLAYING:
      updateGame();
      drawGame();
      break;

    case GAME_OVER:
      drawGameOverScreen();
      // Changed to HIGH: Retry when Normally Closed button breaks circuit (pushed off)
      if (digitalRead(BUTTON_PIN) == HIGH) { 
        resetGame();
        currentState = PLAYING;
        delay(300); // Debounce transition
      }
      break;
  }
}

// --- Game Functions Implementation ---

void resetGame() {
  score = 0;
  dinoY = GROUND_Y - 12;
  dinoVelocityY = 0;
  isJumping = false;
  cactusX = 128;
  gameSpeed = 4;
}

void updateGame() {
  // Changed to HIGH: Jump when the switch is pushed "off" (breaking connection to GND)
  if (digitalRead(BUTTON_PIN) == HIGH && !isJumping) {
    dinoVelocityY = JUMP_FORCE;
    isJumping = true;
    delay(50); // Small debounce
  }

  // Apply Physics
  dinoY += dinoVelocityY;
  dinoVelocityY += GRAVITY;

  // Ground collision bounds checking
  if (dinoY >= GROUND_Y - 12) {
    dinoY = GROUND_Y - 12;
    dinoVelocityY = 0;
    isJumping = false; 
  }

  // Move Cactus
  cactusX -= gameSpeed;
  if (cactusX < -cactusWidth) {
    cactusX = 128; 
    score++;       
    if (score % 5 == 0 && gameSpeed < 8) {
      gameSpeed++; 
    }
  }

  // Collision Detection (AABB Overlap)
  if (dinoX < cactusX + cactusWidth &&
      dinoX + 8 > cactusX &&
      dinoY < cactusY + cactusHeight &&
      dinoY + 12 > cactusY) {
    currentState = GAME_OVER; 
  }
}

void drawGame() {
  display.clearDisplay();
  
  // Ground Line
  display.drawFastHLine(0, GROUND_Y, SCREEN_WIDTH, SSD1306_WHITE);
  
  // Dino Block (8x12 pixels)
  display.fillRect(dinoX, dinoY, 8, 12, SSD1306_WHITE);
  display.drawPixel(dinoX + 5, dinoY + 2, SSD1306_BLACK); 

  // Cactus Block
  display.fillRect(cactusX, cactusY, cactusWidth, cactusHeight, SSD1306_WHITE);
  display.fillRect(cactusX - 2, cactusY + 3, 2, 3, SSD1306_WHITE);
  display.fillRect(cactusX + cactusWidth, cactusY + 2, 2, 4, SSD1306_WHITE);

  // Score display
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(90, 0);
  display.print("Score:");
  display.print(score);
  
  display.display();
}

void drawStartScreen() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(20, 15);
  display.print("DINO RUNNER TV");
  display.setCursor(10, 40);
  display.print("Press Button to Start");
  display.drawFastHLine(0, 55, SCREEN_WIDTH, SSD1306_WHITE);
  display.fillRect(58, 43, 8, 12, SSD1306_WHITE);
  display.display();
}

void drawGameOverScreen() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 10);
  display.print("GAME OVER");
  display.setTextSize(1);
  display.setCursor(35, 35);
  display.print("Final Score: ");
  display.print(score);
  display.setCursor(15, 50);
  display.print("Press Pin 17 to Retry");
  display.display();
}
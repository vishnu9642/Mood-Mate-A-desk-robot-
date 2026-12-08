
// ============================================================
// NIMO - ESP32-C3 DESK ROBOT
// 3D EYES + MPU6050 + 10 EMOTIONS + TOUCH + WEATHER + CLOCK + DINO GAME
// ============================================================

#include <WiFi.h>
#include <HTTPClient.h>
#include <Arduino_JSON.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <MPU6050_tockn.h>
#include "time.h"
#include <math.h>

#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

// Forward declaration required by Arduino's automatic prototype generation.
// The complete Eye structure is defined later in this file.
struct Eye;
void drawDizzyEye(Eye& e, bool isLeft);
void drawAngryEye(Eye& e, bool isLeft);
void drawNormalEye(Eye& e, bool isLeft);


// ============================================================
// 1. CREDENTIALS
// ============================================================

const char* WIFI_SSID = "Vishnu_WiFi";
const char* WIFI_PASSWORD = "mvv@3098";
const char* OPENWEATHER_API_KEY = "";

// India Standard Time
const char* TIMEZONE = "IST-5:30";

// ============================================================
// 2. HARDWARE
// ============================================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define SDA_PIN 8
#define SCL_PIN 9
#define TOUCH_PIN 4

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
MPU6050 mpu6050(Wire);

bool oledReady = false;
bool mpuReady = false;

// ============================================================
// 3. MPU6050 VARIABLES
// ============================================================

#define CALIBRATION_SAMPLES 100

float calibAngleX = 0;
float calibAngleY = 0;
float calibAngleZ = 0;

bool isCalibrated = false;

float currentRoll = 0;
float currentPitch = 0;

float shakeIntensity = 0;

bool isShaking = false;
unsigned long shakeStartTime = 0;
unsigned long shakeEndTime = 0;

const unsigned long SHAKE_DURATION = 1500;

bool isAngry = false;
unsigned long angryEndTime = 0;

const unsigned long ANGRY_DURATION = 2000;

float targetPupilX = 0;
float targetPupilY = 0;

float currentPupilX = 0;
float currentPupilY = 0;

float lastAccelX = 0;
float lastAccelY = 0;
float lastAccelZ = 0;

// ============================================================
// 4. WEATHER VARIABLES
// ============================================================

// Location is detected approximately using your internet IP.
// It is not GPS-level location tracking.

String CITY = "Bengaluru";
String COUNTRY_CODE = "IN";

float temperature = 0;
float feelsLike = 0;

int humidity = 0;

String weatherMain = "Clear";
String weatherDesc = "Sunny";

bool weatherAvailable = false;

unsigned long lastWeatherUpdate = 0;

const unsigned long WEATHER_INTERVAL = 600000;

struct ForecastDay {
  String dayName;
  int temp;
  String iconType;
};

ForecastDay fcast[3];

// ============================================================
// 5. WEATHER ICONS
// ============================================================

const unsigned char bmp_clear[] PROGMEM = {
0x00,0x00,0x00,0x00,0x00,0x01,0x80,0x00,
0x00,0x01,0x80,0x00,0x00,0x01,0x80,0x00,
0x00,0x00,0x00,0x00,0x01,0x03,0xc0,0x80,
0x00,0x0f,0xf0,0x00,0x00,0x3f,0xfc,0x00,
0x00,0x7f,0xfe,0x00,0x00,0xff,0xff,0x00,
0x06,0xff,0xff,0x60,0x06,0xff,0xff,0x60,
0x06,0xff,0xff,0x60,0x00,0xff,0xff,0x00,
0x3e,0xff,0xff,0x7c,0x3e,0xff,0xff,0x7c,
0x3e,0xff,0xff,0x7c,0x00,0xff,0xff,0x00,
0x06,0xff,0xff,0x60,0x06,0xff,0xff,0x60,
0x06,0xff,0xff,0x60,0x00,0xff,0xff,0x00,
0x00,0x7f,0xfe,0x00,0x00,0x3f,0xfc,0x00,
0x01,0x0f,0xf0,0x80,0x00,0x03,0xc0,0x00,
0x00,0x00,0x00,0x00,0x00,0x01,0x80,0x00,
0x00,0x01,0x80,0x00,0x00,0x01,0x80,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
};

const unsigned char bmp_clouds[] PROGMEM = {
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x03,0xe0,0x00,
0x00,0x0f,0xf8,0x00,0x00,0x1f,0xfc,0x00,
0x00,0x3f,0xfe,0x00,0x00,0x3f,0xff,0x00,
0x00,0x7f,0xff,0x80,0x00,0xff,0xff,0xc0,
0x00,0xff,0xff,0xe0,0x01,0xff,0xff,0xf0,
0x03,0xff,0xff,0xf8,0x07,0xff,0xff,0xfc,
0x07,0xff,0xff,0xfc,0x0f,0xff,0xff,0xfe,
0x0f,0xff,0xff,0xfe,0x1f,0xff,0xff,0xff,
0x1f,0xff,0xff,0xff,0x1f,0xff,0xff,0xff,
0x1f,0xff,0xff,0xff,0x1f,0xff,0xff,0xff,
0x0f,0xff,0xff,0xfe,0x07,0xff,0xff,0xfc,
0x03,0xff,0xff,0xf8,0x00,0xff,0xff,0xe0,
0x00,0x3f,0xff,0x80,0x00,0x0f,0xfe,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
};

const unsigned char bmp_rain[] PROGMEM = {
0x00,0x00,0x00,0x00,0x00,0x03,0xe0,0x00,
0x00,0x0f,0xf8,0x00,0x00,0x1f,0xfc,0x00,
0x00,0x3f,0xfe,0x00,0x00,0x7f,0xff,0x80,
0x00,0xff,0xff,0xc0,0x01,0xff,0xff,0xf0,
0x03,0xff,0xff,0xf8,0x07,0xff,0xff,0xfc,
0x0f,0xff,0xff,0xfe,0x1f,0xff,0xff,0xff,
0x1f,0xff,0xff,0xff,0x1f,0xff,0xff,0xff,
0x0f,0xff,0xff,0xfe,0x07,0xff,0xff,0xfc,
0x03,0xff,0xff,0xf8,0x00,0xff,0xff,0xe0,
0x00,0x3f,0xff,0x80,0x00,0x0f,0xfe,0x00,
0x00,0x00,0x00,0x00,0x00,0x60,0x0c,0x00,
0x00,0x60,0x0c,0x00,0x00,0xe0,0x1c,0x00,
0x00,0xc0,0x18,0x00,0x03,0x80,0x70,0x00,
0x03,0x80,0x70,0x00,0x03,0x00,0x60,0x00,
0x02,0x00,0x40,0x00,0x00,0x00,0x00,0x00
};

const unsigned char mini_sun[] PROGMEM = {
0x00,0x00,0x01,0x80,0x00,0x00,0x10,0x08,
0x04,0x20,0x03,0xc0,0x27,0xe4,0x07,0xe0,
0x07,0xe0,0x27,0xe4,0x03,0xc0,0x04,0x20,
0x10,0x08,0x00,0x00,0x01,0x80,0x00,0x00
};

const unsigned char mini_cloud[] PROGMEM = {
0x00,0x00,0x00,0x00,0x01,0xc0,0x07,0xe0,
0x0f,0xf0,0x1f,0xf8,0x1f,0xf8,0x3f,0xfc,
0x3f,0xfc,0x7f,0xfe,0x3f,0xfe,0x1f,0xfc,
0x0f,0xf0,0x00,0x00,0x00,0x00,0x00,0x00
};

const unsigned char mini_rain[] PROGMEM = {
0x00,0x00,0x00,0x00,0x01,0xc0,0x07,0xe0,
0x0f,0xf0,0x1f,0xf8,0x1f,0xf8,0x3f,0xfc,
0x3f,0xfc,0x7f,0xfe,0x3f,0xfe,0x1f,0xfc,
0x00,0x00,0x44,0x44,0x22,0x22,0x11,0x11
};

const unsigned char bmp_tiny_drop[] PROGMEM = {
0x10,0x38,0x7c,0xfe,0xfe,0x7c,0x38,0x00
};

const unsigned char bmp_dizzy_stars[] PROGMEM = {
0x08,0x20,0x14,0x50,0x22,0x88,0x41,0x04,
0x82,0x02,0x41,0x04,0x22,0x88,0x14,0x50,
0x08,0x20,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
};

const unsigned char bmp_angry_mark[] PROGMEM = {
0x00,0x00,0x00,0x00,0x08,0x00,0x1c,0x00,
0x3e,0x00,0x7f,0x00,0x3e,0x00,0x1c,0x00,
0x08,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
};

const unsigned char bmp_heart[] PROGMEM = {
0x00,0x00,0x0c,0x60,0x1e,0xf0,0x3f,0xf8,
0x7f,0xfc,0x7f,0xfc,0x7f,0xfc,0x3f,0xf8,
0x1f,0xf0,0x0f,0xe0,0x07,0xc0,0x03,0x80,
0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00
};

const unsigned char bmp_zzz[] PROGMEM = {
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x3c,
0x00,0x0c,0x00,0x18,0x00,0x30,0x00,0x7e,
0x00,0x00,0x3c,0x00,0x0c,0x00,0x18,0x00,
0x30,0x00,0x7c,0x00,0x00,0x00,0x00,0x00
};

// ============================================================
// 6. EMOTIONS AND PAGES
// ============================================================

#define MOOD_NORMAL     0
#define MOOD_HAPPY      1
#define MOOD_SURPRISED  2
#define MOOD_SLEEPY     3
#define MOOD_ANGRY      4
#define MOOD_SAD        5
#define MOOD_EXCITED    6
#define MOOD_LOVE       7
#define MOOD_SUSPICIOUS 8
#define MOOD_DIZZY      9

int currentMood = MOOD_HAPPY;
int weatherMood = MOOD_HAPPY;

int currentPage = 0;
int subPage = 0;

int tapCounter = 0;

unsigned long lastTapTime = 0;
unsigned long pressStartTime = 0;

bool lastPinState = false;
bool isLongPressHandled = false;

const unsigned long LONG_PRESS_TIME = 800;
const unsigned long DOUBLE_TAP_DELAY = 300;


// ============================================================
// DINO RUNNER GAME
// ============================================================

const int DINO_X = 14;
const int GROUND_Y = 55;
const int DINO_WIDTH = 14;
const int DINO_HEIGHT = 18;
const int CACTUS_WIDTH = 8;

bool gameStarted = false;
bool gameOver = false;
bool dinoOnGround = true;

float dinoJumpY = 0;       // Negative values move the dinosaur upward
float dinoVelocity = 0;

int obstacleX = 128;
int obstacleHeight = 15;
int gameScore = 0;
int bestScore = 0;

float obstacleSpeed = 2.4;

unsigned long lastGameFrame = 0;
unsigned long lastScoreUpdate = 0;

const float DINO_JUMP_POWER = -6.8;
const float DINO_GRAVITY = 0.38;

void resetDinoGame() {
  gameStarted = false;
  gameOver = false;
  dinoOnGround = true;

  dinoJumpY = 0;
  dinoVelocity = 0;

  obstacleX = 128;
  obstacleHeight = 15;

  gameScore = 0;
  obstacleSpeed = 2.4;

  lastGameFrame = millis();
  lastScoreUpdate = millis();
}

void startDinoGame() {
  gameStarted = true;
  gameOver = false;
  dinoOnGround = true;

  dinoJumpY = 0;
  dinoVelocity = 0;

  obstacleX = 128;
  obstacleHeight = random(13, 23);

  gameScore = 0;
  obstacleSpeed = 2.4;

  lastGameFrame = millis();
  lastScoreUpdate = millis();
}

void dinoJump() {
  if (!gameStarted) {
    startDinoGame();
    return;
  }

  if (gameOver) {
    startDinoGame();
    return;
  }

  // Only jump when the dinosaur is on the ground
  if (dinoOnGround) {
    dinoVelocity = DINO_JUMP_POWER;
    dinoOnGround = false;
  }
}

void updateDinoGame() {
  if (!gameStarted || gameOver) return;

  unsigned long now = millis();

  // Keep game physics independent of the display refresh rate
  if (now - lastGameFrame < 20) return;
  lastGameFrame = now;

  // Jump physics
  dinoJumpY += dinoVelocity;
  dinoVelocity += DINO_GRAVITY;

  if (dinoJumpY >= 0) {
    dinoJumpY = 0;
    dinoVelocity = 0;
    dinoOnGround = true;
  }

  // Move the cactus
  obstacleX -= (int)obstacleSpeed;

  // Count each cactus after it passes the dinosaur
  if (obstacleX + CACTUS_WIDTH < DINO_X && obstacleX + CACTUS_WIDTH >= DINO_X - 2) {
    gameScore++;

    if (gameScore > bestScore)
      bestScore = gameScore;

    obstacleSpeed = 2.4 + (gameScore * 0.12);
    if (obstacleSpeed > 5.0)
      obstacleSpeed = 5.0;
  }

  // Create the next cactus
  if (obstacleX < -CACTUS_WIDTH) {
    obstacleX = 128 + random(18, 55);
    obstacleHeight = random(13, 23);
  }

  // Collision check using the dinosaur and cactus rectangles
  int dinoTop = GROUND_Y - DINO_HEIGHT + (int)dinoJumpY;
  int cactusTop = GROUND_Y - obstacleHeight;

  bool horizontalHit =
    (DINO_X + DINO_WIDTH - 2 > obstacleX) &&
    (DINO_X + 3 < obstacleX + CACTUS_WIDTH);

  bool verticalHit =
    (dinoTop + DINO_HEIGHT - 2 > cactusTop) &&
    (dinoTop + 3 < GROUND_Y);

  if (horizontalHit && verticalHit) {
    gameOver = true;

    if (gameScore > bestScore)
      bestScore = gameScore;
  }
}

void drawDinosaur(int x, int y) {
  // Pixel-style running dinosaur
  display.fillRect(x + 4, y + 2, 8, 8, SSD1306_WHITE);  // Head
  display.fillRect(x + 2, y + 9, 10, 7, SSD1306_WHITE); // Body
  display.fillRect(x + 9, y, 5, 5, SSD1306_WHITE);     // Snout
  display.drawPixel(x + 11, y + 2, SSD1306_BLACK);      // Eye

  // Tail
  display.fillRect(x, y + 10, 4, 3, SSD1306_WHITE);

  // Animated legs
  if ((millis() / 100) % 2 == 0) {
    display.drawLine(x + 4, y + 15, x + 2, y + 18, SSD1306_WHITE);
    display.drawLine(x + 10, y + 15, x + 12, y + 18, SSD1306_WHITE);
  } else {
    display.drawLine(x + 4, y + 15, x + 5, y + 18, SSD1306_WHITE);
    display.drawLine(x + 10, y + 15, x + 8, y + 18, SSD1306_WHITE);
  }
}

void drawDinoGame() {
  display.setFont(NULL);
  display.setTextColor(SSD1306_WHITE);

  if (!gameStarted) {
    display.setCursor(25, 8);
    display.print("DINO RUNNER");

    drawDinosaur(18, GROUND_Y - DINO_HEIGHT);

    display.setCursor(47, 29);
    display.print("TOUCH TO");

    display.setCursor(47, 40);
    display.print("START");

    display.drawLine(0, GROUND_Y, 127, GROUND_Y, SSD1306_WHITE);
    return;
  }

  if (gameOver) {
    display.setCursor(38, 8);
    display.print("GAME OVER");

    display.setCursor(30, 25);
    display.print("SCORE: ");
    display.print(gameScore);

    display.setCursor(30, 37);
    display.print("BEST: ");
    display.print(bestScore);

    display.setCursor(12, 53);
    display.print("TOUCH TO RESTART");
    return;
  }

  display.setCursor(0, 2);
  display.print("SCORE ");
  display.print(gameScore);

  display.setCursor(83, 2);
  display.print("BEST ");
  display.print(bestScore);

  // Ground and small ground marks
  display.drawLine(0, GROUND_Y, 127, GROUND_Y, SSD1306_WHITE);
  int groundShift = (millis() / 70) % 16;
  for (int i = 0; i < 9; i++) {
    int gx = i * 16 - groundShift;
    if (gx >= 0 && gx < 128)
      display.drawPixel(gx, GROUND_Y + 3, SSD1306_WHITE);
  }

  int dinoTop = GROUND_Y - DINO_HEIGHT + (int)dinoJumpY;
  drawDinosaur(DINO_X, dinoTop);

  // Cactus obstacle
  int cactusTop = GROUND_Y - obstacleHeight;
  display.fillRect(obstacleX + 2, cactusTop, 4, obstacleHeight, SSD1306_WHITE);
  display.fillRect(obstacleX, cactusTop + 5, 3, 5, SSD1306_WHITE);
  display.fillRect(obstacleX + 5, cactusTop + 9, 3, 5, SSD1306_WHITE);
}

// ============================================================
// 7. EYE PHYSICS ENGINE
// ============================================================

struct Eye {

  float x, y, w, h;

  float targetX, targetY;
  float targetW, targetH;

  float pupilX, pupilY;
  float targetPupilX, targetPupilY;

  float velX, velY, velW, velH;
  float pVelX, pVelY;

  float k = 0.15;
  float d = 0.65;

  float pk = 0.2;
  float pd = 0.6;

  bool blinking = false;

  unsigned long lastBlink = 0;
  unsigned long nextBlinkTime = 0;

  void init(float _x, float _y, float _w, float _h) {

    x = targetX = _x;
    y = targetY = _y;

    w = targetW = _w;
    h = targetH = _h;

    pupilX = targetPupilX = 0;
    pupilY = targetPupilY = 0;

    velX = velY = velW = velH = 0;
    pVelX = pVelY = 0;

    nextBlinkTime = millis() + random(1000, 4000);
  }

  void update() {

    float ax = (targetX - x) * k;
    float ay = (targetY - y) * k;

    float aw = (targetW - w) * k;
    float ah = (targetH - h) * k;

    velX = (velX + ax) * d;
    velY = (velY + ay) * d;

    velW = (velW + aw) * d;
    velH = (velH + ah) * d;

    x += velX;
    y += velY;

    w += velW;
    h += velH;

    float pax = (targetPupilX - pupilX) * pk;
    float pay = (targetPupilY - pupilY) * pk;

    pVelX = (pVelX + pax) * pd;
    pVelY = (pVelY + pay) * pd;

    pupilX += pVelX;
    pupilY += pVelY;
  }
};

Eye leftEye;
Eye rightEye;

float breathVal = 0;

// ============================================================
// 8. TIME FUNCTIONS
// ============================================================

bool timeSynced = false;

void syncClock() {

  Serial.println("Synchronizing Indian time...");

  configTzTime(
    TIMEZONE,
    "pool.ntp.org",
    "time.google.com",
    "time.cloudflare.com"
  );

  struct tm t;

  for (int i = 0; i < 20; i++) {

    if (getLocalTime(&t, 500)) {

      timeSynced = true;

      Serial.println("Time synchronized!");

      Serial.println(&t, "%A, %d %B %Y %H:%M:%S");

      return;
    }

    delay(300);
  }

  Serial.println("NTP synchronization pending.");
}

bool getZoneTime(time_t epoch, const char* zone, struct tm* result) {

  setenv("TZ", zone, 1);
  tzset();

  localtime_r(&epoch, result);

  setenv("TZ", TIMEZONE, 1);
  tzset();

  return true;
}

// ============================================================
// 9. MPU6050 CALIBRATION
// ============================================================

void calibrateMPU6050() {

  if (!mpuReady) return;

  display.clearDisplay();

  display.setFont(NULL);
  display.setCursor(20, 20);
  display.print("Calibrating...");

  display.setCursor(10, 35);
  display.print("Keep device STILL");

  display.display();

  float sumX = 0;
  float sumY = 0;
  float sumZ = 0;

  for (int i = 0; i < CALIBRATION_SAMPLES; i++) {

    mpu6050.update();

    sumX += mpu6050.getAngleX();
    sumY += mpu6050.getAngleY();
    sumZ += mpu6050.getAngleZ();

    delay(10);
  }

  calibAngleX = sumX / CALIBRATION_SAMPLES;
  calibAngleY = sumY / CALIBRATION_SAMPLES;
  calibAngleZ = sumZ / CALIBRATION_SAMPLES;

  isCalibrated = true;

  // Initialize acceleration references
  mpu6050.update();

  lastAccelX = mpu6050.getAccX();
  lastAccelY = mpu6050.getAccY();
  lastAccelZ = mpu6050.getAccZ();

  display.clearDisplay();

  display.setCursor(25, 30);
  display.print("Calibrated!");

  display.display();

  delay(1000);
}

// ============================================================
// 10. MOTION DETECTION
// ============================================================

void updateMotion() {

  if (!mpuReady || !isCalibrated) return;

  mpu6050.update();

  currentRoll = mpu6050.getAngleX() - calibAngleX;
  currentPitch = mpu6050.getAngleY() - calibAngleY;

  float accelX = mpu6050.getAccX();
  float accelY = mpu6050.getAccY();
  float accelZ = mpu6050.getAccZ();

  float deltaX = fabs(accelX - lastAccelX);
  float deltaY = fabs(accelY - lastAccelY);
  float deltaZ = fabs(accelZ - lastAccelZ);

  shakeIntensity = (deltaX + deltaY + deltaZ) * 10;

  unsigned long now = millis();

  if (shakeIntensity > 20.0 &&
      !isShaking &&
      !isAngry &&
      currentPage == 0) {

    isShaking = true;

    shakeStartTime = now;
    shakeEndTime = now + SHAKE_DURATION;

    currentMood = MOOD_DIZZY;

    Serial.println("SHAKE DETECTED - DIZZY");
  }

  if (isShaking && now >= shakeEndTime) {

    isShaking = false;
    isAngry = true;

    angryEndTime = now + ANGRY_DURATION;

    currentMood = MOOD_ANGRY;

    Serial.println("DIZZY FINISHED - ANGRY");
  }

  if (isAngry && now >= angryEndTime) {

    isAngry = false;

    currentMood = weatherMood;

    Serial.println("ANGRY FINISHED");
  }

  if (!isShaking && !isAngry && currentPage == 0) {

    float rawX = currentRoll / 5.0;
    float rawY = currentPitch / 5.0;

    targetPupilX = constrain(rawX, -12, 12);
    targetPupilY = constrain(rawY, -10, 10);

    currentPupilX = currentPupilX * 0.6 + targetPupilX * 0.4;
    currentPupilY = currentPupilY * 0.6 + targetPupilY * 0.4;

    leftEye.targetPupilX = currentPupilX;
    leftEye.targetPupilY = currentPupilY;

    rightEye.targetPupilX = currentPupilX;
    rightEye.targetPupilY = currentPupilY;

    leftEye.targetX = 28 + (currentRoll / 15);
    leftEye.targetY = 18 + (currentPitch / 15);

    rightEye.targetX = 80 + (currentRoll / 15);
    rightEye.targetY = 18 + (currentPitch / 15);
  }

  lastAccelX = accelX;
  lastAccelY = accelY;
  lastAccelZ = accelZ;
}

// ============================================================
// 11. AUTOMATIC LOCATION DETECTION
// ============================================================

void detectLocation() {

  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;

  http.setTimeout(5000);

  http.begin("http://ip-api.com/json/?fields=status,city,countryCode");

  int code = http.GET();

  if (code == 200) {

    String payload = http.getString();

    JSONVar obj = JSON.parse(payload);

    if (JSON.typeof(obj) != "undefined") {

      if ((const char*)obj["status"] != nullptr &&
          String((const char*)obj["status"]) == "success") {

        String detectedCity = (const char*)obj["city"];
        String detectedCountry = (const char*)obj["countryCode"];

        if (detectedCity.length() > 0 &&
            detectedCountry.length() > 0) {

          CITY = detectedCity;
          COUNTRY_CODE = detectedCountry;

          Serial.print("Detected city: ");
          Serial.println(CITY);
        }
      }
    }
  }

  http.end();
}

// ============================================================
// 12. WEATHER ICON FUNCTIONS
// ============================================================

const unsigned char* getBigIcon(String w) {

  if (w == "Clear") return bmp_clear;

  if (w == "Clouds") return bmp_clouds;

  if (w == "Rain" || w == "Drizzle") return bmp_rain;

  return bmp_clouds;
}

const unsigned char* getMiniIcon(String w) {

  if (w == "Clear") return mini_sun;

  if (w == "Rain" ||
      w == "Drizzle" ||
      w == "Thunderstorm") return mini_rain;

  return mini_cloud;
}

// ============================================================
// 13. WEATHER MOOD
// ============================================================

void updateWeatherMood() {

  if (weatherMain == "Clear")
    weatherMood = MOOD_HAPPY;

  else if (weatherMain == "Rain" ||
           weatherMain == "Drizzle")
    weatherMood = MOOD_SAD;

  else if (weatherMain == "Thunderstorm")
    weatherMood = MOOD_SURPRISED;

  else if (weatherMain == "Clouds")
    weatherMood = MOOD_NORMAL;

  else if (temperature > 35)
    weatherMood = MOOD_ANGRY;

  else if (temperature < 10)
    weatherMood = MOOD_SLEEPY;

  else
    weatherMood = MOOD_NORMAL;

  if (!isShaking && !isAngry)
    currentMood = weatherMood;
}

// ============================================================
// 14. WEATHER AND FORECAST
// ============================================================

void getWeatherAndForecast() {

  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;

  http.setTimeout(8000);

  String base = "http://api.openweathermap.org/data/2.5/";

  String credentials =
    "?appid=" + String(OPENWEATHER_API_KEY) +
    "&units=metric";

  String location =
    "&q=" + CITY + "," + COUNTRY_CODE;

  // CURRENT WEATHER

  String url = base + "weather" +
    "?q=" + CITY + "," + COUNTRY_CODE +
    "&appid=" + String(OPENWEATHER_API_KEY) +
    "&units=metric";

  http.begin(url);

  int httpCode = http.GET();

  if (httpCode == 200) {

    String payload = http.getString();

    JSONVar obj = JSON.parse(payload);

    if (JSON.typeof(obj) != "undefined") {

      temperature = double(obj["main"]["temp"]);

      feelsLike = double(obj["main"]["feels_like"]);

      humidity = int(obj["main"]["humidity"]);

      weatherMain = (const char*)obj["weather"][0]["main"];

      weatherDesc = (const char*)obj["weather"][0]["description"];

      if (weatherDesc.length() > 0)
        weatherDesc[0] = toupper(weatherDesc[0]);

      weatherAvailable = true;

      updateWeatherMood();

      Serial.println("Weather updated.");
    }

  } else {

    Serial.print("Weather HTTP error: ");
    Serial.println(httpCode);
  }

  http.end();

  // THREE-DAY FORECAST

  url = base + "forecast" +
    "?q=" + CITY + "," + COUNTRY_CODE +
    "&appid=" + String(OPENWEATHER_API_KEY) +
    "&units=metric";

  http.begin(url);

  httpCode = http.GET();

  if (httpCode == 200) {

    String payload = http.getString();

    JSONVar fo = JSON.parse(payload);

    if (JSON.typeof(fo) != "undefined") {

      struct tm t;

      int today = 0;

      if (getLocalTime(&t))
        today = t.tm_wday;

      const char* days[] = {
        "SUN", "MON", "TUE", "WED",
        "THU", "FRI", "SAT"
      };

      int indices[3] = { 7, 15, 23 };

      for (int i = 0; i < 3; i++) {

        int idx = indices[i];

        fcast[i].temp =
          (int)double(fo["list"][idx]["main"]["temp"]);

        fcast[i].iconType =
          (const char*)fo["list"][idx]["weather"][0]["main"];

        int nextDay = (today + i + 1) % 7;

        fcast[i].dayName = days[nextDay];
      }
    }

  } else {

    Serial.print("Forecast HTTP error: ");
    Serial.println(httpCode);
  }

  http.end();
}

// ============================================================
// 15. TOUCH HANDLER
// ============================================================

void handleTouch() {

  bool currentPinState = digitalRead(TOUCH_PIN);

  unsigned long now = millis();

  // On the Dino page, a short touch jumps; a long touch exits to emotions.
  if (currentPage == 3) {

    if (currentPinState && !lastPinState) {
      pressStartTime = now;
      isLongPressHandled = false;
      dinoJump();
    }

    else if (currentPinState && lastPinState) {
      if ((now - pressStartTime > LONG_PRESS_TIME) &&
          !isLongPressHandled) {
        currentPage = 0;
        subPage = 0;
        tapCounter = 0;
        isLongPressHandled = true;
      }
    }

    lastPinState = currentPinState;
    return;
  }

  if (currentPinState && !lastPinState) {

    pressStartTime = now;

    isLongPressHandled = false;
  }

  else if (currentPinState && lastPinState) {

    if ((now - pressStartTime > LONG_PRESS_TIME) &&
        !isLongPressHandled) {

      if (currentPage == 0 && !isShaking && !isAngry) {

        currentMood++;

        if (currentMood > MOOD_SUSPICIOUS)
          currentMood = 0;

        weatherMood = currentMood;
      }

      else if (currentPage == 1) {

        subPage = (subPage == 1) ? 0 : 1;
      }

      else if (currentPage == 2) {

        subPage = (subPage == 2) ? 0 : 2;
      }

      isLongPressHandled = true;
    }
  }

  else if (!currentPinState && lastPinState) {

    if ((now - pressStartTime < LONG_PRESS_TIME) &&
        !isLongPressHandled) {

      tapCounter++;

      lastTapTime = now;
    }
  }

  lastPinState = currentPinState;

  if (tapCounter > 0) {

    if (now - lastTapTime > DOUBLE_TAP_DELAY) {

      if (tapCounter == 1) {

        if (subPage != 0) {

          subPage = 0;
        }

        else {

          currentPage++;

          if (currentPage > 3)
            currentPage = 0;
        }
      }

      else if (tapCounter >= 2) {

        if (currentPage == 0) {

          currentMood = MOOD_HAPPY;
          weatherMood = MOOD_HAPPY;
        }
      }

      tapCounter = 0;
    }
  }
}

// ============================================================
// 16. DIZZY EYES
// ============================================================

void drawDizzyEye(Eye& e, bool isLeft) {

  int ix = (int)e.x;
  int iy = (int)e.y;

  int iw = (int)e.w;
  int ih = (int)e.h;

  int cx = ix + iw / 2;
  int cy = iy + ih / 2;

  display.fillCircle(cx, cy, iw / 2, SSD1306_WHITE);

  unsigned long now = millis();

  float angle = (now - shakeStartTime) * 0.025;

  int radius = iw / 3;

  int pupilX = cx + cos(angle) * radius;
  int pupilY = cy + sin(angle) * radius;

  display.fillCircle(pupilX, pupilY, 4, SSD1306_BLACK);

  display.fillCircle(pupilX + 2, pupilY - 2, 1, SSD1306_WHITE);

  int pupilX2 = cx - cos(angle) * radius;
  int pupilY2 = cy - sin(angle) * radius;

  display.fillCircle(pupilX2, pupilY2, 3, SSD1306_BLACK);

  int starOffset = (now / 80) % 4;

  display.drawBitmap(
    6 - starOffset, 0,
    bmp_dizzy_stars, 16, 16,
    SSD1306_WHITE
  );

  display.drawBitmap(
    106 + starOffset, 0,
    bmp_dizzy_stars, 16, 16,
    SSD1306_WHITE
  );
}

// ============================================================
// 17. ANGRY EYES
// ============================================================

void drawAngryEye(Eye& e, bool isLeft) {

  int ix = (int)e.x;
  int iy = (int)e.y;

  int iw = (int)e.w;
  int ih = (int)e.h;

  display.fillRoundRect(ix, iy, iw, ih, 8, SSD1306_WHITE);

  int cx = ix + iw / 2;
  int cy = iy + ih / 2;

  int pupilSize = iw / 2.5;

  int px = cx - 2;
  int py = cy;

  display.fillRoundRect(
    px - pupilSize / 2,
    py - pupilSize / 2,
    pupilSize,
    pupilSize,
    pupilSize / 2,
    SSD1306_BLACK
  );

  if (isLeft) {

    for (int i = 0; i < 8; i++)
      display.drawLine(
        ix - 2, iy - 2 + i,
        ix + iw + 2, iy + 6 + i,
        SSD1306_BLACK
      );

    display.drawBitmap(
      ix - 12, iy - 6,
      bmp_angry_mark, 16, 16,
      SSD1306_WHITE
    );
  }

  else {

    for (int i = 0; i < 8; i++)
      display.drawLine(
        ix - 2, iy + 6 + i,
        ix + iw + 2, iy - 2 + i,
        SSD1306_BLACK
      );

    display.drawBitmap(
      ix + iw - 4, iy - 6,
      bmp_angry_mark, 16, 16,
      SSD1306_WHITE
    );
  }

  for (int i = 0; i < 3; i++) {

    display.drawLine(
      ix + 2 + i * 4,
      iy + ih - 2,
      ix + 6 + i * 4,
      iy + ih - 6,
      SSD1306_WHITE
    );
  }
}

// ============================================================
// 18. NORMAL EYES AND EMOTIONS
// ============================================================

void drawNormalEye(Eye& e, bool isLeft) {

  int ix = (int)e.x;
  int iy = (int)e.y;

  int iw = constrain((int)e.w, 10, 40);
  int ih = constrain((int)e.h, 2, 40);

  int r = (iw < 20) ? 3 : 8;

  display.fillRoundRect(ix, iy, iw, ih, r, SSD1306_WHITE);

  int cx = ix + iw / 2;
  int cy = iy + ih / 2;

  int pw = iw / 2.2;
  int ph = ih / 2.2;

  if (ph < 1) ph = 1;

  int px = cx + (int)e.pupilX - pw / 2;
  int py = cy + (int)e.pupilY - ph / 2;

  if (px < ix) px = ix;

  if (px + pw > ix + iw)
    px = ix + iw - pw;

  if (py < iy) py = iy;

  if (py + ph > iy + ih)
    py = iy + ih - ph;

  display.fillRoundRect(
    px, py, pw, ph,
    r / 2,
    SSD1306_BLACK
  );

  if (iw > 15 && ih > 15)
    display.fillCircle(px + pw - 4, py + 4, 2, SSD1306_WHITE);

  if (currentMood == MOOD_HAPPY ||
      currentMood == MOOD_LOVE ||
      currentMood == MOOD_EXCITED) {

    display.fillRect(
      ix, iy + ih - 10,
      iw, 12,
      SSD1306_BLACK
    );
  }

  else if (currentMood == MOOD_SLEEPY) {

    display.fillRect(
      ix, iy,
      iw, ih / 2,
      SSD1306_BLACK
    );
  }

  else if (currentMood == MOOD_SAD) {

    if (isLeft) {

      for (int i = 0; i < 8; i++)
        display.drawLine(
          ix, iy + i,
          ix + iw, iy + 4 + i,
          SSD1306_BLACK
        );
    }

    else {

      for (int i = 0; i < 8; i++)
        display.drawLine(
          ix, iy + 4 + i,
          ix + iw, iy + i,
          SSD1306_BLACK
        );
    }
  }

  else if (currentMood == MOOD_SUSPICIOUS) {

    display.drawLine(
      ix, iy,
      ix + iw, iy + 5,
      SSD1306_BLACK
    );
  }
}

// ============================================================
// 19. MOUTH ANIMATION
// ============================================================

void drawMouth() {

  int mx = 64;
  int my = 54;

  if (currentMood == MOOD_DIZZY && isShaking) {

    unsigned long now = millis();

    for (int i = -8; i <= 8; i++) {

      int y = my + sin(i * 0.8 + now * 0.03) * 4;

      display.drawPixel(mx + i, y, SSD1306_WHITE);
    }

    return;
  }

  if (currentMood == MOOD_ANGRY && isAngry) {

    display.fillRect(mx - 8, my - 2, 16, 5, SSD1306_BLACK);

    for (int i = -5; i <= 5; i += 3)
      display.drawLine(
        mx + i, my - 2,
        mx + i, my + 2,
        SSD1306_WHITE
      );

    return;
  }

  switch (currentMood) {

    case MOOD_HAPPY:
    case MOOD_EXCITED:

      for (int i = -6; i <= 6; i++) {

        int y = my - (i * i / 16);

        if (y < my + 2)
          display.drawPixel(mx + i, y, SSD1306_WHITE);
      }

      break;

    case MOOD_SAD:

      for (int i = -6; i <= 6; i++) {

        int y = my + 2 + (i * i / 16);

        display.drawPixel(mx + i, y, SSD1306_WHITE);
      }

      break;

    case MOOD_SURPRISED:

      display.fillCircle(mx, my + 1, 3, SSD1306_BLACK);

      display.drawCircle(mx, my + 1, 3, SSD1306_WHITE);

      break;

    case MOOD_SLEEPY:

      display.drawLine(mx - 4, my, mx + 4, my, SSD1306_WHITE);

      break;

    case MOOD_LOVE:

      display.drawBitmap(
        mx - 6, my - 2,
        bmp_heart, 12, 12,
        SSD1306_WHITE
      );

      break;

    default:

      display.drawLine(mx - 4, my, mx + 4, my, SSD1306_WHITE);

      break;
  }
}

// ============================================================
// 20. EYE PHYSICS AND BLINKING
// ============================================================

void updateEyePhysics() {

  unsigned long now = millis();

  breathVal = sin(now / 800.0) * 1.5;

  int blinkDelay = (isShaking || isAngry) ? 60 : 120;

  int blinkMin = (isShaking || isAngry) ? 300 : 2000;

  int blinkMax = (isShaking || isAngry) ? 800 : 6000;

  if (now > leftEye.nextBlinkTime) {

    leftEye.blinking = true;
    rightEye.blinking = true;

    leftEye.lastBlink = now;

    leftEye.nextBlinkTime = now + random(blinkMin, blinkMax);
  }

  if (leftEye.blinking) {

    leftEye.targetH = 2;
    rightEye.targetH = 2;

    if (now - leftEye.lastBlink > blinkDelay) {

      leftEye.blinking = false;
      rightEye.blinking = false;

      leftEye.targetH = 32;
      rightEye.targetH = 32;
    }
  }

  leftEye.update();
  rightEye.update();
}

// ============================================================
// 21. EMOTION PAGE
// ============================================================

void drawEmoPage() {

  updateEyePhysics();

  if (currentMood == MOOD_DIZZY && isShaking) {

    drawDizzyEye(leftEye, true);
    drawDizzyEye(rightEye, false);
  }

  else if (currentMood == MOOD_ANGRY && isAngry) {

    drawAngryEye(leftEye, true);
    drawAngryEye(rightEye, false);
  }

  else {

    drawNormalEye(leftEye, true);
    drawNormalEye(rightEye, false);
  }

  drawMouth();

  if (!isShaking && !isAngry) {

    if (currentMood == MOOD_LOVE) {

      display.drawBitmap(
        56, 0,
        bmp_heart, 16, 16,
        SSD1306_WHITE
      );
    }

    else if (currentMood == MOOD_SLEEPY) {

      display.drawBitmap(
        110, 0,
        bmp_zzz, 16, 16,
        SSD1306_WHITE
      );
    }
  }
}

// ============================================================
// 22. LOCAL CLOCK PAGE
// ============================================================

void drawClockPage() {

  struct tm t;

  if (!getLocalTime(&t, 10)) {

    display.setFont(NULL);

    display.setCursor(30, 30);

    display.print("Syncing...");

    return;
  }

  String ampm = (t.tm_hour >= 12) ? "PM" : "AM";

  int h12 = t.tm_hour % 12;

  if (h12 == 0) h12 = 12;

  display.setTextColor(SSD1306_WHITE);

  display.setFont(NULL);

  display.setCursor(114, 0);

  display.print(ampm);

  display.setFont(&FreeSansBold18pt7b);

  char timeStr[6];

  sprintf(timeStr, "%02d:%02d", h12, t.tm_min);

  int16_t x1, y1;

  uint16_t w, h;

  display.getTextBounds(
    timeStr, 0, 0,
    &x1, &y1, &w, &h
  );

  display.setCursor((SCREEN_WIDTH - w) / 2, 42);

  display.print(timeStr);

  display.setFont(&FreeSans9pt7b);

  char dateStr[20];

  strftime(dateStr, sizeof(dateStr), "%a, %b %d", &t);

  display.getTextBounds(
    dateStr, 0, 0,
    &x1, &y1, &w, &h
  );

  display.setCursor((SCREEN_WIDTH - w) / 2, 60);

  display.print(dateStr);
}

// ============================================================
// 23. WORLD CLOCK PAGE
// ============================================================

void drawWorldClockPage() {

  time_t now;

  time(&now);

  struct tm india;
  struct tm london;
  struct tm newYork;

  getZoneTime(now, "IST-5:30", &india);

  getZoneTime(
    now,
    "GMT0BST,M3.5.0/1,M10.5.0/2",
    &london
  );

  getZoneTime(
    now,
    "EST5EDT,M3.2.0/2,M11.1.0/2",
    &newYork
  );

  display.fillRect(0, 0, 128, 14, SSD1306_WHITE);

  display.setFont(NULL);

  display.setTextColor(SSD1306_BLACK);

  String title = "WORLD CLOCK";

  int16_t x1, y1;

  uint16_t w, h;

  display.getTextBounds(
    title, 0, 0,
    &x1, &y1, &w, &h
  );

  display.setCursor((SCREEN_WIDTH - w) / 2, 4);

  display.print(title);

  display.setTextColor(SSD1306_WHITE);

  display.drawLine(42, 16, 42, 63, SSD1306_WHITE);

  display.drawLine(85, 16, 85, 63, SSD1306_WHITE);

  display.setCursor(10, 18);
  display.print("IND");

  display.setCursor(51, 18);
  display.print("LDN");

  display.setCursor(93, 18);
  display.print("NYC");

  char iStr[10];
  char lStr[10];
  char nStr[10];

  sprintf(iStr, "%02d:%02d", india.tm_hour, india.tm_min);

  sprintf(lStr, "%02d:%02d", london.tm_hour, london.tm_min);

  sprintf(nStr, "%02d:%02d", newYork.tm_hour, newYork.tm_min);

  display.getTextBounds(iStr, 0, 0, &x1, &y1, &w, &h);

  display.setCursor(21 - w / 2, 48);
  display.print(iStr);

  display.getTextBounds(lStr, 0, 0, &x1, &y1, &w, &h);

  display.setCursor(64 - w / 2, 48);
  display.print(lStr);

  display.getTextBounds(nStr, 0, 0, &x1, &y1, &w, &h);

  display.setCursor(106 - w / 2, 48);
  display.print(nStr);
}

// ============================================================
// 24. WEATHER PAGE
// ============================================================

void drawWeatherPage() {

  if (WiFi.status() != WL_CONNECTED || !weatherAvailable) {

    display.setFont(NULL);

    display.setCursor(15, 28);

    display.print("Weather unavailable");

    return;
  }

  display.drawBitmap(
    96, 0,
    getBigIcon(weatherMain),
    32, 32,
    SSD1306_WHITE
  );

  display.setFont(&FreeSansBold9pt7b);

  String c = CITY;

  c.toUpperCase();

  display.setCursor(0, 14);

  if (c.length() > 9)
    c = c.substring(0, 8) + ".";

  display.print(c);

  display.setFont(&FreeSansBold18pt7b);

  int tempInt = (int)temperature;

  display.setCursor(0, 48);

  display.print(tempInt);

  int16_t x1, y1;

  uint16_t w, h;

  display.getTextBounds(
    String(tempInt).c_str(),
    0, 48,
    &x1, &y1, &w, &h
  );

  display.fillCircle(
    x1 + w + 5,
    26,
    4,
    SSD1306_WHITE
  );

  display.setFont(NULL);

  display.drawBitmap(
    88, 32,
    bmp_tiny_drop,
    8, 8,
    SSD1306_WHITE
  );

  display.setCursor(100, 32);

  display.print(humidity);
  display.print("%");

  display.setCursor(88, 45);

  display.print("~");
  display.print((int)feelsLike);

  display.drawLine(0, 52, 128, 52, SSD1306_WHITE);

  display.setCursor(0, 55);

  String shortDesc = weatherDesc;

  if (shortDesc.length() > 15)
    shortDesc = shortDesc.substring(0, 13) + "..";

  display.print(shortDesc);
}

// ============================================================
// 25. THREE-DAY FORECAST PAGE
// ============================================================

void drawForecastPage() {

  display.fillRect(0, 0, 128, 14, SSD1306_WHITE);

  display.setFont(NULL);

  display.setTextColor(SSD1306_BLACK);

  String title = "3-DAY FORECAST";

  int16_t x1, y1;

  uint16_t w, h;

  display.getTextBounds(
    title, 0, 0,
    &x1, &y1, &w, &h
  );

  display.setCursor((SCREEN_WIDTH - w) / 2, 4);

  display.print(title);

  display.setTextColor(SSD1306_WHITE);

  display.drawLine(42, 16, 42, 63, SSD1306_WHITE);

  display.drawLine(85, 16, 85, 63, SSD1306_WHITE);

  for (int i = 0; i < 3; i++) {

    int xStart = i * 43;

    int centerX = xStart + 21;

    display.setFont(NULL);

    String d = fcast[i].dayName;

    if (d == "") d = "WAIT";

    display.setCursor(
      centerX - (d.length() * 3),
      18
    );

    display.print(d);

    display.drawBitmap(
      centerX - 8,
      26,
      getMiniIcon(fcast[i].iconType),
      16, 16,
      SSD1306_WHITE
    );

    display.setFont(&FreeSansBold9pt7b);

    display.getTextBounds(
      String(fcast[i].temp).c_str(),
      0, 0,
      &x1, &y1, &w, &h
    );

    display.setCursor(centerX - w / 2 - 2, 58);

    display.print(fcast[i].temp);

    display.fillCircle(
      centerX + w / 2 + 1,
      50,
      2,
      SSD1306_WHITE
    );
  }
}

// ============================================================
// 26. BOOT ANIMATION
// ============================================================

void playBootAnimation() {

  display.setTextColor(SSD1306_WHITE);

  int cx = 64;
  int cy = 32;

  for (int r = 0; r < 80; r += 4) {

    display.clearDisplay();

    display.fillCircle(cx, cy, r, SSD1306_WHITE);

    display.display();

    delay(8);
  }

  for (int r = 0; r < 80; r += 4) {

    display.clearDisplay();

    display.fillCircle(cx, cy, 80, SSD1306_WHITE);

    display.fillCircle(cx, cy, r, SSD1306_BLACK);

    display.display();

    delay(8);
  }

  display.setFont(&FreeSansBold9pt7b);

  String bootText = "N I M O";

  int16_t x1, y1;

  uint16_t w, h;

  display.getTextBounds(
    bootText, 0, 0,
    &x1, &y1, &w, &h
  );

  display.clearDisplay();

  display.setCursor((SCREEN_WIDTH - w) / 2, 36);

  display.print(bootText);

  display.display();

  delay(2000);
}

// ============================================================
// 27. SETUP
// ============================================================

void setup() {

  Serial.begin(115200);

  delay(500);

  Serial.println();
  Serial.println("==============================");
  Serial.println("       NIMO STARTING");
  Serial.println("==============================");

  // I2C INITIALIZATION

  Wire.begin(SDA_PIN, SCL_PIN);

  Wire.setClock(100000);

  pinMode(TOUCH_PIN, INPUT_PULLUP);

  // OLED INITIALIZATION

  Serial.println("Initializing OLED...");

  oledReady = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

  if (!oledReady) {

    Serial.println("OLED initialization failed!");

    while (true) {
      delay(1000);
    }
  }

  Serial.println("OLED initialized successfully (SSD1306, 0x3C)!");

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setFont(NULL);

  display.setCursor(20, 25);

  display.print("NIMO STARTING");

  display.display();

  // MPU6050 INITIALIZATION

  Serial.println("Initializing MPU6050...");

  mpu6050.begin();

  delay(100);

  // Test communication with the MPU6050

  Wire.beginTransmission(0x68);

  byte mpuError = Wire.endTransmission();

  if (mpuError == 0) {

    mpuReady = true;

    Serial.println("MPU6050 detected!");

    calibrateMPU6050();
  }

  else {

    mpuReady = false;

    Serial.println("MPU6050 communication failed.");

    display.clearDisplay();

    display.setCursor(10, 25);

    display.print("MPU NOT FOUND");

    display.display();

    delay(1500);
  }

  // INITIALIZE EYES

  leftEye.init(28, 18, 32, 32);

  rightEye.init(80, 18, 32, 32);

  randomSeed(esp_random());

  resetDinoGame();

  // BOOT ANIMATION

  playBootAnimation();

  // WIFI CONNECTION

  display.clearDisplay();

  display.setFont(NULL);

  display.setCursor(20, 25);

  display.print("Connecting WiFi");

  display.display();

  Serial.println("Connecting to WiFi...");

  WiFi.mode(WIFI_STA);

  WiFi.setSleep(false);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long wifiStart = millis();

  while (
    WiFi.status() != WL_CONNECTED &&
    millis() - wifiStart < 15000
  ) {

    delay(500);

    Serial.print(".");

  }

  if (WiFi.status() == WL_CONNECTED) {

    Serial.println();

    Serial.println("WiFi connected!");

    Serial.print("IP: ");

    Serial.println(WiFi.localIP());

    display.clearDisplay();

    display.setCursor(20, 25);

    display.print("WiFi Connected!");

    display.display();

    delay(1000);

    // TIME SYNCHRONIZATION

    syncClock();

    // AUTOMATIC LOCATION

    detectLocation();

    // WEATHER

    getWeatherAndForecast();

    lastWeatherUpdate = millis();
  }

  else {

    Serial.println();

    Serial.println("WiFi connection failed.");

    display.clearDisplay();

    display.setCursor(15, 25);

    display.print("WiFi Failed!");

    display.display();

    delay(1500);
  }

  display.clearDisplay();

  display.setFont(NULL);

  display.setCursor(25, 25);

  display.print("NIMO READY!");

  display.display();

  delay(1000);

  Serial.println("NIMO READY!");
}

// ============================================================
// 28. MAIN LOOP
// ============================================================

void loop() {

  if (!oledReady) return;

  // TOUCH

  handleTouch();

  // MPU6050

  updateMotion();

  // DINO GAME PHYSICS

  if (currentPage == 3)
    updateDinoGame();

  // WIFI RECOVERY

  static unsigned long lastWifiCheck = 0;

  if (millis() - lastWifiCheck > 30000) {

    lastWifiCheck = millis();

    if (WiFi.status() != WL_CONNECTED) {

      Serial.println("WiFi disconnected. Reconnecting...");

      WiFi.reconnect();
    }
  }

  // WEATHER UPDATE

  if (
    WiFi.status() == WL_CONNECTED &&
    millis() - lastWeatherUpdate > WEATHER_INTERVAL
  ) {

    getWeatherAndForecast();

    lastWeatherUpdate = millis();
  }

  // DISPLAY

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  if (currentPage == 0) {

    drawEmoPage();
  }

  else if (currentPage == 1) {

    if (subPage == 1)
      drawWorldClockPage();

    else
      drawClockPage();
  }

  else if (currentPage == 2) {

    if (subPage == 2)
      drawForecastPage();

    else
      drawWeatherPage();
  }

  else if (currentPage == 3) {

    drawDinoGame();
  }

  display.display();

  delay(20);
}

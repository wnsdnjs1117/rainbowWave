#include <FastLED.h>

#include "SwitchMonitor.h"  // 스위치 모니터 헤더만 포함

// ==========================================
// 1. 하드웨어 핀 및 상수 정의
// ==========================================
#define RGB_RED_PIN 10
#define RGB_GREEN_PIN 9
#define RGB_BLUE_PIN 8

#define BTN_MODE_SET 13
#define BTN_SPEED_DOWN 12
#define BTN_SPEED_UP 11

#define SEG_DIGIT_10 6
#define SEG_DIGIT_1 7
const int BCD_PINS[] = {2, 3, 4, 5};

const int MIN_SPEED = 0;
const int MAX_SPEED = 100;
const int SPEED_STEP = 5;
const int ANIMATION_INTERVAL = 50;
const int REPEAT_DELAY = 500;
const int REPEAT_INTERVAL = 100;

const uint8_t RAINBOW_COLORS[] = {0, 0, 16, 32, 96, 160, 192, 224};

// ==========================================
// 2. 전역 상태 변수
// ==========================================
enum Mode { MODE_STATIC = 1, MODE_RAINBOW = 3 };
Mode currentMode = MODE_RAINBOW;

uint8_t currentHue = 0;
int colorIndex = 1;
int speedValue = 50;
int displayValue = 0;

unsigned long lastAnimationTime = 0;
unsigned long lastSegmentTime = 0;

uint8_t outR = 0, outG = 0, outB = 0;

// 스위치 모니터 객체 생성 (200ms 주기로 시리얼 출력)
SwitchMonitor monitor(BTN_MODE_SET, BTN_SPEED_DOWN, BTN_SPEED_UP, 200);

// ==========================================
// 3. 로직 함수 구현
// ==========================================
void writeBCD(int number) {
  for (int i = 0; i < 4; i++) {
    digitalWrite(BCD_PINS[i], (number >> i) & 0x01);
  }
}

void updateDisplayValue() {
  if (currentMode == MODE_STATIC) {
    displayValue = colorIndex;
  } else {
    displayValue = (speedValue >= 100) ? 99 : speedValue;
  }
}

void driveSoftwarePWM() {
  static uint8_t pwmCounter = 0;
  pwmCounter++;
  digitalWrite(RGB_RED_PIN, (outR > pwmCounter) ? HIGH : LOW);
  digitalWrite(RGB_GREEN_PIN, (outG > pwmCounter) ? HIGH : LOW);
  digitalWrite(RGB_BLUE_PIN, (outB > pwmCounter) ? HIGH : LOW);
}

void updateAnimation() {
  currentHue += (speedValue / 10 + 1);
  CRGB color = CHSV(currentHue, 255, 255);
  outR = color.r;
  outG = color.g;
  outB = color.b;
}

void handleInput() {
  unsigned long now = millis();
  static unsigned long lastBtnTime = 0;
  static unsigned long pressStartTime = 0;

  bool upPressed = (digitalRead(BTN_SPEED_UP) == LOW);
  bool downPressed = (digitalRead(BTN_SPEED_DOWN) == LOW);
  bool modePressed = (digitalRead(BTN_MODE_SET) == LOW);

  if (modePressed) {
    if (now - lastBtnTime > 250) {
      currentMode = MODE_STATIC;
      colorIndex = (colorIndex + 1) % 8;
      if (colorIndex == 0) {
        outR = 0;
        outG = 0;
        outB = 0;
      } else {
        CRGB color = CHSV(RAINBOW_COLORS[colorIndex], 255, 255);
        outR = color.r;
        outG = color.g;
        outB = color.b;
      }
      updateDisplayValue();
      lastBtnTime = now;
    }
    return;
  }

  if (upPressed || downPressed) {
    if (pressStartTime == 0) {
      pressStartTime = now;
      lastBtnTime = now;
      currentMode = MODE_RAINBOW;
      if (upPressed && speedValue < MAX_SPEED)
        speedValue += SPEED_STEP;
      else if (downPressed && speedValue > MIN_SPEED)
        speedValue -= SPEED_STEP;
      updateDisplayValue();
    } else if (now - pressStartTime > (unsigned long)REPEAT_DELAY) {
      if (now - lastBtnTime > (unsigned long)REPEAT_INTERVAL) {
        if (upPressed && speedValue < MAX_SPEED)
          speedValue += SPEED_STEP;
        else if (downPressed && speedValue > MIN_SPEED)
          speedValue -= SPEED_STEP;
        updateDisplayValue();
        lastBtnTime = now;
      }
    }
  } else {
    pressStartTime = 0;
  }
}

void displayManager() {
  static bool isDigit10 = false;
  digitalWrite(SEG_DIGIT_10, LOW);
  digitalWrite(SEG_DIGIT_1, LOW);

  if (isDigit10) {
    if (currentMode == MODE_RAINBOW) {
      writeBCD(displayValue / 10);
      digitalWrite(SEG_DIGIT_10, HIGH);
    }
  } else {
    writeBCD(displayValue % 10);
    digitalWrite(SEG_DIGIT_1, HIGH);
  }
  isDigit10 = !isDigit10;
}

// ==========================================
// 4. 메인 프로그램 제어 (Setup & Loop)
// ==========================================
void setup() {
  monitor.begin();  // 모니터 시리얼 및 스위치 핀 초기화 한번에 처리

  pinMode(RGB_RED_PIN, OUTPUT);
  pinMode(RGB_GREEN_PIN, OUTPUT);
  pinMode(RGB_BLUE_PIN, OUTPUT);

  pinMode(SEG_DIGIT_10, OUTPUT);
  pinMode(SEG_DIGIT_1, OUTPUT);
  for (int i = 0; i < 4; i++) pinMode(BCD_PINS[i], OUTPUT);

  updateDisplayValue();
}

void loop() {
  unsigned long currentTime = millis();

  handleInput();     // 원래 스위치 기능 수행
  monitor.update();  // 시리얼 모니터링 출력 수행

  // 애니메이션 업데이트
  if (currentMode == MODE_RAINBOW && speedValue > 0) {
    if (currentTime - lastAnimationTime >= (unsigned long)ANIMATION_INTERVAL) {
      lastAnimationTime = currentTime;
      updateAnimation();
    }
  }

  // PWM 제어 및 7세그먼트 멀티플렉싱
  driveSoftwarePWM();

  if (currentTime - lastSegmentTime >= 4) {
    lastSegmentTime = currentTime;
    displayManager();
  }
}
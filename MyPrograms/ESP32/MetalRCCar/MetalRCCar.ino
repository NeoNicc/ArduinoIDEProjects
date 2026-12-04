#include <WiFi.h>
#include <esp_now.h>
#include <ESP32Servo.h>
#include <esp_wifi.h>
#include <esp_system.h>

const int PWMA = 18;
const int AIN1 = 19;
const int AIN2 = 21;
const int PWMB = 25;
const int BIN1 = 26;
const int BIN2 = 27;
const int STBY = 22;
const int STEER = 23;

const int PWM_FREQUENCY = 100;
const int PWM_RES = 10; // 1023
int MAX_PWM = 600; //altered by nitro
const int MIN_PWM = 250;

const int DEADZONE = 250;
const int X_CENTER_VALUE = 1875;
int targetX = 0;
bool direction = true; // true is forward

unsigned long moveTimer = 0;
int speed = 30;
int step = 150;
int lastSpeed = 0;

//boost 
enum BOOST {IDLE, BOOSTING, BOOSTED};
BOOST boostState = IDLE;
unsigned long boostTimer = 0;

bool lastClickState = HIGH;
unsigned long currentNitro = 0;
unsigned long nitroTimer = 0;

//emergency
unsigned long stopper = 0;

Servo steeringServo;

typedef struct struct_message {
  int xValue;
  int yValue;
  int click;
} struct_message;

struct_message incomingData;
volatile boolean newDataRec = false;
portMUX_TYPE dataMux = portMUX_INITIALIZER_UNLOCKED;

void OnDataRecv (const esp_now_recv_info *info, const uint8_t *incomingDataPtr, int len) {
  if (incomingDataPtr == nullptr || len != sizeof(struct_message)) return;

  portENTER_CRITICAL(&dataMux);
  memcpy(&incomingData, incomingDataPtr, sizeof(incomingData));
  newDataRec = true;
  portEXIT_CRITICAL(&dataMux);
}

void setup() {
  Serial.begin(115200);
  delay(100);

  ESP32PWM::allocateTimer(0);

  steeringServo.attach(STEER);

  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(STBY, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  digitalWrite(STBY, HIGH);

  ledcAttach(PWMA, PWM_FREQUENCY, PWM_RES);
  ledcAttach(PWMB, PWM_FREQUENCY, PWM_RES);

  WiFi.mode(WIFI_STA);

  esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_LR);

  esp_wifi_set_ps(WIFI_PS_NONE);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing esp-now");
    return;
  }

  esp_now_register_recv_cb(OnDataRecv);
}

void loop() {
  static struct_message latestInput = {1900, 1900, 1};
  bool newData = false;
  portENTER_CRITICAL(&dataMux);
  if (newDataRec) {
    latestInput = incomingData;
    newDataRec = false;
    newData = true;
  }
  portEXIT_CRITICAL(&dataMux);

  unsigned long currentStopper = millis();
 
  if (newData) {
    newData = false;
    stopper = currentStopper;

    int rawX = latestInput.xValue;
    int rawY = latestInput.yValue;

    int xDisplacement = rawX - X_CENTER_VALUE;

    if (xDisplacement > DEADZONE) {
      targetX = map(xDisplacement, DEADZONE, 2220, MIN_PWM, MAX_PWM);
      targetX = constrain(targetX, MIN_PWM, MAX_PWM);
      if (!direction) lastSpeed = 0;
      direction = true;
    } else if (abs(xDisplacement) > DEADZONE) {
      targetX = map(abs(xDisplacement), DEADZONE, 1875, MIN_PWM, MAX_PWM);
      targetX = constrain(targetX, MIN_PWM, MAX_PWM);
      if (direction) lastSpeed = 0;
      direction = false;
    } else {
      brake();
    }

    int steering = map(rawY, 0, 4095, 50, 130);
    steering = constrain(steering, 50, 130);
    steeringServo.write(steering);
  } else {
    if (currentStopper - stopper > 300) {
      targetX = 0;
      if (lastSpeed > 0) {
        smoothMove(0, direction);
      } else {
        brake();
      }
    }
  }

  if (targetX > 0) {
    if (lastSpeed == 0 && boostState == IDLE) {
      boostState = BOOSTING;
      boostTimer = millis();
      if (direction) {
        digitalWrite(AIN1, HIGH);
        digitalWrite(AIN2, LOW);
        digitalWrite(BIN2, HIGH);
        digitalWrite(BIN1, LOW);
      } else if (!direction) {
        digitalWrite(AIN1, LOW);
        digitalWrite(AIN2, HIGH);
        digitalWrite(BIN2, LOW);
        digitalWrite(BIN1, HIGH);
      }
      ledcWrite(PWMA, MAX_PWM);
      ledcWrite(PWMB, MAX_PWM);
    }

    if (boostState == BOOSTING) {
      if (millis() - boostTimer > 30) {
        boostState = IDLE;
        lastSpeed = MIN_PWM;
        smoothMove(targetX, direction);
      }
    } else {
      smoothMove(targetX, direction);
    }
  }

  //NITROOOO
  if (latestInput.click == LOW && lastClickState == HIGH) {
    nitroTimer = millis();
    MAX_PWM = 1023;
    if (targetX > 550) targetX = MAX_PWM;
  }
  lastClickState = latestInput.click;

  currentNitro = millis();
  if (currentNitro - nitroTimer > 2000) {
    MAX_PWM = 600;
    if (targetX > MAX_PWM) {
      targetX = MAX_PWM;
    }
  }
}

void smoothMove(int target, bool direct) {
  unsigned long current = millis();
  
  if (current - moveTimer > speed) {
    moveTimer = current;
    if (target > lastSpeed) {
      lastSpeed += step;
      if (lastSpeed > target) {
        lastSpeed = target;
      }
    }
    if (target < lastSpeed) {
      lastSpeed -= step;
      if (lastSpeed < target) {
        lastSpeed = target;
      }
    }
  }

  if (direct == true) {
    digitalWrite(AIN1, HIGH);
    digitalWrite(AIN2, LOW);
    digitalWrite(BIN2, HIGH);
    digitalWrite(BIN1, LOW);
  }
  if (direct == false) {
    digitalWrite(AIN1, LOW);
    digitalWrite(AIN2, HIGH);
    digitalWrite(BIN2, LOW);
    digitalWrite(BIN1, HIGH);
  }

  ledcWrite(PWMA, lastSpeed);
  ledcWrite(PWMB, lastSpeed);
}

void brake() {
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, LOW);
  digitalWrite(BIN1, LOW);
  digitalWrite(BIN2, LOW);
  ledcWrite(PWMA, 0);
  ledcWrite(PWMB, 0);

  lastSpeed = 0;
  targetX = 0;
  boostState = IDLE;
}
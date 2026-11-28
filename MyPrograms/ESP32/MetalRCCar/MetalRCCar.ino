#include <WiFi.h>
#include <esp_now.h>
#include <ESP32Servo.h>
#include <esp_wifi.h>
#include <esp_system.h>

const int PWMA = 18;
const int AIN1 = 19;
const int AIN2 = 21;
const int STBY = 22;
const int STEER = 23;

const int PWM_FREQUENCY = 100;
const int PWM_RES = 10; // 1023
const int MAX_PWM = 1023;
const int MIN_PWM = 600;

const int DEADZONE = 250;
const int X_CENTER_VALUE = 1875;
int targetX = 0;
bool direction = true; // true is forward

unsigned long moveTimer = 0;
int speed = 30;
int step = 150;
int lastSpeed = 0;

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
  digitalWrite(STBY, HIGH);

  ledcAttach(PWMA, PWM_FREQUENCY, PWM_RES);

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
  static struct_message latestInput = {1900, 1900, 0};
  bool newData = false;
  portENTER_CRITICAL(&dataMux);
  if (newDataRec) {
    latestInput = incomingData;
    newDataRec = false;
    newData = true;
  }
  portEXIT_CRITICAL(&dataMux);

  if (newData) {
    newData = false;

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
  }

  if (targetX > 0) {
    smoothMove(targetX, direction);
  }
  Serial.print("lastSpeed: ");
  Serial.println(lastSpeed);
  Serial.print("targetX: ");
  Serial.println(targetX);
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
  }
  if (direct == false) {
    digitalWrite(AIN1, LOW);
    digitalWrite(AIN2, HIGH);
  }

  ledcWrite(PWMA, lastSpeed); //lastSpeed
}

void brake() {
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, LOW);
  ledcWrite(PWMA, 0);

  lastSpeed = 0;
  targetX = 0;
}

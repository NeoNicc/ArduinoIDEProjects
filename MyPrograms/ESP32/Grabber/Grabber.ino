#include <WiFi.h>
#include <esp_now.h>
#include <ESP32Servo.h>
#include <esp_wifi.h>
#include <Preferences.h>

const int GRABBER = 18;
const int PITCH = 19;
const int YAW = 21;

const int GRABCLOSED = 130;
const int GRABOPEN = 20;
const int CENTERX = 1875;
const int CENTERY = 1925;
const int DEADZONE = 1000;

Servo yawServo;
Servo pitServo;
Servo grabServo;
Preferences prefs;

bool lastClickState = HIGH;

int targetX = 100;
int targetY = 90;
int targetGrab = GRABCLOSED;
int lastX = 100;
int lastY = 90;
int lastGrab = GRABCLOSED;
int lastSavedX = -1;
int lastSavedY = -1;
unsigned long saveTimer = 0;

//serial
int rawPit = 0;
int rawYaw = 0;

bool pitchMove = false; //down
bool yawMove = false; //left
bool pStop = false;
bool yStop = false;

//grabbing
enum GrabState {OPEN, CLOSED};
GrabState grabState = CLOSED;

unsigned long stepCount = 0;
int speed = 30;
int step = 2;

unsigned long serialTimer = 0;

typedef struct struct_message {
  int xValue;
  int yValue;
  int potent;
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
  delay(500);
  prefs.begin("grabber", false);
  delay(200);
  int x = prefs.getInt("savedX", 100);
  lastX = x;
  lastSavedX = x;
  int y = prefs.getInt("savedY", 90);
  lastY = y;
  lastSavedY = y;

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);

  yawServo.write(y);
  yawServo.attach(YAW);
  delay(200);
  pitServo.write(x);
  pitServo.attach(PITCH);
  delay(200);
  grabServo.write(GRABCLOSED);
  grabServo.attach(GRABBER);
  delay(300);

  WiFi.mode(WIFI_STA);

  esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_LR);

  esp_wifi_set_ps(WIFI_PS_NONE);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing esp now");
    return;
  }

  esp_now_register_recv_cb(OnDataRecv);
}

void loop() {
  static struct_message latestInput = {90, 90, 90, 0};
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

    if (latestInput.click == LOW && lastClickState == HIGH) {
      //happens when joystick is clicked
      if (grabState == OPEN) {
        grabState = CLOSED;
        targetGrab = GRABCLOSED;
      } else if (grabState == CLOSED) {
        grabState = OPEN;
        targetGrab = GRABOPEN;
      }
    } 

    lastClickState = latestInput.click;

    int rawX = latestInput.xValue;
    int rawY = latestInput.yValue;
    rawPit = rawX;
    rawYaw = rawY;
    int xDisplacement = rawX - CENTERX;
    int yDisplacement = rawY - CENTERY;

    if (xDisplacement > DEADZONE) {
      pitchMove = false;
    } else if (xDisplacement < -DEADZONE) {
      pitchMove = true;
    } else {
      pStop = true;
    }
    if (yDisplacement > DEADZONE) {
      yawMove = false;
    } else if (yDisplacement < -DEADZONE) {
      yawMove = true;
    } else {
      yStop = true;
    }
  }

  smoothMove(pitchMove, yawMove, pStop, yStop, targetGrab);

  pStop = false;
  yStop = false;

  unsigned long current = millis();
  if (current - serialTimer > 300) {
    serialTimer = current;
    //print to serial
    Serial.print("rawX: ");
    Serial.println(rawPit);
    Serial.print("rawY: ");
    Serial.println(rawYaw);
  }
}

void smoothMove(bool pMove, bool yMove, bool pStp, bool yStp, int grab) {
  int currentX = lastX;
  int currentY = lastY;
  int currentGrab = lastGrab;
  unsigned long currentMillis = millis();

  if (currentMillis - stepCount > speed) {
    stepCount = currentMillis;
    if (!pStp) {
      if (pMove && currentX < 140) {
        currentX += step;
        currentX = constrain(currentX, 11, 139);
      }
      else if (!pMove && currentX > 10) {
        currentX -= step;
        currentX = constrain(currentX, 11, 139);
      }
    }
    if (!yStp) {
      if (yMove && currentY < 175) {
        currentY += step; 
        currentY = constrain(currentY, 6, 174);
      }
      else if (!yMove && currentY > 5) {
        currentY -= step;
        currentY = constrain(currentY, 6, 174);
      }
    }

    if (grab > currentGrab) {
      currentGrab += step;
      if (grab < currentGrab) {
        currentGrab = grab;
      }
    } else if (grab < currentGrab) {
      currentGrab -= step;
      if (grab > currentGrab) {
        currentGrab = grab;
      }
    }

    lastX = currentX;
    lastY = currentY;
    lastGrab = currentGrab;

    yawServo.write(currentY);
    pitServo.write(currentX);
    grabServo.write(currentGrab);

    saveAngle();
  }
}

void saveAngle() {
  if (lastX != lastSavedX && lastY != lastSavedY && millis() - saveTimer > 1500) {
    saveTimer = millis();
    prefs.putInt("savedX", lastX);
    lastSavedX = lastX;
    prefs.putInt("savedY", lastY);
    lastSavedY = lastY;
  }
}
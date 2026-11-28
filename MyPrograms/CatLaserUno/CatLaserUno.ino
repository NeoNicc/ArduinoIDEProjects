#include <Servo.h>

const int RAWX = A0;
const int RAWY = A1;
const int TRIGGER = A2;

const int PITCH = 9;
const int YAW = 11;

Servo pitchServo;
Servo yawServo;

//movement
enum MoveState {MANUAL, AUTO};
MoveState mode = AUTO;
int lastPitch = 90;
int lastYaw = 90;
unsigned long pitchTimer = 0;
unsigned long yawTimer = 0;
unsigned long autoTimer = 0;
int steps = 30;
int speed = 4;
int moveThreshold = random(500, 1801);
bool lastTriggerState = false;
int autoPitch = 100;
int autoYaw = 700;

void setup() {
  Serial.begin(9600);

  pitchServo.attach(PITCH);
  yawServo.attach(YAW);

  pitchServo.write(autoPitch);
  yawServo.write(autoYaw);
}

void loop() {
  if (mode == AUTO) {
    autoMode();
    movePitch(autoPitch);
    moveYaw(autoYaw);
  } else {
    int rawX = analogRead(RAWX); //mid:574
    int rawY = analogRead(RAWY); //mid:455

    movePitch(rawX);
    moveYaw(rawY);
  }

  int trig = analogRead(TRIGGER);//top:742 bot:115
  if (trig < 200 && !lastTriggerState) {
    if (mode == AUTO) {
      mode = MANUAL;
    } else {
      mode = AUTO;
    }
    lastTriggerState = true;
  }
  if (trig >= 200) {
    lastTriggerState = false;
  }
}

void movePitch(int x) {
  unsigned long current = millis();
  int targetPitch = map(x, 1023, 0, 0, 180);
  targetPitch = constrain(targetPitch, 0, 180);
  if (current - pitchTimer > steps) {
    pitchTimer = current;

    if (targetPitch > lastPitch) {
      if (targetPitch - lastPitch > 50) {
        lastPitch += speed*3;
      } else if (targetPitch - lastPitch > 30) {
        lastPitch += speed*2;
      } else if (targetPitch - lastPitch > 10) {
        lastPitch += speed;
      } else {
        lastPitch += speed/2;
      }
      if (lastPitch > targetPitch) {
        lastPitch = targetPitch;
      }
    } else if (targetPitch < lastPitch) {
      if (lastPitch - targetPitch > 50) {
        lastPitch -= speed*3;
      } else if (lastPitch - targetPitch > 30) {
        lastPitch -= speed*2;
      } else if (lastPitch - targetPitch > 10) {
        lastPitch -= speed;
      } else {
        lastPitch -= speed/2;
      }
      if (lastPitch < targetPitch) {
        lastPitch = targetPitch;
      }
    }
  }
  pitchServo.write(lastPitch);
}

void moveYaw(int y) {
  unsigned long current = millis();
  int targetYaw = map(y, 1023, 0, 0, 180);
  targetYaw = constrain(targetYaw, 0, 180);
  if (current - yawTimer > steps) {
    yawTimer = current;

    if (targetYaw > lastYaw) {
      if (targetYaw - lastYaw > 50) {
        lastYaw += speed*3;
      } else if (targetYaw - lastYaw > 30) {
        lastYaw += speed*2;
      } else if (targetYaw - lastYaw > 10) {
        lastYaw += speed;
      } else {
        lastYaw += speed/2;
      }
      if (lastYaw > targetYaw) {
        lastYaw = targetYaw;
      }
    } else if (targetYaw < lastYaw) {
      if (lastYaw - targetYaw > 50) {
        lastYaw -= speed*3;
      } else if (lastYaw - targetYaw > 30) {
        lastYaw -= speed*2;
      } else if (lastYaw - targetYaw > 10) {
        lastYaw -= speed;
      } else {
        lastYaw -= speed/2;
      }
      if (lastYaw < targetYaw) {
        lastYaw = targetYaw;
      }
    }
  }
  yawServo.write(lastYaw);
}

void autoMode() {
  unsigned long current = millis();
  if (current - autoTimer > moveThreshold) {
    moveThreshold = random(500, 1801);
    autoTimer = current;

    autoPitch = random(50, 200);
    autoYaw = random(500, 800);
  }
}

void logCoordinates(int x, int y, int trigger) {
  Serial.print("X: ");
  Serial.println(x);
  Serial.print("Y: ");
  Serial.println(y);
  Serial.print("Trigger: ");
  Serial.println(trigger);
  delay(300);
}
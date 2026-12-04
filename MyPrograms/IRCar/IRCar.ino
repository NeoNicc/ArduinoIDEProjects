#include <IRremote.h>
#include <Servo.h>

const int RECEIVER = 6;
const int PWMA = 11;
const int AIN1 = 12;
const int AIN2 = 13;
const int STBY = 8;

const int MAX_RIGHT = 150;
const int MAX_LEFT = 80;
const int POS_START = 120;
int pos = POS_START;

int speed = 10;
int lastCommand = 0;

IRrecv irrecv(RECEIVER);
decode_results results;

Servo steeringServo;

void translateIR() {
  switch (results.value) {
    case 0xFF629D: 
  Serial.println("UP"); 
  digitalWrite(AIN2, HIGH);
  digitalWrite(AIN1, LOW);
  analogWrite(PWMA, 255);
  lastCommand = 1;
  break;
  case 0xFF22DD: 
    Serial.println("LEFT");   
    if (pos < MAX_RIGHT) {pos += speed;}
    lastCommand = 3;
    break;
  case 0xFF02FD: 
  Serial.println("OK");    
  pos = POS_START;
  brake();
  break;
  case 0xFFC23D: 
    Serial.println("RIGHT");   
    if (pos > MAX_LEFT) {pos -= speed;}
    lastCommand = 4;
  break;
  case 0xFFA857: 
    Serial.println("DOWN");    
    digitalWrite(AIN1, HIGH);
    digitalWrite(AIN2, LOW);
    analogWrite(PWMA, 255);
    lastCommand = 2;
  break;
  case 0xFF9867: Serial.println("2");    break;
  case 0xFFB04F: Serial.println("3");    break;
  case 0xFF6897: Serial.println("1");    break;
  case 0xFF30CF: Serial.println("4");    break;
  case 0xFF18E7: Serial.println("5");    break;
  case 0xFF7A85: Serial.println("6");    break;
  case 0xFF10EF: Serial.println("7");    break;
  case 0xFF38C7: Serial.println("8");    break;
  case 0xFF5AA5: Serial.println("9");    break;
  case 0xFF42BD: Serial.println("*");    break;
  case 0xFF4AB5: Serial.println("0");    break;
  case 0xFF52AD: Serial.println("#");    break;
  case 0xFFFFFFFF: 
  Serial.println(" REPEAT");
  switch (lastCommand)
    {
      case 1: //up
        digitalWrite(AIN2, HIGH);
        digitalWrite(AIN1, LOW);
        analogWrite(PWMA, 255);
      break;
      case 2: //down
        digitalWrite(AIN1, HIGH);
        digitalWrite(AIN2, LOW);
        analogWrite(PWMA, 255);
      break;
      case 3: //left
        if (pos < MAX_RIGHT) {pos += speed;}
      break;
      case 4: //right
        if (pos > MAX_LEFT) {pos -= speed;}
      break;

      default: break;
    }
  
  break;  

  default: 
    Serial.println(" other button   ");

  }
  delay(50);
}

void brake() {
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, LOW);
  analogWrite(PWMA, 0);
}

void setup() {
  Serial.begin(9600);
  delay(100);

  irrecv.enableIRIn();
  steeringServo.write(pos);
  steeringServo.attach(9);

  pinMode(PWMA, OUTPUT);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, HIGH);
}

void loop() {
  if (irrecv.decode(&results)) {
    translateIR();
    steeringServo.write(pos);
    irrecv.resume();
  }
}

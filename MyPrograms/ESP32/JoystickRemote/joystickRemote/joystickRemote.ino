#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

uint8_t broadcastAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

const int JOY_SW_PIN = 32;
const int JOY_X_PIN = 34;
const int JOY_Y_PIN = 35;

typedef struct struct_message {
  int xValue;
  int yValue;
  int click;
} struct_message;

struct_message myData;
esp_now_peer_info_t peerInfo;

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);

  pinMode(JOY_SW_PIN, INPUT_PULLUP);

  WiFi.mode(WIFI_STA);

  esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_LR);

  esp_wifi_set_ps(WIFI_PS_NONE);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing esp-now");
    return;
  }

  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer");
    return;
  }
}

void loop() {
  // put your main code here, to run repeatedly:
  myData.xValue = analogRead(JOY_X_PIN);
  myData.yValue = analogRead(JOY_Y_PIN);
  myData.click = digitalRead(JOY_SW_PIN);

  esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));

  delay(30);
}

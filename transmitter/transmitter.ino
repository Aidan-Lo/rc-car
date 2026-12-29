// RC car - transmitter (remote)
// Arduino Uno + joystick module + nRF24L01 radio
//
// Reads the joystick and sends throttle/steering to the car about
// 50 times a second.
//
// Wiring:
//   nRF24L01: VCC -> 3.3V, GND -> GND, CE -> 9, CSN -> 10,
//             SCK -> 13, MOSI -> 11, MISO -> 12
//   Joystick: +5V -> 5V, GND -> GND, VRx -> A0, VRy -> A1, SW -> 2
//
// Library: RF24 by TMRh20

#include <SPI.h>
#include <RF24.h>

#define JOY_X A0   // left/right -> steering
#define JOY_Y A1   // up/down -> throttle
#define JOY_SW 2   // button -> boost

RF24 radio(9, 10); // CE, CSN
const byte addr[6] = "RCCAR"; // has to match the car

// same layout as the struct in car.ino
struct Data {
  int16_t thr;
  int16_t steer;
  uint8_t boost;
};

int cx, cy;          // joystick resting position, read at startup
const int dead = 30; // deadzone so the car doesn't creep at rest

// converts a raw 0-1023 reading to -255..255 around the center
int readAxis(int pin, int c) {
  int v = analogRead(pin) - c;
  if (abs(v) < dead) return 0;
  if (v > 0) v = map(v, dead, 1023 - c, 0, 255);
  else v = map(v, -c, -dead, -255, 0);
  return constrain(v, -255, 255);
}

void setup() {
  pinMode(JOY_SW, INPUT_PULLUP); // button pulls to GND when pressed
  Serial.begin(9600);

  // don't touch the stick while powering on
  delay(100);
  cx = analogRead(JOY_X);
  cy = analogRead(JOY_Y);

  if (!radio.begin()) {
    Serial.println("radio not found");
    while (1);
  }
  radio.setPALevel(RF24_PA_LOW);
  radio.setDataRate(RF24_250KBPS);
  radio.openWritingPipe(addr);
  radio.stopListening();
}

void loop() {
  Data data;
  data.thr = readAxis(JOY_Y, cy);
  data.steer = readAxis(JOY_X, cx);
  data.boost = !digitalRead(JOY_SW);

  // write() returns false if the car didn't acknowledge
  bool ok = radio.write(&data, sizeof(data));

  Serial.print(data.thr);
  Serial.print(" ");
  Serial.print(data.steer);
  Serial.println(ok ? "" : " fail");

  delay(20);
}

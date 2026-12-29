// RC car - receiver (car side)
// Arduino Uno + L298N motor driver + nRF24L01 radio
//
// Gets throttle/steering packets from the transmitter and drives the two
// DC motors. Steering works by running the left and right wheels at
// different speeds (tank style), so there's no servo.
//
// Wiring:
//   nRF24L01: VCC -> 3.3V, GND -> GND, CE -> 9, CSN -> 10,
//             SCK -> 13, MOSI -> 11, MISO -> 12
//   L298N:    ENA -> 5, IN1 -> 2, IN2 -> 3   (left motor)
//             ENB -> 6, IN3 -> 4, IN4 -> 7   (right motor)
//             GND shared with Uno and battery -
//
// Library: RF24 by TMRh20

#include <SPI.h>
#include <RF24.h>

// motor driver pins (ENA/ENB need PWM pins for speed control)
#define ENA 5
#define IN1 2
#define IN2 3
#define ENB 6
#define IN3 4
#define IN4 7

#define TIMEOUT 500  // ms without a packet before the car stops

RF24 radio(9, 10); // CE, CSN
const byte addr[6] = "RCCAR"; // has to match the transmitter

// same layout as the struct in transmitter.ino
struct Data {
  int16_t thr;    // -255 (back) to 255 (forward)
  int16_t steer;  // -255 (left) to 255 (right)
  uint8_t boost;  // 1 while joystick button is held
};
Data data;

unsigned long lastRecv = 0;

// spd from -255 to 255, sign sets direction
void setMotor(int en, int a, int b, int spd) {
  spd = constrain(spd, -255, 255);
  digitalWrite(a, spd > 0);
  digitalWrite(b, spd < 0);  // both LOW = coast
  analogWrite(en, abs(spd));
}

void drive(int l, int r) {
  setMotor(ENA, IN1, IN2, l);
  setMotor(ENB, IN3, IN4, r);
}

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  drive(0, 0);

  Serial.begin(9600);
  if (!radio.begin()) {
    Serial.println("radio not found");
    while (1);  // don't drive without a radio
  }
  radio.setPALevel(RF24_PA_LOW);    // fine indoors, use HIGH for more range
  radio.setDataRate(RF24_250KBPS);  // lowest rate = best range
  radio.openReadingPipe(1, addr);
  radio.startListening();
}

void loop() {
  if (radio.available()) {
    radio.read(&data, sizeof(data));
    lastRecv = millis();

    // limit speed unless boost is held
    int maxSpd = data.boost ? 255 : 180;

    // mix throttle + steering into left/right wheel speeds
    int l = constrain(data.thr + data.steer, -255, 255);
    int r = constrain(data.thr - data.steer, -255, 255);
    l = map(l, -255, 255, -maxSpd, maxSpd);
    r = map(r, -255, 255, -maxSpd, maxSpd);
    drive(l, r);

    Serial.print(l);
    Serial.print(" ");
    Serial.println(r);
  }

  // failsafe: stop if the remote is off or out of range
  if (millis() - lastRecv > TIMEOUT) drive(0, 0);
}

# RC car

Arduino RC car with a homemade joystick remote. Both sides run on an Arduino Uno (ATmega328P) and talk over nRF24L01 2.4 GHz radios. The car uses an L298N to drive two DC motors and steers by running the wheels at different speeds.

## Parts

**Car**
- Arduino Uno
- L298N motor driver
- 2WD chassis with 2 DC gear motors and a caster
- nRF24L01 module
- Battery for the motors (7-12V) and one for the Uno

**Remote**
- Arduino Uno
- Joystick module (KY-023)
- nRF24L01 module

## Wiring

### nRF24L01 (same on both boards)
| nRF24L01 | Uno |
|---|---|
| VCC | 3.3V |
| GND | GND |
| CE | D9 |
| CSN | D10 |
| SCK | D13 |
| MOSI | D11 |
| MISO | D12 |

The nRF24 is 3.3V only. A 10 uF capacitor across VCC/GND helps a lot if it drops packets.

### L298N (car)
| L298N | Uno |
|---|---|
| ENA | D5 |
| IN1 | D2 |
| IN2 | D3 |
| ENB | D6 |
| IN3 | D4 |
| IN4 | D7 |
| GND | GND |

Take the jumpers off ENA/ENB so the PWM pins control speed. Left motor on OUT1/OUT2, right motor on OUT3/OUT4. The battery, L298N and Uno all need a common ground.

### Joystick (remote)
| Joystick | Uno |
|---|---|
| +5V | 5V |
| GND | GND |
| VRx | A0 |
| VRy | A1 |
| SW | D2 |

## How it works

The remote reads the joystick, takes off a small deadzone, scales each axis to -255..255 and sends it as a small struct:

```cpp
struct Data {
  int16_t thr;    // forward/back
  int16_t steer;  // left/right
  uint8_t boost;  // button held
};
```

The car mixes the two values into wheel speeds:

```
left  = thr + steer
right = thr - steer
```

Speed is capped at 180/255 unless the joystick button is held. If no packet arrives for 500 ms the car stops, so it won't run off if the remote dies or goes out of range.

## Setup

1. Install the **RF24** library (by TMRh20) from the Library Manager.
2. Upload `transmitter/transmitter.ino` to the remote Uno.
3. Upload `car/car.ino` to the car Uno.
4. Power the remote with the stick centered (it reads the center position at startup).

## Troubleshooting

- **"radio not found"**: check the SPI wiring and that the module is on 3.3V.
- **Transmitter prints "fail"**: car is off, out of range, or the addresses don't match.
- **A wheel spins backwards**: swap that motor's two wires on the L298N.
- **Car creeps when the stick is centered**: increase `dead` in `transmitter.ino`.

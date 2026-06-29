# Arduino Optical Communication System

A full-duplex serial communication system built with Arduino that transmits data using a **white LED** and receives it using a **photoresistor**, developed as a final project for the Computer Systems Architecture course.

## How It Works

Data is encoded as light pulses from a TX LED and decoded on the receiver side via analog light sensing. A custom framing protocol (STX/ETX) ensures reliable packet transmission.

```
[Sender Arduino] ──LED light──▶ [Photoresistor] ──▶ [Receiver Arduino]
```

## Features

- Optical serial communication (LED transmitter + photoresistor receiver)
- Custom framing protocol with STX/ETX delimiters
- Button & tilt switch state transmission
- Potentiometer value mapped to 0–7 and displayed on a **7-segment display**
- Joystick analog input controlling **fan motor speed** via PWM (D10)
- Non-blocking state machine design using `millis()` (no `delay()`)

## Hardware Components

| Component         | Arduino Pin |
|-------------------|-------------|
| Push Button       | D2          |
| Buzzer (output)   | D4          |
| Tilt Switch       | D5          |
| LED output        | D6          |
| TX LED            | D3          |
| Fan Motor (PWM)   | D10         |
| Photoresistor     | A0          |
| Potentiometer     | A1          |
| Joystick          | A3          |
| 7-Segment Display | D7–D9, A5, D11–D13 |

## Protocol

Each transmission packet is framed as:

```
[STX] [Button] [Tilt] [Pot] [JoyX] [0x00] [0x00] [0x00] [ETX]
```

- `STX = 0x70`, `ETX = 0x71`
- Transmitted bit-by-bit at 200ms intervals using the TX LED
- Received via 10-sample majority voting to reduce noise

## Software Design

- `readInputs()` — samples all sensors each loop
- `txChar()` — state machine that sends one bit per interval via LED
- `rxChar()` — state machine that samples the photoresistor and reconstructs bytes
- `writeOutputs()` — drives buzzer, LED, 7-segment, and fan based on received data

## Course

**Computer Systems Architecture** — Arduino embedded systems project

## License

MIT

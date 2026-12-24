# Glass Cleaning Robot

Robot for cleaning glass, with drive motors and a propeller controlled from a web page.

**Board:** ESP32 Dev Module

## Photos

![Glass Cleaning Robot photo](images/photo.png)

## Circuit diagram

![Glass Cleaning Robot circuit diagram](images/circuit.png)

## How it works

- Buttons on the page drive the robot in four directions.
- A slider sets the speed of the brushless motor and propeller through an ESC.
- The page includes an ESC calibration step.

## Wiring

| Part | Part pin | GPIO |
|---|---|---|
| Motor driver | IN1 | 23 |
| Motor driver | IN2 | 22 |
| Motor driver | IN3 | 21 |
| Motor driver | IN4 | 19 |
| Brushless ESC | Signal | 18 |

Also connect power and ground for every part.

## Libraries

Use the esp32 board package by Espressif, version 3.x.

Install these from the Arduino Library Manager:

- ESP Async WebServer (ESP32Async)
- Async TCP (ESP32Async)
- ESP32Servo

## Setup

1. Open [`glass-cleaning-robot.ino`](glass-cleaning-robot.ino) in the Arduino IDE and choose the board.
2. Replace these values in the code with your own:
   - `YOUR_WIFI_NAME`
   - `YOUR_WIFI_PASSWORD`
3. Upload the sketch and open the Serial Monitor to check that it starts.

## Notes

- Remove the propeller before calibrating the ESC.
- Use a safety rope when testing on a window.

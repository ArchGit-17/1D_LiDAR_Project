# 1D LiDAR: A Laser Distance Meter

A handheld distance meter built with an ESP32. A VL53L0X time-of-flight sensor measures the distance, a 1.3" OLED shows it, and a red 650 nm laser dot shows where the sensor is pointing. Built as a first-year B.Tech Engineering Physics project.

![OLED showing the 1D LIDAR screen](images/oled_working.jpg)

## How it works

The sensor sends out a short pulse of infrared light and times how long the reflection takes to return. Light travels to the target and back, so the distance is

```
d = c * t / 2
```

For a target 1 m away the round trip takes only about 6.7 ns, so the sensor chip does the timing itself and sends the finished distance to the ESP32 over I2C. The physics behind it (energy bands, the p-n junction, LED and photodiode, laser action, diffraction) is explained in the [project report](docs/1D_LiDAR_Project_Report.pdf).

## Features

- Live distance on the OLED, averaged over the last 5 readings
- Units: cm, m or mm
- Red aiming laser, switched on and off with a button
- Status line: OK, OUT OF RANGE, TOO CLOSE or SENSOR ERROR
- Distance also printed to the Serial Monitor (115200 baud)

## Hardware

| Part | Notes |
|---|---|
| ESP32 38-pin development board | ESP32 Dev Module |
| VL53L0X ToF sensor (GY-530 board) | I2C address 0x29 |
| 1.3" 128x64 I2C OLED | usually SH1106, address 0x3C |
| 650 nm red laser module (HW-493) | visible aiming dot only |
| 2 push buttons | one is optional |
| Breadboard and jumper wires | |

## Wiring

| ESP32 pin | Connects to |
|---|---|
| 3V3 | Sensor VIN, OLED VCC |
| GND | Sensor GND, OLED GND, laser module -, one leg of each button |
| G21 (SDA) | Sensor SDA, OLED SDA |
| G22 (SCL) | Sensor SCL, OLED SCK |
| G18 | Laser module S |
| G4 | Laser button, other leg to GND |
| G19 | Unit button (optional), other leg to GND |

Notes:
- Use **3V3**, not 5V, for the sensor and OLED.
- The laser module's middle pin is left unconnected.
- The buttons need no resistor. The code uses the ESP32's internal pull-ups.
- Wire each button between its GPIO pin and GND, on opposite sides of the button.

![Breadboard wiring](images/breadboard_wiring.jpg)

## Build and upload

1. Install the Arduino IDE (2.x) and add ESP32 board support (Boards Manager, search `esp32` by Espressif).
2. In Library Manager, install **U8g2** and **Adafruit VL53L0X**.
3. Open `code/distance_meter/distance_meter.ino`.
4. Select **ESP32 Dev Module** and your COM port, then click Upload. If it stays on "Connecting...", hold the BOOT button until it starts.

If the screen is blank or shifted, change `OLED_IS_SH1106` at the top of the sketch (1 for SH1106, 0 for SSD1306).

## Controls

| Button | Action |
|---|---|
| G4 | Laser on / off |
| G19 | Change unit (cm, m, mm) |

## Performance

The VL53L0X datasheet quotes about 3% accuracy in its default mode, indoors, on a white target. The working range is up to roughly 2 m, shorter for dark targets and in bright sunlight. Glass and mirrors can give wrong readings. The test plan and expected values are in the report.

## Roadmap

- 3D-printed enclosure
- Battery power (18650 cell with a TP4056 charging board and a 5 V boost converter)
- Mount the sensor on a servo to scan a 2D outline

## Safety

Never point the laser at anyone's eyes. Keep lithium cells away from short circuits and reverse connections.

## Documents

- [Project report (PDF)](docs/1D_LiDAR_Project_Report.pdf)
- [Project report (Word)](docs/1D_LiDAR_Project_Report.docx)

## License

MIT. See [LICENSE](LICENSE).

Author: [Your name]

# 3D-Printed-3feet-Humanoid-Robot
A 3D printed 3 feet Robot that can move Forward, Backward, Left Turn and Right Turn. It have 2 OLED Display in its eyes and 1 Matrix LED to show 12 expressions and the complete robot will work with the help of Wi-Fi by using its own Hotspot (in its ESP32)


# ESP32 Expressive Robot 🤖

An advanced ESP32-powered robotic face and movement platform featuring animated OLED eyes, LED matrix mouth expressions, motor control, servo mechanisms, and a responsive web-based control panel.

The robot creates realistic facial expressions using two OLED displays and a MAX7219 LED matrix while allowing wireless control directly from a smartphone or computer through Wi-Fi.

---

## Features

### Facial Expression System

The robot supports **12 unique facial expressions**:

| Expression | Description                  |
| ---------- | ---------------------------- |
| Normal     | Neutral face                 |
| Happy      | Smiling expression           |
| Sad        | Depressed expression         |
| Angry      | Aggressive eyebrows and eyes |
| Surprised  | Wide open eyes and mouth     |
| Sleepy     | Half-closed eyes             |
| Blink      | Closed-eye blink animation   |
| Nervous    | Animated shaking eyes        |
| Look Left  | Eyes looking left            |
| Look Right | Eyes looking right           |
| Laugh      | Laughing face                |
| Cry        | Tears with sad expression    |

---

### Animated Eye System

The robot uses:

* 2 × SSD1306 OLED Displays (128×64)
* Realistic eye rendering
* Iris and pupil simulation
* Dynamic eyelids
* Blinking animation
* Directional eye movement
* Emotional eye expressions

---

### LED Matrix Mouth

Uses a MAX7219 8×8 LED Matrix for:

* Smile
* Sad mouth
* Open mouth
* Angry mouth
* Laughing mouth
* Crying mouth
* Nervous mouth
* Direction indicators
* Blink mouth patterns

---

### Robot Movement

Web-controlled differential drive movement:

* Forward
* Backward
* Left
* Right
* Stop

Motor control is implemented through H-Bridge driver outputs.

---

### Servo Control

Includes support for two servo motors:

* Real-time slider control
* Position memory
* Automatic restoration after reboot
* Persistent storage using ESP32 Preferences

Servo positions remain saved even after power cycling.

---

### Wi-Fi Web Control

The ESP32 creates its own Wi-Fi Access Point.

Default Credentials:

SSID:
ESP32_Robot

Password:
12345678

After connecting:

1. Connect phone or laptop to ESP32_Robot
2. Open browser
3. Navigate to:

http://192.168.4.1

The control dashboard provides:

* Movement controls
* Expression controls
* Servo sliders
* Touch-friendly interface
* Mobile compatibility

---

## Hardware Requirements

### Main Components

* ESP32 Development Board
* 2 × SSD1306 OLED Displays (128×64)
* MAX7219 8×8 LED Matrix
* 2 × Servo Motors
* Motor Driver Module (L298N / Similar)
* DC Gear Motors
* Robot Chassis
* Battery Pack

---

## Pin Configuration

### Motors

| Function | GPIO |
| -------- | ---- |
| IN1      | 26   |
| IN2      | 27   |
| IN3      | 14   |
| IN4      | 13   |
| ENA      | 25   |
| ENB      | 33   |

### Servos

| Servo   | GPIO |
| ------- | ---- |
| Servo 1 | 32   |
| Servo 2 | 4    |

### OLED Display #1

| Signal | GPIO |
| ------ | ---- |
| SDA    | 21   |
| SCL    | 22   |

Address:
0x3C

### OLED Display #2

| Signal | GPIO |
| ------ | ---- |
| SDA    | 18   |
| SCL    | 19   |

Address:
0x3D

### MAX7219 Matrix

| Signal | GPIO |
| ------ | ---- |
| DIN    | 23   |
| CLK    | 5    |
| CS     | 15   |

---

## Required Libraries

Install the following Arduino libraries:

### Core Libraries

* WiFi
* WebServer
* Wire
* SPI

### External Libraries

* Adafruit GFX
* Adafruit SSD1306
* MD_MAX72XX
* ESP32Servo

Install via Arduino Library Manager.

---

## Installation

1. Clone the repository

```bash
git clone https://github.com/yourusername/ESP32-Expressive-Robot.git
```

2. Open the `.ino` file in Arduino IDE

3. Install all required libraries

4. Select your ESP32 board

5. Upload the code

6. Connect to:

```
ESP32_Robot
Password: 12345678
```

7. Open:

```
http://192.168.4.1
```

---

## Software Architecture

### Main Modules

#### Display Engine

Handles:

* OLED eye rendering
* Emotional expressions
* Eye movement
* Blinking

#### Mouth Engine

Handles:

* MAX7219 patterns
* Mouth animation
* Expression synchronization

#### Motion Engine

Handles:

* Motor direction control
* Safety timeout
* Movement commands

#### Servo Engine

Handles:

* Servo positioning
* Persistent storage
* Position restoration

#### Web Interface

Handles:

* Mobile dashboard
* HTTP requests
* Real-time control

---

## Safety Features

### Motor Fail-Safe

If communication stops:

* Robot automatically stops
* Prevents runaway movement

### Servo Position Recovery

Servo positions are:

* Stored in flash memory
* Restored automatically after reboot

### Expression Refresh System

Provides:

* Automatic blinking
* Smooth updates
* Continuous nervous animation

---

## Future Improvements

* Voice control
* Bluetooth control
* Speech synthesis
* Camera integration
* Face tracking
* AI emotion engine
* Mobile app
* Gesture recognition
* Battery monitoring
* OTA updates

---

## Project Applications

* Educational robotics
* STEM learning
* Human-robot interaction research
* Robotics competitions
* AI companion robots
* Interactive exhibits
* Smart assistant platforms

---

## Author

Developed using ESP32, OLED displays, MAX7219 LED matrix, and custom web-control architecture for expressive robotics applications.

---

## License

This project is released under the MIT License.

Feel free to use, modify, and distribute it for personal or commercial projects.

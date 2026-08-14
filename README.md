Here is a clean, well-structured `README.md` tailored specifically to your **Warehouse Delivery Rover** project code.

---

# 🤖 Autonomous Warehouse Delivery Rover

An Arduino/ESP32-based autonomous line-following warehouse delivery robot. The rover uses a 5-channel IR array for navigation, ultrasonic sensors for front obstacle avoidance and automated conveyor loading/unloading, an SSD1306 OLED display for real-time telemetry, and I2C master-slave communication to control drive motors.

---

## 📌 Project Overview

This project implements an automated guided vehicle (AGV) designed for smart warehouse logistics. The master controller negotiates line navigation via a 5-sensor array, manages alternating **Loading** and **Unloading** workflows at designated line intersections, coordinates conveyor belt action with distance feedback, and executes autonomous U-turns to complete delivery loops.

---

## 📂 Project Structure

```
├── Warehouse_Delivery_Robot - Code.ino          # Main master controller source code (ESP32 / Arduino)
├── WarehouseDeliveryRobot - Report.pdf          # Project documentation
├── README.md                            


```

---

## 🚀 Features

* **5-Channel Line Following:** Dynamic steering algorithm using 5 IR sensors supporting normal line tracking and high-speed sharp turns.
* **Smart Conveyor Automation:** Ultrasonic distance feedback detects when dynamic cargo loading (<=15cm) or unloading (>42cm) is complete.
* **Safety Timeout Mechanism:** Non-blocking 10-second safety timeout prevents the rover from getting stuck infinitely during load/unload cycles.
* **Front Obstacle Avoidance:** Real-time distance measurement using a front ultrasonic sensor triggers immediate motor braking and buzzer alarms when obstacles are within 15cm.
* **I2C Motor Bus Architecture:** Offloads motor control commands over I2C (`Address: 0x08`) to a secondary motor driver slave (e.g., Arduino Uno).
* **Live OLED Telemetry:** Real-time display updates for IR array logic, intersection counters, distance metrics, and current system actions.

---

## 🛠 Hardware Architecture

### Master Microcontroller & Peripherals

* **Main Controller:** ESP32 / ESP8266 or Arduino Master
* **Display:** 0.96" I2C SSD1306 OLED Display (`0x3C`)
* **Motor Slave:** Arduino Uno (`0x08`)
* **IR Sensors:** 5-Channel Digital Line Sensor Array
* **Ultrasonic Sensors:** 2x HC-SR04 (Front Obstacle & Conveyor Belt Load Detection)
* **Alert System:** Active Piezo Buzzer

---

## 📌 Pin Mapping

| Peripheral | Component Pin | Master Pin (ESP32) |
| --- | --- | --- |
| **OLED Display** | SDA / SCL | Default I2C Pins |
| **IR Array** | Far Left / Left / Center / Right / Far Right | Pins 15, 19, 16, 5, 18 |
| **Front Ultrasonic** | Trig / Echo | Pins 32, 33 |
| **Conveyor Ultrasonic** | Trig / Echo | Pins 26, 27 |
| **Buzzer** | Signal | Pin 25 |

---

## 🤖 System Logic & Workflow

1. **Forward Tracking:** Follows black/white line paths using 5 digital IR state inputs.
2. **Intersection Detection:** Detecting all 5 IR sensors high signals an intersection milestone:
* **Odd Intersections (1, 3, 5...):** Enters **Loading Mode** (Conveyor runs backward until item triggers target proximity).
* **Even Intersections (2, 4, 6...):** Enters **Unloading Mode** (Conveyor runs forward until item exits target distance).


3. **U-Turn Sequence:** Performs a 180° rotation post-conveyor sequence until the center IR sensor re-locks onto the track line.
4. **Safety Interrupt:** Front Ultrasonic sensor continuously checks for path blockage (< 15cm), overriding all move commands until cleared.

---

## ⚙️ Software Dependencies

Install the following libraries via the Arduino IDE Library Manager before compiling:

* `Wire.h` (Built-in I2C)
* `Adafruit_GFX.h`
* `Adafruit_SSD1306.h`

---

## 🛠 Installation & Setup

1. **Clone the repository:**
```bash
git clone https://github.com/aicp8921/Warehouse_Delivery_Robot.git

```


2. **Open Code:**
Launch `Warehouse_Rover.ino` in the Arduino IDE.
3. **Select Board & Port:**
Choose your ESP32 or targeted board under **Tools > Board** and select your serial port.
4. **Upload Firmware:**
Compile and upload the sketch to the master controller board.

---

## 🔮 Future Improvements

* Incorporate PID control for smoother high-speed line centering.
* Integrate RFID tags at intersections for site-specific station identification rather than raw loop counters.
* Add ESP-NOW / MQTT wireless connectivity for remote fleet management dashboards.

---

## 👨‍💻 Author

**Abdulla Ishaq**

---

## 📄 License

This project is open-source and intended for educational and learning purposes.

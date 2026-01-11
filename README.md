# PixelWiFi.

PixelWiFi is a beautiful and powerful WiFi-based WS2812B LED controller built using the ESP8266.
It allows you to control addressable RGB LEDs wirelessly through a modern, mobile-friendly web interface.
No mobile app is required — any device with a web browser can control the LEDs.

---

## ✨ Features

- WiFi control using ESP8266 NodeMCU
- Built-in web server (no internet required)
- Beautiful and responsive web UI
- Color picker for WS2812B LEDs
- Brightness control
- Multiple lighting effects
- Works on mobile, tablet, and PC
- Easy to customize and extend

---

## 🧠 How It Works

1. ESP8266 starts a WiFi Access Point or connects to a router
2. A web server runs inside the ESP8266
3. User opens the ESP8266 IP address in a browser
4. Web UI sends commands to ESP8266
5. ESP8266 controls WS2812B LEDs in real time

---

## 🔧 Hardware Required

- ESP8266 NodeMCU (ESP-12E / ESP-12F)
- WS2812B LED strip / ring
- 5V external power supply (important)
- 470Ω resistor (data line protection)
- 1000µF capacitor (between 5V and GND)
- Jumper wires

---

## 🔌 Pin Connections

| WS2812B Pin | ESP8266 Pin |
|------------|-------------|
| DIN        | D4 (GPIO2)  |
| VCC        | 5V (External Supply) |
| GND        | GND (Common Ground) |

⚠️ **Important Notes**
- Do NOT power WS2812B from ESP8266 3.3V
- Always use a common ground between ESP8266 and LED power supply

---

## 🧩 Software Requirements

- Arduino IDE or ArduinoDroid
- ESP8266 Board Package
- Required Libraries:
  - ESP8266WiFi
  - ESP8266WebServer
  - Adafruit NeoPixel

---

## 🚀 Getting Started

1. Clone or download this repository
2. Open the `.ino` file in Arduino IDE
3. Install required libraries
4. Select correct ESP8266 board and port
5. Upload the code to ESP8266
6. Power the board
7. Connect to the WiFi shown in Serial Monitor
8. Open the IP address in a web browser
9. Control your LEDs 🎉

---

## 📁 Project Structure

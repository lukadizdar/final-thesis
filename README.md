# IoT Temperature & Humidity Monitor

A full-stack IoT system that reads temperature and humidity from an SHTC3 sensor using an STM32F429 Discovery board, sends data over Wi-Fi (via ESP32), stores it in MongoDB, and displays it on a web dashboard.

## Architecture

```
STM32F429 + SHTC3 sensor
        ↓ UART
      ESP32 (Wi-Fi)
        ↓ TCP
  Python Socket Server → MongoDB
        ↑ HTTP
  Flask Web App ← Browser
```

## Hardware

- **Board:** STM32F429I-Discovery (ARM Cortex-M4, 180 MHz)
- **Display:** 240×320 ILI9341 TFT with STMPE811 touchscreen
- **Sensor:** SHTC3 (I2C) — temperature & humidity
- **Wi-Fi:** ESP32 module via UART (AT commands)

## Firmware (`Zavrsni_F429/`)

Written in C using STM32 HAL and LVGL (v8) for the touchscreen GUI.

**Setup flow (touchscreen UI):**
1. Scans available Wi-Fi networks
2. User selects network and enters password
3. User enters the server IP address
4. Connects to the TCP server via ESP32

**Sensor phase:**
- Periodically reads SHTC3 over I2C
- Sends `temperature!humidity` strings to the server
- Displays live readings on the TFT screen

**Built with:** STM32CubeIDE (Eclipse CDT + GCC ARM)

## Backend (`servers/`)

**Socket server** (`server.py`, port 5500):
- Receives sensor data from ESP32 over TCP
- Parses and stores readings in MongoDB

**Web server** (`app.py`):
- Serves a dashboard with live readings, charts, and statistics
- REST API: `/api/live_readings`, `/api/statistics`
- Uses Chart.js for data visualization

### Requirements

- Python 3.12+
- MongoDB running on localhost
- Dependencies: Flask, PyMongo, Gunicorn

### Running

```bash
cd servers
python server.py        # start TCP socket server
python app.py           # start web dashboard
```

## Tech Stack

| Layer | Tech |
|-------|------|
| MCU firmware | C, STM32 HAL, LVGL |
| Wireless | ESP32 (AT commands over UART) |
| Backend | Python, Flask, Socket API |
| Database | MongoDB |
| Frontend | HTML/CSS/JS, Chart.js |

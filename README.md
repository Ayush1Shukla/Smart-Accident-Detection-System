# Smart Accident Detection & Emergency Alert System

An Arduino-based IoT prototype using an **MPU6050**, **NEO-6M GPS**, and a **Python + Telegram Bot bridge**. The Arduino reports a possible accident over USB serial; the Python application running on a laptop reads the event and sends a Telegram alert.

## Hardware setup photos

The following photos were provided for the project repository and are included as hardware-setup reference images.

![Hardware setup 1](images/hardware-setup-1.webp)

![Hardware setup 2](images/hardware-setup-2.webp)


> **Important source-code note:** The Python program in `Python/telegram_alert.py` is a cleaned and credential-safe version based on the Python file you supplied. The supplied Python code used laptop IP geolocation, which is not the same as the NEO-6M's GPS location. This package therefore uses GPS coordinates only when the Arduino serial line includes them. The Arduino sketch in `Arduino/` is a clearly labelled reference implementation because your original `.ino` file was not included in the upload.

> **Safety notice:** This is an educational prototype, not a certified vehicle safety system. Do not rely on it as the sole means of emergency communication. Thresholds need calibration and extensive testing.

## System architecture

```mermaid
flowchart LR
  A[MPU6050] --> C[Arduino UNO]
  B[NEO-6M GPS] --> C
  C -->|USB serial| D[Python on laptop]
  D -->|Telegram Bot API / Internet| E[Telegram emergency chat]
  F[Cancel button + buzzer] <--> C
```

## Components

| Component | Purpose |
|---|---|
| Arduino UNO | Reads sensors and manages event logic |
| MPU6050 | Acceleration and orientation sensing |
| NEO-6M GPS | Vehicle location coordinates |
| Buzzer | Local warning during cancellation window |
| Push button | Cancels a false alarm |
| Laptop | Runs the Python serial listener |
| Telegram Bot | Delivers emergency notification |

## Pin connections for the reference firmware

| Module | Module pin | Arduino UNO |
|---|---|---|
| MPU6050 | SDA | A4 |
| MPU6050 | SCL | A5 |
| MPU6050 | GND | GND |
| MPU6050 | VCC | According to breakout-board specification |
| NEO-6M | TX | D4 (SoftwareSerial RX) |
| NEO-6M | RX | D3 (SoftwareSerial TX; level-shift if required) |
| Buzzer | + / - | D8 / GND |
| Cancel button | terminals | D7 / GND |

**Electrical caution:** Verify voltage requirements for the exact breakout boards. A bare 3.3 V module may need level shifting. Do not power a high-current buzzer directly from an Arduino GPIO; use a suitable driver.

## Setup

### 1. Arduino

1. Install Arduino IDE.
2. Install these libraries using Library Manager:
   - Adafruit MPU6050
   - Adafruit Unified Sensor
   - TinyGPSPlus
3. Open `Arduino/accident_detection_reference.ino`.
4. Select Arduino UNO and the correct COM port.
5. Upload the sketch.
6. Close Serial Monitor before starting Python.

The reference sketch sends this CSV protocol after the cancellation countdown:

```text
ACCIDENT,latitude,longitude,acceleration_g,tilt_degrees
```

If GPS has no valid fix, it sends `0.000000,0.000000`. The Python application will report that the GPS fix is unavailable.

### 2. Python Telegram bridge

From the repository root, create a virtual environment:

```powershell
py -m venv .venv
.venv\Scripts\Activate.ps1
pip install -r Python/requirements.txt
```

Copy `.env.example` to `.env`, then set your **new** Telegram bot token, chat ID, and Arduino COM port:

```env
TELEGRAM_BOT_TOKEN=your_new_token
TELEGRAM_CHAT_ID=your_chat_id
SERIAL_PORT=COM16
SERIAL_BAUD=9600
ALERT_COOLDOWN_SECONDS=15
```

Run:

```powershell
python Python/telegram_alert.py
```

Keep the Arduino connected by USB and the laptop online. The Telegram bot must be able to message the configured chat (start the bot first if required).

## Security: rotate the exposed token

The Python file you uploaded contained a hardcoded Telegram bot token. Treat it as compromised:
1. Open Telegram and contact `@BotFather`.
2. Revoke the exposed token and generate a new one.
3. Put the new token only in your local `.env` file.
4. Never commit `.env`, screenshots of tokens, or private chat identifiers.

The provided Python code reads credentials from `.env`; `.gitignore` excludes it from Git.

## About your uploaded Python code

Your uploaded script:
- Opens `COM16` at 9600 baud.
- Looks for the text `ACCIDENT` in serial data.
- Applies a 15-second alert cooldown.
- Sends a Telegram message.
- Previously fetched approximate location from the laptop's public IP using `ip-api.com`.

**IP geolocation is not vehicle GPS.** The revised script no longer uses IP location as a substitute. It expects latitude and longitude in the Arduino serial event. If the Arduino sends only the word `ACCIDENT`, it still sends an alert but clearly states that GPS coordinates were not included.

## Testing checklist

- [ ] Confirm MPU6050 is detected over I2C.
- [ ] Confirm NEO-6M gets a valid GPS fix outdoors.
- [ ] Confirm Arduino prints `READY`.
- [ ] Confirm Python opens the correct COM port.
- [ ] Confirm a test event produces a Telegram message.
- [ ] Confirm the Google Maps link matches the GPS coordinates.
- [ ] Confirm the cancel button prevents the event from being sent.
- [ ] Confirm `.env` is not staged or pushed to GitHub.

## Limitations and future work

- Telegram alert delivery requires the laptop, USB connection, and internet.
- GPS can take time to acquire a fix and may fail indoors.
- Impact/tilt thresholds are starting values, not validated crash-detection criteria.
- Improve detection with calibration, filtering, mounting tests, and false-positive analysis.
- A standalone cellular module can remove the laptop dependency, but needs a correctly designed power supply and network coverage.

## Repository structure

```text
Smart-Accident-Detection-System/
├── Arduino/
│   └── accident_detection_reference.ino
├── Python/
│   ├── telegram_alert.py
│   └── requirements.txt
├── docs/
│   └── uploaded_python_source_sanitized.py.txt
├── images/
├── .env.example
├── .gitignore
├── LICENSE
└── README.md
```

## License

MIT.
import os
import time
import serial
import requests
from dotenv import load_dotenv

ROOT_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
load_dotenv(os.path.join(ROOT_DIR, ".env"))

BOT_TOKEN = os.getenv("TELEGRAM_BOT_TOKEN")
CHAT_ID = os.getenv("TELEGRAM_CHAT_ID")
SERIAL_PORT = os.getenv("SERIAL_PORT", "COM16")
SERIAL_BAUD = int(os.getenv("SERIAL_BAUD", "9600"))
ALERT_COOLDOWN_SECONDS = int(os.getenv("ALERT_COOLDOWN_SECONDS", "15"))

if not BOT_TOKEN or not CHAT_ID:
    raise SystemExit(
        "Missing TELEGRAM_BOT_TOKEN or TELEGRAM_CHAT_ID. "
        "Copy .env.example to .env and configure your bot credentials."
    )

TELEGRAM_URL = f"https://api.telegram.org/bot{BOT_TOKEN}/sendMessage"
last_sent = 0.0


def send_telegram(message: str) -> None:
    response = requests.post(
        TELEGRAM_URL,
        data={"chat_id": CHAT_ID, "text": message, "disable_web_page_preview": False},
        timeout=15,
    )
    response.raise_for_status()
    payload = response.json()
    if not payload.get("ok"):
        raise RuntimeError(f"Telegram API returned an unsuccessful response: {payload}")


def build_alert(parts: list[str]) -> str:
    # Preferred GPS-aware protocol:
    # ACCIDENT,latitude,longitude,acceleration_g,tilt_degrees
    if len(parts) >= 3:
        try:
            lat = float(parts[1])
            lon = float(parts[2])
            if lat == 0.0 and lon == 0.0:
                location = "GPS fix unavailable (NEO-6M has not supplied valid coordinates)."
            elif -90 <= lat <= 90 and -180 <= lon <= 180:
                location = (
                    f"GPS latitude: {lat:.6f}\n"
                    f"GPS longitude: {lon:.6f}\n"
                    f"Map: https://www.google.com/maps?q={lat:.6f},{lon:.6f}"
                )
            else:
                location = "GPS coordinates were outside valid latitude/longitude ranges."
        except ValueError:
            location = "GPS coordinates were not numeric or were unavailable."
    else:
        # Backward compatibility with the uploaded sketch's simple ACCIDENT keyword.
        # Do not substitute laptop IP geolocation: it is not the vehicle's GPS position.
        location = (
            "GPS coordinates were not included in the Arduino serial message. "
            "Upload the GPS-aware firmware in Arduino/ to send coordinates."
        )

    extra = []
    if len(parts) >= 4:
        extra.append(f"Acceleration magnitude: {parts[3]} g")
    if len(parts) >= 5:
        extra.append(f"Estimated tilt: {parts[4]} degrees")

    details = "\n".join(extra)
    return (
        "🚨 ACCIDENT DETECTED! 🚨\n\n"
        "The prototype reported a possible accident event.\n\n"
        f"{location}"
        + (f"\n\n{details}" if details else "")
        + "\n\nPlease verify the situation and contact the person if needed."
    )


def handle_serial_line(line: str) -> None:
    global last_sent
    print("Received:", line)

    if "ACCIDENT" not in line.upper():
        return

    now = time.time()
    if now - last_sent < ALERT_COOLDOWN_SECONDS:
        print("Alert skipped: cooldown is active.")
        return

    parts = [part.strip() for part in line.split(",")]
    message = build_alert(parts)
    send_telegram(message)
    last_sent = now
    print("Telegram Sent!")


def main() -> None:
    print(f"Connecting to Arduino on {SERIAL_PORT} at {SERIAL_BAUD} baud...")
    while True:
        try:
            with serial.Serial(SERIAL_PORT, SERIAL_BAUD, timeout=1) as ser:
                time.sleep(2)  # Arduino may reset when serial port opens.
                print("System Ready - listening for ACCIDENT events. Ctrl+C to stop.")
                while True:
                    raw = ser.readline()
                    if raw:
                        line = raw.decode("utf-8", errors="replace").strip()
                        if line:
                            handle_serial_line(line)
        except serial.SerialException as exc:
            print(f"Serial connection error: {exc}")
            print("Check the COM port, USB cable, and close Arduino Serial Monitor.")
            time.sleep(5)
        except requests.RequestException as exc:
            print(f"Telegram/network error: {exc}")
            time.sleep(3)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\nStopped by user.")

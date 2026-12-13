
import serial
import csv
import os
from datetime import datetime

SERIAL_PORT = "COM4"
BAUD_RATE = 115200

FOLDER = "DATASET"
FILE = os.path.join(FOLDER, "dataset.csv")

os.makedirs(FOLDER, exist_ok=True)

headers = [
    "timestamp",
    "supply_voltage",
    "supply_current",
    "supply_power",
    "load_voltage",
    "load_current",
    "load_power",
    "current_difference",
    "rule_status",
    "actual_label"
]

if not os.path.exists(FILE):
    with open(FILE, "w", newline="") as f:
        csv.writer(f).writerow(headers)

print("AI ENERGY DATA LOGGER")
print("Connecting to ESP32...")

try:
    ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=2)
    print("Connected. Collecting readings. Ctrl+C to stop.")

    while True:
        line = ser.readline().decode(
            "utf-8", errors="ignore"
        ).strip()

        if not line.startswith("DATA,"):
            continue

        parts = line.split(",")

        if len(parts) != 9:
            print("Invalid data:", line)
            continue

        values = parts[1:]

        try:
            measurements = [float(v) for v in values]
        except ValueError:
            print("Invalid measurement:", line)
            continue

        row = [
            datetime.now().isoformat(),
            *measurements,
            ""  # Add verified actual label later
        ]

        with open(FILE, "a", newline="") as f:
            csv.writer(f).writerow(row)

        print("Saved:", row)

except KeyboardInterrupt:
    print("\nLogger stopped.")

except serial.SerialException as e:
    print("Serial error:", e)

finally:
    if "ser" in locals() and ser.is_open:
        ser.close()

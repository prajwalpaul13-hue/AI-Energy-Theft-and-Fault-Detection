
# AI-Based Energy Theft and Fault Detection System Using IoT

## Project Overview
An IoT-based energy monitoring system designed to identify abnormal energy consumption patterns using two PZEM-004T V4.0 energy meters, an ESP32 microcontroller and a Machine Learning model.

## Hardware Components
- ESP32 DevKit V1
- 2 × PZEM-004T V4.0
- 16×2 I2C LCD
- LEDs
- Buzzer
- Relay module
- Power supply and supporting components

## Software and Technologies
- Arduino IDE
- Python
- Flask
- Pandas
- Scikit-learn
- Random Forest Classifier
- ThingSpeak
- ESP32 Wi-Fi

## Project Architecture
1. PZEM sensors collect supply-side and load-side measurements.
2. ESP32 processes the sensor readings.
3. Readings are sent to the Python Flask API.
4. The Random Forest model predicts the input class.
5. The system displays monitoring information and alerts.

## Machine Learning Classes
- 0: Normal
- 1: Theft
- 2: Fault

## Project Status
The Python ML pipeline has been tested using a simulated dataset.
Hardware communication and real sensor-based ML validation are still under testing.

## Setup
Install Python dependencies:

```bash
pip install -r PYTHON_ML/requirements.txt
```

Run the Flask API:

```bash
cd PYTHON_ML
python api.py
```

Train the model:

```bash
python train_model.py
```

Run the serial logger:

```bash
python serial_logger.py
```

## Disclaimer
The current simulated dataset is for prototype testing.
Real-world performance must be evaluated using genuine,
independently labelled sensor measurements.

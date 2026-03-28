# FaceTrace

Real-time face recognition running entirely on an ESP32-S3 microcontroller, with results displayed on a 2.0" LCD screen. No cloud, no host PC — inference happens on-device using a Convolutional Neural Network quantized for the ESP32-S3's hardware accelerator.

---

## Overview

FaceTrace demonstrates end-to-end embedded ML: from training a CNN to deploying quantized weights onto a resource-constrained microcontroller and rendering live recognition output on an attached display.

**Key highlights:**
- CNN inference running locally on an ESP32-S3 (Xtensa LX7 + vector instructions)
- Real-time face detection and recognition without any network dependency
- 2.0" LCD display for live visual feedback
- Built with ESP-IDF and TensorFlow Lite for Microcontrollers

---

## Hardware Requirements

| Component | Details |
|-----------|---------|
| MCU | ESP32-S3 |
| Camera module | OV2640 (or compatible, via `esp32-camera` component) |
| Display | 2.0" SPI LCD (ST7789 or compatible) |
| Power supply | USB 5V / 3.3V regulated |

---

## Architecture

```
Camera frame → Preprocessing → CNN Inference (TFLite) → Recognition result → LCD display
                (resize/normalize)   (ESP32-S3 on-device)
```

The `make_tensor.py` script handles converting training data into C arrays that can be compiled directly into the firmware. The model is quantized to int8 to fit within the ESP32-S3's memory constraints.

---

## Project Structure

```
FaceTrace/
├── main/                   # Application entry point and main logic
├── components/
│   └── esp32-camera/       # Camera driver component
├── make_tensor.py          # Converts model/image data to C tensor arrays
├── partitions.csv          # Custom flash partition table
└── CMakeLists.txt          # Build configuration
```

---

## Getting Started

### Prerequisites

- [ESP-IDF v5.x](https://docs.espressif.com/projects/esp-idf/en/latest/get-started/index.html) installed and sourced
- Python 3.x (for `make_tensor.py`)
- ESP32-S3 devkit with camera and display connected

### Build and Flash

```bash
# Clone the repository
git clone https://github.com/penafortemarco/FaceTrace.git
cd FaceTrace

# Configure the project (set your serial port, camera pins, etc.)
idf.py menuconfig

# Build
idf.py build

# Flash and monitor
idf.py -p /dev/ttyUSB0 flash monitor
```

### Preparing the Model

```bash
# Convert your trained model weights and face data into C tensor arrays
python3 make_tensor.py
```

> The output is compiled into the firmware — no filesystem or SD card required.

---

## Dependencies

- [ESP-IDF](https://github.com/espressif/esp-idf) — Espressif IoT Development Framework
- [esp32-camera](https://github.com/espressif/esp32-camera) — Camera driver (included as a component)
- TensorFlow Lite for Microcontrollers (bundled)

---

## License

This project is in the **Public Domain** (CC0). See [LICENSE](LICENSE) for details.

---

## Author

**Marco Penaforte** — [LinkedIn](https://linkedin.com/in/penafortemarco) · [Portfolio](https://marcopenaforte.space)

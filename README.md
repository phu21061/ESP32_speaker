# ESP32 Smart Speaker

## Description
A high-performance, real-time smart speaker application built on the ESP32 using the ESP-IDF framework. This project enables the ESP32 to receive audio streams over a TCP network and output high-fidelity sound via the I2S interface to an external DAC or amplifier. It features a robust Wi-Fi management system with SmartConfig for seamless, wireless network provisioning.

## Key Features
- **Real-Time Audio Streaming**: Implements a low-latency TCP Server (with Nagle's algorithm disabled) to receive raw audio data continuously.
- **Hardware-Accelerated Audio**: Utilizes the ESP-IDF v5 I2S peripheral (Standard Mode) with DMA buffering to ensure smooth, stutter-free audio playback at 44.1kHz.
- **SmartConfig Provisioning**: Allows users to configure Wi-Fi credentials effortlessly via the ESPTouch mobile application—no hardcoded passwords required.
- **Robust Connection Management**: Features automatic Wi-Fi reconnection mechanisms and graceful fallback to SmartConfig upon persistent connection failures.
- **Modular Clean Architecture**: The codebase is decoupled into logical components (`wifi_manager`, `audio_manager`, `tcp_server`), demonstrating scalable and maintainable embedded C programming.

## System Architecture
- **Network Layer**: Wi-Fi Station Mode -> TCP Socket Server (Port `3333`).
- **Buffering**: Dynamic Heap Allocation for TCP Receive Buffers combined with I2S DMA Descriptor chaining (12 blocks x 1024 frames).
- **Hardware Layer**: I2S Master outputting 44.1kHz, 16-bit Stereo PCM data to an external I2S audio codec (e.g., MAX98357A, PCM5102).

## Hardware Pinout
| Pin Name       | ESP32 GPIO | Description                    |
|----------------|------------|--------------------------------|
| **I2S BCLK**   | GPIO 5     | Bit Clock for I2S              |
| **I2S LRCK/WS**| GPIO 4     | Word Select (Left/Right Clock) |
| **I2S DOUT**   | GPIO 6     | Data Out to DAC                |
| **Status LED** | GPIO 10    | Wi-Fi Connection Indicator     |

## How to Build and Run
This project is configured using **PlatformIO**.
1. Open the project in VS Code with the PlatformIO extension.
2. Connect your ESP32 board.
3. Build and upload the firmware using `pio run -t upload`.
4. The Status LED will turn off indicating it's waiting for Wi-Fi.
5. Use the **ESPTouch** app on your smartphone to broadcast your Wi-Fi credentials to the device.
6. Once connected (Status LED turns ON), stream raw PCM audio (44.1kHz, 16-bit) to the ESP32's assigned IP address on port `3333`.

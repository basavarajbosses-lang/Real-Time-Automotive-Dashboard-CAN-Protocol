# Real-Time Automotive Dashboard Using CAN Protocol

Final year B.Tech project (Electronics & Communication Engineering, Sharnbasva University, Kalaburagi, 2024–2025) — a two-node embedded system that captures vehicle inputs (speed, temperature, indicators, headlight) on one microcontroller and displays them in real time on another, communicating over the CAN (Controller Area Network) bus.

> **Team:** Siddaling, Basavaraj Garampalli, Jaganath Reddy, Ajay Pawar
> **Guide:** Dr. Revansiddappa Kinagi
> This repository documents my contribution to our team's final year project.

## Abstract
This project develops a real-time automotive dashboard using the CAN protocol, a widely adopted standard for reliable communication between vehicle ECUs. Two LPC2129 microcontroller nodes communicate over CAN: one node reads live inputs, and the other decodes and displays them on an LCD — achieving real-time updates with measured latency under 50 ms.

## System Overview
- **Node-A (Transmitter):** Reads switch and sensor inputs, packages them into a CAN frame, and transmits over the bus.
- **Node-B (Receiver):** Listens for CAN frames, decodes the data, and renders it on a 16x2 LCD.

## Hardware
| Component | Role |
|---|---|
| 2 x NXP LPC2129 (ARM7TDMI-S) | Node-A & Node-B microcontrollers |
| MCP2551 / TJA1050 CAN transceiver | Physical layer CAN communication |
| MCP9700 temperature sensor | Analog input on AIN1 (Node-A) |
| RM065 potentiometer | Simulated speed input on AIN2 (Node-A) |
| 3x push switches | Left indicator, headlight, right indicator |
| 16x2 LCD | Real-time display (Node-B), GPIO Port 1 |
| Twisted-pair wiring | CAN_H / CAN_L bus between nodes |

## Software
- **IDE:** Keil µVision
- **Flashing tool:** Flash Magic
- **Language:** Embedded C
- Modules: CAN init/config, ADC sampling, message encode/decode, GPIO-based LCD driver, polling-based CAN Rx/Tx handling

## CAN Message Format (ID `0x100`)
| Byte | Field |
|---|---|
| 0 | Speed (0–100 KMPH) |
| 1 | Temperature (°C) |
| 2 | Switch status bitmask (bit0: left indicator, bit1: headlight, bit2: right indicator) |
| 3 | Reserved |

## Files in This Repository
- `Node_A_Transmitter.c` — reads sensors/switches, transmits CAN frames
- `Node_B_Receiver.c` — receives CAN frames, drives the LCD display

## Results
- Real-time data acquisition and display with latency **< 50 ms**
- Stable, error-free CAN communication verified with a CAN analyzer tool
- Accurate decoding of speed, temperature, and switch states across repeated tests

## Future Scope
- Add CRC checks and error counters for stronger fault tolerance
- Scale to multiple CAN nodes to simulate a full vehicle dashboard
- Move from simulated inputs to real on-road testing
- Add RPM, fuel level, and GPS as additional inputs
- Explore CAN-FD / secure CAN for protection against spoofing
- Add Bluetooth/Wi-Fi for remote diagnostics

## Note on Source Code
The original submitted report focused on system design, methodology, and results; the firmware source files were not preserved separately. The `.c` files in this repository are a faithful reconstruction of both nodes' logic based on the exact hardware, register-level behavior, and message format documented in the project report.

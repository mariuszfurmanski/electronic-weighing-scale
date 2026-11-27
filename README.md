
# Electronic Weighing Scale

A functional electronic weighing scale developed as a university engineering project at Poznan University of Technology (2025–2026).

The project combines embedded systems, PCB design, mechanical construction and digital signal processing.

<p align="center">
  <img src="images/prototype.png" width="550" alt="Electronic weighing scale prototype">
</p>

## Key Features

- Measurement range of up to 1 kg
- Display resolution of 0.1 g
- Real-time weight measurement
- Physical tare button
- Calibration via serial interface
- Median and exponential moving average (EMA) filtering
- Custom printed circuit board (PCB)
- 3D-printed enclosure
- Aluminium weighing platform

## Hardware

| Component | Description |
|---|---|
| ESP8266-12E | Microcontroller |
| HX711 | Load cell amplifier and ADC |
| Load cell | 1 kg capacity |
| SSD1306 OLED | 0.96-inch, 128 × 64 display |
| L78L33 | 3.3 V voltage regulator |
| Custom PCB | Designed in KiCad |

## PCB Design

The electrical schematic and PCB layout were prepared using KiCad. Manufacturing files were generated for PCB production, followed by component assembly and hardware integration.

The original KiCad design files are available in the [hardware directory](hardware/).

- [Electrical schematic](hardware/Waga%20elektryczna.kicad_sch)
- [PCB layout](hardware/Waga%20elektryczna.kicad_pcb)
- [KiCad project](hardware/Waga%20elektryczna.kicad_pro)

### Electrical Schematic

<p align="center">
  <img src="images/schematic.png" width="900" alt="Electrical schematic">
</p>

### PCB Layout

<p align="center">
  <img src="images/pcb-layout.png" width="700" alt="PCB layout">
</p>

### PCB Manufacturing

PCB manufacturing files were generated using KiCad and prepared for external PCB fabrication.

- [Gerber and drill files](manufacturing/Waga_elektryczna.zip)
- [Bill of Materials (BOM)](manufacturing/bom.csv)
- [Component positions](manufacturing/positions.csv)
- [Component designators](manufacturing/designators.csv)

## Mechanical Design

The mechanical structure consists of a 3D-printed enclosure, an aluminium weighing platform and an integrated load cell.

The enclosure includes a front control panel, an OLED display, a power switch and a carrying handle.

### Internal Components

<p align="center">
  <img src="images/internal-components.png" width="550" alt="Internal components">
</p>

## Firmware and Signal Processing

The firmware was developed using C++ and the Arduino framework.

The measurement processing pipeline includes:

1. Load cell signal acquisition using HX711
2. Five-sample median filtering
3. Exponential moving average filtering (alpha = 0.28)
4. Weight conversion and display quantization
5. OLED display update

The system also supports calibration via the serial interface, persistent calibration storage and tare functionality.

### Source Code

- [Weighing scale firmware (.ino)](firmware/weighing-scale/weighing-scale.ino)

### Software Dependencies

- Arduino framework
- Wire
- HX711
- Adafruit GFX
- Adafruit SSD1306
- Preferences

The published firmware was recovered from the original project documentation. Its compatibility with the documented microcontroller has not been independently reverified.

## My Contribution

As part of a two-person engineering team, I was responsible for:

- Electronic component selection
- Electrical schematic design in KiCad
- PCB layout design and trace routing
- Preparation of PCB manufacturing files
- PCB manufacturing order
- Microcontroller firmware development in C++
- Implementation of digital signal filtering
- Weighing system calibration
- Functional testing
- Preparation of technical documentation

## Project Results

A functional hardware prototype was successfully assembled and tested.

The final device provides weight measurement in grams, digital signal filtering and real-time visualization of measurement results.

The physical prototype remains operational and is still in use.

## Technologies

- ESP8266
- C++
- Arduino
- KiCad
- PCB Design
- I2C
- Digital Signal Processing

## Project Information

| | |
|---|---|
| University | Poznan University of Technology |
| Field of study | Mechatronics |
| Course | Microprocessor Controllers |
| Academic year | 2025/2026 |
| Project type | Two-person team project |
| Status | Completed – functional prototype |

## Documentation

The original university project report is available in Polish and includes the hardware design, firmware description and implementation details.

- [Technical report (PDF, Polish)](documentation/project-report.pdf)

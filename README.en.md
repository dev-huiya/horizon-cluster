# Project Horizon Cluster

[한국어](README.md) | **English**

> A Pleos-inspired slim digital instrument cluster for the Tesla Model Y Juniper — an open-source cluster running on the ESP32-P4.

![cluster_win_white](./docs/media/cluster-win-white.png)

---

# Introduction

**Project Horizon Cluster** is an open-source digital instrument cluster designed for a **1424×280 ultra-wide display**, providing real-time vehicle information such as speed, gear, warning indicators, and driving assistance status using Tesla CAN data.

The goal of this project is to provide a convenient driver's instrument cluster for the Tesla Model Y, which does not have a traditional dashboard display in front of the steering wheel.

---

# Inspiration

## Pleos Slim Cluster

This project is **inspired by the 9.9-inch Pleos slim cluster** introduced by Hyundai and Kia.

The overall concept—including the slim strip display, three-section layout (left, center, right), and placement of driving information—served as inspiration for the interface design.

Trademark notice and disclaimer can be found [below](#disclaimer).

---

# Hardware

| Component | Selection | Notes |
| ---------- | ---------------------------------------- | --------------------------------------------- |
| **MCU** | ESP32-P4 | ESP-IDF v5.3+ |
| **Development Board** | DFRobot FireBeetle 2 ESP32-P4 AI Vision | Candidate |
| **Display** | TXW700066S0-CTP | MIPI DSI, 1424×280, Capacitive Touch, 60 Hz |
| **CAN** | Tesla X179 (VH + PT) | 500 kbps, Listen Only |
| **Transceiver** | SN65HVD230 ×2 | No ACK transmission (ECU protection) |

> Up to **v0.9**, the project runs exclusively in the Windows simulator. Physical ESP32 hardware, the display panel, and CAN integration will be introduced in **v1.0**.

For detailed specifications, pin mappings, and power requirements, see [docs/hardware.md](docs/hardware.md).

---

# Features

## Current (v0.9)

- **1424×280 Cluster UI** — Pleos-inspired three-column layout (Left: telltales / Center: Speed & Autopilot / Right: Battery & Range)
- **Driving Information** — Speed, gear gallery (P/R/N/D), Autopilot status, cruise set speed, speed limit sign
- **Lighting & Turn Signals** — Low beam, high beam, auto, parking lights, animated turn indicators
- **Warning Indicators (Telltales)** — Brake, ABS, ESC, TPMS, seat belt, doors, parking brake, traction control, and more
- **Themes** — Dark and White modes (switchable via the Mock Controller)
- **Windows Simulator** — LVGL cluster with an ImGui-based Mock Controller for injecting simulated CAN data
- **Shared Core** — The `decode → builder → UI` pipeline in `src/` is shared between Windows and ESP32

## Roadmap

| Version | Description | Status |
| ------- | ----------------------------------------------------------- | -------- |
| **0.5** | Windows pipeline + text-based UI | ✅ |
| **0.7** | Icons, telltales, Pleos-inspired visuals | ✅ |
| **0.9** | Gear gallery, Dark/White themes | **← Current** |
| **1.0** | ESP32-P4 + MIPI panel + Tesla X179 CAN integration, doors, brake, navigation | Planned |

For more details, see [docs/README.md](docs/README.md).

---

# Demo

*Demo video — Coming soon*

## Hardware Prototype

*Prototype photos — Coming soon*

---

# Quick Start

```powershell
git clone --recursive https://github.com/dev-huiya/horizon-cluster
cd horizon-cluster
git submodule update --init --recursive

# Windows Simulator
cmake -B build-win
cmake --build build-win --config Debug
.\build-win\Debug\tesla_cluster_sim.exe
```

For build instructions, development setup, and ESP32 firmware, see [docs/build.md](docs/build.md).

---

# Documentation

| Document | Description |
| -------------------------------------------- | --------------------------------------------- |
| [docs/README.md](docs/README.md) | Documentation index & milestone overview |
| [docs/hardware.md](docs/hardware.md) | Hardware plan (v1.0) |
| [docs/architecture.md](docs/architecture.md) | Architecture & CAN → UI pipeline |
| [docs/build.md](docs/build.md) | Windows / ESP32 build guide |
| [docs/development.md](docs/development.md) | Development environment, project structure & CI |

---

# Disclaimer

## Pleos / Hyundai · Kia

**Pleos** is a trademark or registered trademark of Hyundai Motor Company, Kia Corporation, or their affiliates.

**Project Horizon Cluster** is **not affiliated with, endorsed by, sponsored by, or officially supported by** Hyundai Motor Company, Kia Corporation, Pleos, or any of their affiliated organizations.

No permission, authorization, or license has been obtained to use the Pleos name or associated UI concepts.

The user interface and layout are an **independent hobby and research implementation** inspired by the overall design philosophy of the Pleos slim cluster. This project is **not intended to reproduce, replace, or compete with** any Hyundai or Kia product.

## Tesla

**Tesla**, **Model Y**, **Model 3**, **Autopilot**, and related names may be trademarks of Tesla, Inc. and/or its affiliates.

This project is **not affiliated with, endorsed by, or approved by Tesla, Inc.**

Tesla CAN signal decoding is based on publicly available DBC files and community research, and should be considered an **unofficial implementation**.

## General

- The software, documentation, and media in this repository are provided **"AS IS"**, without any express or implied warranties, including merchantability or fitness for a particular purpose.
- Any hardware modifications, CAN integration, or use while operating a vehicle are performed **entirely at the user's own risk**. Contributors shall not be liable for any vehicle damage, accidents, legal disputes, or other consequences arising from the use of this project.
- All third-party trademarks and product names are the property of their respective owners.

---

## License

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](https://gnu.org)

This project is open-sourced under the **GPL-3.0** license. Anyone who modifies or redistributes this code must also open-source their derivative work under the same license. For more information, please check the [LICENSE](LICENSE) file.

Copyright (c) 2026 dev-huiya
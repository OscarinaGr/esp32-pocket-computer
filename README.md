# ESP32 Pocket Computer

A small, self-contained pocket computer built around an ESP32.

The goal is to make something that is actually useful to carry around — not just another ESP32 demo sitting on a breadboard.

## Current Version

**v0.1.0 — First Functional Prototype**

The current milestone focuses on getting the core hardware, navigation system, storage, and first set of applications working together.

## What It Can Do

### System

* OLED interface
* Keypad input
* Analog joystick input
* DS3231 real-time clock
* microSD storage
* Wi-Fi
* Centralized application navigation
* Hardware diagnostics

### Built-in Apps

| App        | Purpose                                       |
| ---------- | --------------------------------------------- |
| Calendar   | Clock, date, and calendar functionality       |
| Notes      | Write and store notes on the SD card          |
| Files      | Browse and view files on the SD card          |
| Wi-Fi      | Scan for nearby networks                      |
| Calculator | Basic calculations                            |
| WikiReader | Search and save information for later reading |
| Games      | Launcher for built-in games                   |

### Games

* Snake
* Pong
* Flappy

The games are mainly here because a pocket computer should be able to do something fun too.

## Hardware

The current prototype is based around:

* ESP32 WROOM-32 DevKit
* 0.96" SSD1306 OLED
* DS3231 RTC
* microSD card module
* 4×4 membrane keypad
* KY-023 analog joystick
* Li-ion/LiPo power system

The exact hardware configuration is kept in the project hardware/configuration files rather than being scattered throughout the application code.

## Software Structure

The project is being built around a modular structure:

```text
src/
├── apps/
├── core/
├── hardware/
├── input/
├── games/
└── main.cpp
```

The general idea is to keep:

* `hardware/` responsible for physical hardware
* `input/` responsible for input methods
* `core/` responsible for application state and navigation
* `apps/` responsible for individual applications
* `games/` responsible for games
* `main.cpp` responsible mainly for initialization and the main application loop

This structure is still evolving as the project grows.

## v0.1.0

The first milestone is intentionally more about **foundation than polish**.

### Done / Targeted

* [x] Home menu
* [x] App navigation
* [x] OLED display system
* [x] Keypad input
* [x] Joystick input
* [x] RTC integration
* [x] SD card integration
* [x] Notes
* [x] File browser / viewer
* [x] Wi-Fi scanner
* [x] Calculator
* [x] Game launcher
* [x] Snake
* [x] Pong
* [x] Flappy
* [x] WikiReader
* [x] Diagnostics
* [ ] Final v0.1.0 cleanup and stabilization

## What's Next

After the first functional prototype, the focus can shift from **"does it work?"** to **"does this feel like a real device?"**

That means improving the UI, tightening the architecture, making the applications more consistent, improving performance, and adding features that actually make the device more useful.

## Why I'm Building This

I wanted something more meaningful than a collection of small ESP32 projects.

The idea is to build a real pocket device from the hardware up — something with its own interface, applications, storage, input system, and eventually its own identity.

It is still a work in progress, but v0.1.0 is the first step toward making that idea real.

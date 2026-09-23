# ESP32 Pocket Computer v0.1.0 — Initial Release

The first usable release of the ESP32 Pocket Computer.

This release establishes the core hardware, software architecture, navigation system, and first set of applications that make the project function as an actual pocket computer rather than just a collection of prototypes.

## What's Included

### Core System

* ESP32-based pocket computer system
* OLED display interface
* Joystick navigation
* Keypad input
* Button controls
* DS3231 real-time clock
* MicroSD card storage
* Shared application state and navigation system
* Modular project structure for hardware, core systems, apps, and services

### Built-in Apps

* Calendar
* Notes
* Files
* Wi-Fi Scanner
* Calculator
* System Diagnostics
* WikiReader

### WikiReader

* Web search
* Search result viewing
* Saved research library
* MicroSD-based wiki storage
* T9 text input
* Scrollable reading interface

### Games

* Snake
* Pong
* Flappy

The games are included as built-in applications and also serve as a foundation for expanding the device's game system later.

### Storage

The microSD card is used for persistent data such as:

* Notes
* Saved wiki research
* Game data
* Configuration files

## Architecture

v0.1.0 also marks the beginning of the project's more structured architecture, separating responsibilities into areas such as:

* `hardware/` — physical device interfaces
* `core/` — application state and navigation
* `apps/` — individual applications
* `services/` — external/network services
* `utils/` — shared utilities

This structure is intended to make future features easier to add without turning the project into one large collection of files.

## What This Release Represents

v0.1.0 is the foundation of the ESP32 Pocket Computer.

It is not intended to be the final form of the device. Instead, it establishes the hardware integration, user interface, application system, storage system, and overall architecture that future releases can build on.

Future versions can focus on improving existing applications, adding new functionality, refining the UI, and making the device more reliable and practical to use.

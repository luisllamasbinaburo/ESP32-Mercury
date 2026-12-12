# ESP32-Mercury

A tilt-controlled liquid metal simulation with merging reflective drops for ESP32.

<p align="center"><img src="docs/images/demo.gif" width="432" alt="A tilt-controlled liquid metal simulation with merging reflective drops for ESP32."></p>

![ESP32](https://img.shields.io/badge/platform-ESP32-blue)
![M5StickC Plus](https://img.shields.io/badge/device-M5StickC%20Plus-orange)
![Arduino](https://img.shields.io/badge/framework-Arduino-00979D)
![License](https://img.shields.io/badge/license-Apache--2.0-blue)

## Controls

| Gesture | Action |
|---|---|
| Tilt | Roll the drops across the tray |
| Tap A | Scatter the drops |
| Hold A | Pause or resume |
| Tap B | Cycle the three palettes |

![Three palettes at the same instant](docs/images/themes.png)

## How it works

Fourteen soft particles attract at short range, repel near their centres and rebound from the tray walls. Each contributes a compact cubic field. A shared threshold joins neighbouring drops and lets them separate. The field gradient approximates a reflective surface with a dark horizon and two highlights. The three finishes are silver, gold and blue chrome.

| Rolling drops | After scattering |
|---|---|
| ![Rolling drops](docs/images/scene.png) | ![After scattering](docs/images/action.png) |

The ESP32 generates each frame in C++. The simulation advances in 25 ms increments and caps catch-up at half a second. A 64,800-byte RGB565 canvas feeds two eight-row DMA strips. The serial monitor reports renderer memory, free heap and frame time at 115200 baud.

## Hardware and setup

| Board | Landscape output |
|---|---|
| M5StickC Plus | Native 240 × 135 |
| M5Stack Core2 | 320 × 180 centred on 320 × 240 |

1. Install the M5Stack board package in Arduino IDE and select your board.
2. Install [M5Unified](https://github.com/m5stack/M5Unified) and [M5GFX](https://github.com/m5stack/M5GFX), both version 0.3.1.
3. Open [Mercury.ino](Mercury/Mercury.ino), select the serial port and upload.

To build from a fresh checkout with Git and Arduino CLI, install m5stack:esp32 2.0.8 and run these commands.

~~~sh
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5GFX.git build/M5GFX
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5Unified.git build/M5Unified
arduino-cli compile --fqbn m5stack:esp32:stickc_plus --library build/M5GFX --library build/M5Unified Mercury
arduino-cli compile --fqbn m5stack:esp32:core2 --library build/M5GFX --library build/M5Unified Mercury
~~~

Adjust TiltGain, Brightness and MinFrameMs in [Config.h](Mercury/Config.h). The default 25 ms frame interval caps refresh at 40 FPS. Physical display timing, buttons and tilt direction still need testing on a device.

## Desktop simulator

The [simulator](tools/simulator/README.md) runs the same renderer as the ESP32. With CMake, a C++17 compiler and ImageMagick 7 on PATH, run the following in PowerShell.

~~~powershell
./tools/simulator/make_images.ps1
ctest --test-dir build -C Release --output-on-failure
~~~

~~~text
Mercury/
├── Mercury.ino    Display, DMA, buttons and accelerometer
├── Config.h          Settings
└── Scene.h / .cpp    Simulation and rendering
tools/simulator/      Desktop demo and image export
tests/                CTest checks
docs/images/          Generated GIF and PNGs
~~~

## License

[Apache License 2.0](LICENSE). Based on the display and simulator code from [ESP32-SolarFlare](https://github.com/luisllamasbinaburo/ESP32-SolarFlare) and [ESP32-DrStrangePortal](https://github.com/luisllamasbinaburo/ESP32-DrStrangePortal) by [Luis Llamas](https://www.luisllamas.es).

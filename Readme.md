# Solar Control

[English](Readme.md) · [Français](Readme.fr.md)

**Built by solar enthusiasts, powered by Open Source.**

Most homes with solar panels still send a lot of their electricity to the grid while buying power back at other times. Solar Control helps you see where your energy is going and make more use of the solar power you produce.

It brings production, consumption, batteries and controllable appliances into one view, then helps automate flexible loads around the energy available at home. It is designed for people who already have a solar installation and want to get more from it.

<p align="center">
  <img src="doc/screenshots/Home.png" alt="Solar Control home screen" width="280" />
</p>

## Make your solar power work at home

Solar Control combines detailed energy monitoring with home automation. See how your production and consumption change, then use that information to decide when appliances should run.

- Monitor solar production and household consumption.
- Coordinate solar panels and batteries, including installations where they are connected through separate systems.
- Automate flexible loads such as radiators, air conditioning, ventilation, hot water systems and chargers.
- Use Shelly meters, relays and sensors to measure and control compatible equipment.
- View live energy flows, device states and historical statistics from a mobile-friendly web interface.

In my own installation, I sometimes reach **98% self-consumption on summer days**. That is a result from my setup, not a guarantee: every home, system and season is different.

## Built for real home solar setups

Solar Control supports solar panels, battery systems and controllable household loads. My own setup combines eight panels with microinverters connected directly to the grid and six panels charging a 15 kWh battery system. Solar Control is built to manage both sides of that installation together.

The system runs locally on Linux and is designed to stay lightweight. It is free software under the [GNU General Public License v3.0](LICENSE), with a separate [web front-end](https://github.com/coldsource/solarcontrol-react) for phones and computers.

## See it in action

| Home energy overview | Energy statistics | Hot water control |
|:--:|:--:|:--:|
| ![Home energy overview](doc/screenshots/Home.png) | ![Energy statistics](doc/screenshots/Stats.png) | ![Hot water control](doc/screenshots/HWS.png) |

| Device configuration | Settings |
|:--:|:--:|
| ![Device configuration](doc/screenshots/DeviceConfig.png) | ![Settings](doc/screenshots/Settings.png) |

## Getting started

Solar Control is intended for homes that already have a solar installation. It runs on Linux; a Raspberry Pi 3 or newer is a suitable low-power host, and at least 1 GB of memory is recommended.

For Debian-based systems, the [Solar Control system installer](https://github.com/coldsource/solarcontrol-sys) automates installation. Building from source requires CMake and a C++20-capable compiler. Building the web front-end requires npm.

Solar Control is designed around Shelly devices, which are widely used in solar and home energy setups. Supported models include:

- Shelly Pro EM and Pro 3EM
- Shelly Pro 3 and Pro 4PM
- Shelly 1PM Gen 3 and 1PM Mini Gen 3
- Shelly Plug S and Plus Uni
- Shelly BLU H&T and H&T Gen 3

## Project links

- [Web front-end](https://github.com/coldsource/solarcontrol-react)
- [Debian installation scripts](https://github.com/coldsource/solarcontrol-sys)
- [Source code](https://github.com/coldsource/solarcontrol)

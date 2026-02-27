## Mouse Host on Raspberry Pi Pico

**English version** (Korean version: see [`README.ko.md`](README.ko.md))

This project shows how to use **Pico-PIO-USB as a USB mouse host on Raspberry Pi Pico**,  
convert mouse reports into **structured events via a small library**, and (in this example)
forward them as text over the on-board USB CDC serial port.

The longer‑term goal is to plug this library into [`zmk`](https://github.com/zmkfirmware/zmk)
as an additional pointer input source.

---

## Overview

- **Hardware roles**
  - **PIO-USB port (GPIO 2, 3)**: acts as a USB **host** for a mouse
  - **On-board USB port (Micro‑B)**: acts as a USB **device (CDC serial)** to the PC
- **Software layers**
  - [`Pico-PIO-USB`](https://github.com/sekigon-gonnoc/Pico-PIO-USB): PIO‑based USB host/device implementation
  - **TinyUSB**: USB stack (HID/CDC, etc.)
  - `mouse_host.c/.h`: a small, RT‑friendly library that exposes HID mouse reports
    as `mouse_host_event_t` events via a callback API (no internal loops/sleeps)

---

## Directory layout

- **`main.c`**: example application
  - Core1: PIO‑USB‑based USB host (mouse)
  - Core0: on‑board USB CDC device + `mouse_host` callback that logs events
- **`mouse_host.h` / `mouse_host.c`**
  - Converts TinyUSB host HID mouse reports into `mouse_host_event_t` and
    delivers them via a user‑registered callback (non‑blocking, RT‑friendly)
- **`usb_descriptors.c`**
  - TinyUSB device descriptors for the on‑board USB CDC serial device
- **`tusb_config.h`**
  - TinyUSB configuration (device + host enabled, HID/CDC buffers, etc.)
- **`CMakeLists.txt`**
  - Build configuration using Pico SDK + Pico-PIO-USB + TinyUSB
- **`docs/`**
  - `pico-pio-usb-overview.md`: what Pico-PIO-USB is and how it relates to TinyUSB
  - `usage-in-this-project.md`: how this project wires together PIO‑USB, TinyUSB, and `mouse_host`
  - `linux-build-guide.md`: build guide for a **fresh Linux environment** with no tools preinstalled
  - `notes.md`: assorted important notes (wiring, serial settings, RT design, etc.)

---

## Quick start

- **Wiring**
  - Pico VBUS (or VSYS) ↔ USB mouse 5V
  - Pico GND ↔ USB mouse GND
  - Pico **GP2 ↔ D+ (green)**, **GP3 ↔ D− (white)**  
    (22 Ω series resistors in D+/D− lines are recommended)
- **Firmware flow**
  - Core1: PIO‑USB + TinyUSB host → receives USB mouse HID reports
  - `mouse_host` library: converts reports into `mouse_host_event_t` and calls the registered callback
  - Core0: TinyUSB CDC device → callback formats events as text and writes them to the PC over serial

For build and usage details, see the docs listed below.

---

## Docs

- **Pico-PIO-USB overview**: [`docs/pico-pio-usb-overview.md`](docs/pico-pio-usb-overview.md)
- **How it is used in this project**: [`docs/usage-in-this-project.md`](docs/usage-in-this-project.md)
- **Linux build guide (from scratch)**: [`docs/linux-build-guide.md`](docs/linux-build-guide.md)
- **Notes (wiring, RT design, etc.)**: [`docs/notes.md`](docs/notes.md)

## Mouse Host on Raspberry Pi Pico

이 프로젝트는 **Raspberry Pi Pico에서 Pico-PIO-USB를 이용해 USB 마우스를 호스트로 연결하고,**  
해당 마우스 입력을 **구조화된 이벤트로 처리한 뒤(라이브러리화), 예제로는 CDC 시리얼로 출력**하는 코드입니다.

- **하드웨어 역할 분리**
  - **PIO-USB 포트 (GPIO 2, 3)**: USB 마우스 **호스트**로 동작
  - **내장 USB 포트 (Micro-B 커넥터)**: PC에 **CDC 시리얼 디바이스**로 연결
- **소프트웨어 레이어**
  - [`Pico-PIO-USB`](https://github.com/sekigon-gonnoc/Pico-PIO-USB): PIO 기반 USB 호스트/디바이스 구현
  - **TinyUSB**: USB 스택 (HID/CDC 등)
  - `mouse_host.c/.h`: HID 마우스 리포트를 **RT 친화적인 이벤트 콜백 API**로 노출하는 경량 라이브러리

향후 목표는 이 라이브러리를 [`zmk`](https://github.com/zmkfirmware/zmk) 안의 **추가 포인터 입력 소스**로 통합하는 것입니다.

---

## 디렉터리 구성

- **`main.c`**: 예제 애플리케이션
  - Core1: PIO-USB 기반 USB 호스트 (마우스)
  - Core0: 내장 USB CDC 디바이스 + `mouse_host` 콜백을 이용한 시리얼 로그
- **`mouse_host.h` / `mouse_host.c`**
  - TinyUSB 호스트 HID 콜백에서 들어오는 마우스 리포트를
    `mouse_host_event_t` 구조체로 변환해 콜백으로 전달하는 **논블로킹 라이브러리**
- **`usb_descriptors.c`**
  - 내장 USB를 **CDC(시리얼) 디바이스**로 보이게 하는 TinyUSB 디바이스 디스크립터
- **`tusb_config.h`**
  - TinyUSB 설정 (디바이스/호스트 동시 사용, HID/CDC 버퍼 등)
- **`CMakeLists.txt`**
  - Pico SDK + Pico-PIO-USB + TinyUSB를 사용한 빌드 설정
- **`docs/`**
  - `pico-pio-usb-overview.md`: Pico-PIO-USB가 무엇인지 요약
  - `usage-in-this-project.md`: 이 코드에서 Pico-PIO-USB와 라이브러리가 어떻게 쓰이는지
  - `linux-build-guide.md`: **아무것도 설치 안 된 리눅스 기준** 빌드 가이드
  - `notes.md`: 대화에서 나온 중요한 내용들을 Note 토픽별로 정리

---

## 빠른 시작 (요약)

- **하드웨어 연결**
  - Pico VBUS(또는 VSYS) ↔ USB 마우스의 5V
  - Pico GND ↔ USB 마우스의 GND
  - Pico **GP2 ↔ D+ (초록)**, **GP3 ↔ D- (하양)**  
    (가능하면 22Ω 직렬 저항 사용 권장)
- **펌웨어 플로우**
  - Core1: PIO-USB + TinyUSB 호스트 → USB 마우스 HID 리포트 수신
  - `mouse_host` 라이브러리: 리포트를 `mouse_host_event_t`로 변환해 콜백으로 전달
  - Core0: TinyUSB CDC 디바이스 → 콜백에서 받은 이벤트를 텍스트로 PC 시리얼에 출력

자세한 내용은 아래 문서를 참고하세요.

---

## 문서

- **Pico-PIO-USB 개요**: [`docs/pico-pio-usb-overview.md`](docs/pico-pio-usb-overview.md)
- **이 프로젝트에서의 사용 방식**: [`docs/usage-in-this-project.md`](docs/usage-in-this-project.md)
- **리눅스에서 설치 및 빌드 가이드**: [`docs/linux-build-guide.md`](docs/linux-build-guide.md)
- **중요한 노트 모음**: [`docs/notes.md`](docs/notes.md)


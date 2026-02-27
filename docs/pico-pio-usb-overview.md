## Pico-PIO-USB 개요

### Pico-PIO-USB란?

- **Pico-PIO-USB**는 RP2040/RP2350의 PIO(Programmable I/O)를 사용해  
  **추가 USB 포트(Host/Device)를 GPIO로 구현**해 주는 라이브러리입니다.
- 공식 레포지토리: [`Pico-PIO-USB`](https://github.com/sekigon-gonnoc/Pico-PIO-USB)

### 주요 특징

- **하드웨어 확장**
  - RP2040 보드의 기본 USB 포트(내장 USB 컨트롤러)와는 별도로,
  - **GPIO 두 개(D+, D-)만으로 USB FS 포트**를 구현합니다.
- **Host / Device 동시 지원**
  - FS Host, LS Host, Hub, 멀티 포트, FS Device 지원
  - 하나의 PIO 인스턴스, 3개 state machine, 32 PIO 명령어 사용
- **TinyUSB 통합**
  - 하드웨어 레벨(PIO, 타이밍, 비트 전송)은 `Pico-PIO-USB`가 담당하고,
  - 상위 USB 스택(HID/CDC/MSC 등)은 **TinyUSB**가 담당합니다.
  - TinyUSB 입장에서는 “RP2040용 PIO 기반 USB 컨트롤러”가 하나 더 생긴 것처럼 보입니다.

### 언제 유용한가

- **키보드/마우스/허브 등을 직접 호스트로 붙이고 싶을 때**
  - 예: RP2040 기반 키보드/펌웨어가 **외부 USB 마우스 또는 키보드를 입력 소스로 삼고 싶을 때**
- **내장 USB는 그대로 디바이스로 사용하면서, 추가 USB 포트를 쓰고 싶을 때**
  - 예: 내장 USB는 PC와의 통신(시리얼/디버그)용,  
    PIO-USB는 별도의 HID 장치 호스트용으로 사용

### TinyUSB와의 관계

- **Pico-PIO-USB**
  - PIO 프로그램 + GPIO 배선 + 타이머/IRQ 등 **저수준 PHY/링크 계층**을 담당
  - TinyUSB의 `dcd_*`(device) / `hcd_*`(host) 인터페이스 구현을 제공합니다.
- **TinyUSB**
  - `tuh_*` / `tud_*` API를 통해 USB 클래스(HID, CDC, MSC 등)를 다루는 **USB 스택**
  - 애플리케이션 코드는 TinyUSB API만 사용해도, 실제 전송은 PIO-USB를 거쳐 이루어집니다.

이 프로젝트 역시 이 구조를 그대로 따라가며,  
PIO-USB를 통해 **USB 마우스를 호스트로 붙이고**, TinyUSB를 통해 HID 리포트를 처리합니다.


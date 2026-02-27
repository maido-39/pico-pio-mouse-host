## 이 프로젝트에서 Pico-PIO-USB 사용 방식

이 프로젝트는 **PIO-USB 포트로 USB 마우스를 호스트로 붙이고**,  
해당 입력을 **라이브러리화된 이벤트(`mouse_host_event_t`)로 처리**하는 구조를 가지고 있습니다.

---

## 전체 아키텍처 개요

- **하드웨어**
  - **GPIO 2 (GP2)**: USB D+ (마우스 쪽 초록색 선)
  - **GPIO 3 (GP3)**: USB D- (마우스 쪽 흰색 선)
  - VBUS/VSYS: 마우스에 5V 공급
  - GND: 공통 접지
- **역할 분리**
  - **PIO-USB 포트 (GP2, GP3)**: USB Host (마우스)
  - **내장 USB 포트 (Micro-B)**: USB Device (CDC 시리얼) – PC와 연결

---

## 소프트웨어 레이어

- **1) PIO-USB + TinyUSB Host (Core1)**
  - `core1_main()`에서:
    - `pio_usb_configuration_t pio_cfg = PIO_USB_DEFAULT_CONFIG;`
    - `pio_cfg.pin_dp = 2;`
    - `pio_cfg.pinout = PIO_USB_PINOUT_DPDM;`
    - `tuh_configure(1, TUH_CFGID_RPI_PIO_USB_CONFIGURATION, &pio_cfg);`
    - `tuh_init(1);`
    - `while (true) { tuh_task(); }`
  - 역할:
    - PIO-USB 포트를 TinyUSB 호스트 1번 인스턴스로 등록
    - 마우스 연결/해제, HID 리포트 수신을 관리

- **2) 내장 USB + TinyUSB Device (Core0)**
  - `main()`에서:
    - `set_sys_clock_khz(120000, true);` → PIO-USB 요구사항에 맞춘 120MHz 시스템 클럭
    - `tud_init(0);` → 내장 USB를 CDC 디바이스로 초기화
    - `while (true) { tud_task(); tud_cdc_write_flush(); }`
  - 역할:
    - PC에 **USB 시리얼(ttyACM0/COMx)** 로 나타나서, 마우스 이벤트 텍스트를 출력

- **3) `mouse_host` 라이브러리**
  - 파일: `mouse_host.h`, `mouse_host.c`
  - 책임:
    - TinyUSB 호스트 HID 콜백에서 들어오는 **raw HID 마우스 리포트**를
      `mouse_host_event_t` 구조체로 변환
    - 변환된 이벤트를 **등록된 콜백 함수**로 전달
  - 설계 포인트:
    - **내부에 loop/sleep 없음** → RTOS/펌웨어의 메인 루프를 막지 않음
    - 콜백만 호출하는 **얇은 레이어** → 나중에 ZMK 등 다른 환경에서 재사용하기 쉽도록 설계

---

## TinyUSB 콜백과 `mouse_host` 연동

### 마운트 콜백

- `tuh_hid_mount_cb()` 내부에서:
  - VID/PID, 프로토콜 로그를 CDC로 출력
  - `mouse_host_on_mount(dev_addr, instance)` 호출로
    “이 인터페이스가 마우스인지” 체크
  - 마우스인 경우에만 `tuh_hid_receive_report()`로 첫 HID 리포트 요청

### 리포트 수신 콜백

- `tuh_hid_report_received_cb()` 내부에서:
  - `mouse_host_on_report(dev_addr, instance, report, len);`
    - 프로토콜이 마우스가 아니면 내부에서 자동으로 무시
    - 마우스라면 `hid_mouse_report_t` → `mouse_host_event_t` 변환 후
      등록된 콜백으로 전달
  - 마지막에 다시 `tuh_hid_receive_report()` 호출로 다음 리포트 요청

### 예제 콜백 (`mouse_event_logger`)

- 이 프로젝트의 기본 예제에서는:
  - `mouse_host_set_callback(mouse_event_logger, NULL);` 로 콜백 등록
  - `mouse_event_logger()`는 `mouse_host_event_t`를 받아
    버튼 상태(L/M/R) + dx, dy, wheel 값을 문자열로 포맷해서 CDC 시리얼로 출력
  - 나중에 ZMK로 통합할 때는 **이 콜백을 “ZMK 포인터 입력 처리 함수”로 교체**하면 됩니다.

---

## ZMK 통합을 염두에 둔 구조

- **블로킹 없는 라이브러리 레이어**
  - `mouse_host_on_report()`는 단순히 이벤트를 파싱해 콜백을 호출할 뿐,
    자체 루프나 슬립을 사용하지 않습니다.
- **입력 소스 분리**
  - PIO-USB + TinyUSB Host는 “이벤트 생산자”,
  - ZMK(또는 상위 펌웨어)는 `mouse_host` 콜백에서 이벤트를 받아
    내부 입력 시스템으로 전달하는 “소비자” 역할을 맡도록 설계되었습니다.

이 구조 덕분에, ZMK 같은 리얼타임/RTOS 환경에서도  
**기존 메인 루프를 막지 않고, 외부 USB 마우스를 추가 포인터 입력 소스로 붙이는 것**이 목표입니다.


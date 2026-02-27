## 리눅스에서 설치 및 빌드 가이드

**가정**

- 새로 설치된 리눅스 환경 (빌드 툴, SDK 없음)
- 홈 디렉터리 기준으로 작업 (`/home/<user>` → 예시에서는 `/home/<user>`)
- 이 `mouse_host` 코드 디렉터리를 나중에
  [`Pico-PIO-USB`](https://github.com/sekigon-gonnoc/Pico-PIO-USB) 예제로 편입해서 빌드

---

## 1. 필수 패키지 설치

우분투/데비안 계열 기준:

```bash
sudo apt update
sudo apt install -y git cmake build-essential \
  gcc-arm-none-eabi libnewlib-arm-none-eabi
```

---

## 2. pico-sdk 및 Pico-PIO-USB 가져오기

작업용 디렉터리를 만들고, SDK와 Pico-PIO-USB를 클론합니다.

```bash
mkdir -p ~/pico
cd ~/pico

# 1) pico-sdk
git clone --depth=1 https://github.com/raspberrypi/pico-sdk.git
cd pico-sdk
git submodule update --init   # TinyUSB 등 서브모듈 다운로드
cd ..

# 2) Pico-PIO-USB
git clone https://github.com/sekigon-gonnoc/Pico-PIO-USB.git
```

구조는 대략 다음과 같습니다.

- `~/pico/pico-sdk`
- `~/pico/Pico-PIO-USB`

---

## 3. 이 프로젝트를 Pico-PIO-USB 예제로 편입

이 `mouse_host` 디렉터리를 **Pico-PIO-USB의 `examples` 아래에** 두는 방식이 가장 간단합니다.

1. 이 코드가 현재 `/home/<user>/MikuchanRemote/RP2040/mouse_host` 에 있다고 가정하면:

   ```bash
   cd ~/pico/Pico-PIO-USB/examples
   cp -r /home/<user>/MikuchanRemote/RP2040/mouse_host ./mouse_host
   ```

   (이미 `examples/mouse_host`가 있다면 이 단계는 생략하거나, 최신 코드로 덮어쓰면 됩니다.)

2. `examples/CMakeLists.txt` 에 `add_subdirectory(mouse_host)` 추가

   `~/pico/Pico-PIO-USB/examples/CMakeLists.txt` 파일을 열어 마지막 부분에 한 줄을 추가합니다.

   ```cmake
   add_subdirectory(usb_device)
   add_subdirectory(host_hid_to_device_cdc)
   add_subdirectory(test_ll)
   add_subdirectory(mouse_host)      # ← 이 줄 추가
   ```

3. `mouse_host/CMakeLists.txt` 확인

   이 프로젝트에는 이미 `CMakeLists.txt`가 포함되어 있으며, 대략 이런 구성을 가집니다.

   ```cmake
   set(target_name mouse_host)
   add_executable(${target_name})

   target_sources(${target_name} PRIVATE
     main.c
     usb_descriptors.c
     mouse_host.c
     ${PICO_TINYUSB_PATH}/src/portable/raspberrypi/pio_usb/dcd_pio_usb.c
     ${PICO_TINYUSB_PATH}/src/portable/raspberrypi/pio_usb/hcd_pio_usb.c
   )

   target_link_options(${target_name} PRIVATE -Xlinker --print-memory-usage)
   target_compile_options(${target_name} PRIVATE -Wall -Wextra)

   target_compile_definitions(${target_name} PRIVATE PIO_USB_USE_TINYUSB)

   # tusb_config.h 가 있는 현재 디렉터리 포함
   target_include_directories(${target_name} PRIVATE ${CMAKE_CURRENT_LIST_DIR})

   target_link_libraries(${target_name} PRIVATE
     pico_stdlib
     pico_pio_usb
     tinyusb_device
     tinyusb_host
   )

   pico_add_extra_outputs(${target_name})
   ```

   별도의 수정 없이, Pico-PIO-USB의 예제로서 바로 빌드될 수 있습니다.

---

## 4. 빌드 환경 변수 설정

`pico-sdk`의 경로를 환경 변수로 지정합니다.

```bash
export PICO_SDK_PATH=~/pico/pico-sdk
```

새 터미널을 열 때마다 한 번씩만 실행하면 됩니다.

---

## 5. CMake 구성 및 빌드

이제 Pico-PIO-USB 예제 전체를 빌드하는 과정에서 `mouse_host`도 함께 빌드합니다.

```bash
cd ~/pico/Pico-PIO-USB/examples
mkdir -p build
cd build

cmake ..
make mouse_host
```

빌드가 완료되면:

- `~/pico/Pico-PIO-USB/examples/build/mouse_host/mouse_host.uf2`

파일이 생성됩니다.

---

## 6. 펌웨어 플래시 및 실행 확인

1. **Raspberry Pi Pico를 BOOTSEL 모드로** PC에 연결합니다.
   - BOOTSEL 버튼을 누른 상태로 USB 연결 → 대용량 저장장치(RPI-RP2)로 보임
2. 생성된 `mouse_host.uf2` 파일을 RPI-RP2 드라이브에 복사합니다.
3. Pico가 자동으로 리부트되면서 펌웨어가 실행됩니다.
4. PC에서 시리얼 포트를 엽니다.
   - 리눅스: `/dev/ttyACM0` (또는 유사한 이름)
   - 속도: **115200 8N1**

   예:

   ```bash
   screen /dev/ttyACM0 115200
   ```

5. 마우스를 PIO-USB 포트(GP2/GP3)에 연결하고 움직이면,
   터미널에 다음과 비슷한 로그가 출력됩니다.

   ```text
   Mouse L--  dx=3 dy=-1 wheel=0
   Mouse ---  dx=0 dy=0 wheel=1
   ...
   ```

이로써, **아무것도 없는 리눅스 환경에서 SDK와 Pico-PIO-USB를 설치하고,  
이 `mouse_host` 예제를 빌드해 Pico에 올리는 전체 흐름**이 완료됩니다.


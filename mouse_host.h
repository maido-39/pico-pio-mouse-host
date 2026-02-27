/*
 * Mouse host library for Pico-PIO-USB + TinyUSB
 *
 * - RTOS/펌웨어에서 재사용하기 쉽게, 마우스 HID 리포트를
 *   의미 있는 이벤트(mouse_host_event_t)로 변환해 주는 얇은 레이어.
 * - 내부에 while 루프나 블로킹 호출이 없고,
 *   TinyUSB 콜백/루프에서 짧게 호출만 해 주면 됩니다.
 */

#ifndef MOUSE_HOST_H_
#define MOUSE_HOST_H_

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    int8_t dx;
    int8_t dy;
    int8_t wheel;
    uint8_t buttons;   // TinyUSB의 MOUSE_BUTTON_* 비트마스크 그대로 사용
    uint8_t dev_addr;  // TinyUSB host device address
    uint8_t instance;  // HID instance index
} mouse_host_event_t;

typedef void (*mouse_host_callback_t)(const mouse_host_event_t *ev, void *user_data);

// 라이브러리 내부 상태 초기화
void mouse_host_init(void);

// 이벤트 콜백 등록 (NULL 이면 비활성화)
void mouse_host_set_callback(mouse_host_callback_t cb, void *user_data);

// HID 장치가 마운트될 때 TinyUSB의 tuh_hid_mount_cb() 안에서 호출
// 반환값이 true이면 "마우스 인터페이스"로 간주할 수 있습니다.
bool mouse_host_on_mount(uint8_t dev_addr, uint8_t instance);

// HID 장치가 언마운트될 때 TinyUSB의 tuh_hid_umount_cb() 안에서 호출 (옵션)
void mouse_host_on_umount(uint8_t dev_addr, uint8_t instance);

// HID 리포트를 수신했을 때 TinyUSB의 tuh_hid_report_received_cb() 안에서 호출
// 프로토콜이 마우스가 아니면 내부에서 자동으로 무시합니다.
void mouse_host_on_report(uint8_t dev_addr,
                          uint8_t instance,
                          uint8_t const *report,
                          uint16_t len);

#endif /* MOUSE_HOST_H_ */


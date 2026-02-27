/*
 * Raspberry Pi Pico - USB Host: GPIO로 마우스 입력 수신
 * Pico-PIO-USB (https://github.com/sekigon-gonnoc/Pico-PIO-USB) 사용
 *
 * 연결: USB 마우스를 PIO USB 포트(GP2=D+, GP3=D-)에 연결
 * 마우스 리포트는 내장 USB(CDC)로 PC 시리얼에 출력
 */

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "hardware/clocks.h"
#include "pico/stdlib.h"
#include "pico/multicore.h"

#include "pio_usb.h"
#include "tusb.h"
#include "mouse_host.h"

// mouse_host 콜백 함수 프로토타입 (main()에서 사용하므로 미리 선언)
static void mouse_event_logger(const mouse_host_event_t *ev, void *user_data);

//--------------------------------------------------------------------+
// GPIO 설정: PIO USB Host 핀 (D+ = GP2, D- = GP3)
// DPDM이면 D- = D+ + 1 이므로 pin_dp=2 → GP2=D+, GP3=D-
//--------------------------------------------------------------------+
#define PIO_USB_DP_PIN  2
#define PIO_USB_DM_PIN  (PIO_USB_DP_PIN + 1)  // DPDM: DM = DP+1

//--------------------------------------------------------------------+
// Core1: USB Host (PIO USB) - 마우스/키보드 등 HID 처리
//--------------------------------------------------------------------+
void core1_main(void) {
    sleep_ms(10);

    // PIO USB 설정 (GPIO 핀 지정)
    pio_usb_configuration_t pio_cfg = PIO_USB_DEFAULT_CONFIG;
    pio_cfg.pin_dp = PIO_USB_DP_PIN;
    pio_cfg.pinout = PIO_USB_PINOUT_DPDM;

    tuh_configure(1, TUH_CFGID_RPI_PIO_USB_CONFIGURATION, &pio_cfg);
    tuh_init(1);

    while (true) {
        tuh_task();
    }
}

//--------------------------------------------------------------------+
// Core0: USB Device (내장 USB, CDC 시리얼) + Host 콜백
//--------------------------------------------------------------------+
int main(void) {
    // PIO USB는 12MHz 배수 시스템 클록 필요 (기본 125MHz 부적합)
    set_sys_clock_khz(120000, true);

    stdio_init_all();
    sleep_ms(10);

    // 마우스 호스트 라이브러리 초기화 및 콜백 등록
    mouse_host_init();
    mouse_host_set_callback(mouse_event_logger, NULL);

    multicore_reset_core1();
    multicore_launch_core1(core1_main);

    // 내장 USB (CDC)로 PC와 시리얼 통신
    tud_init(0);

    while (true) {
        tud_task();
        tud_cdc_write_flush();
    }
    return 0;
}

//--------------------------------------------------------------------+
// Device CDC (선택: PC에서 보낸 데이터 처리)
//--------------------------------------------------------------------+
void tud_cdc_rx_cb(uint8_t itf) {
    (void)itf;
    char buf[64];
    uint32_t count = tud_cdc_read(buf, sizeof(buf));
    (void)count;
}

//--------------------------------------------------------------------+
// Host HID: 마우스 연결/해제
//--------------------------------------------------------------------+
void tuh_hid_mount_cb(uint8_t dev_addr, uint8_t instance,
                      uint8_t const *desc_report, uint16_t desc_len) {
    (void)desc_report;
    (void)desc_len;

    const char *protocol_str[] = { "None", "Keyboard", "Mouse" };
    uint8_t const itf_protocol = tuh_hid_interface_protocol(dev_addr, instance);

    uint16_t vid, pid;
    tuh_vid_pid_get(dev_addr, &vid, &pid);

    char buf[128];
    int n = sprintf(buf, "[%04x:%04x] HID Protocol = %s\r\n",
                   (int)vid, (int)pid, protocol_str[itf_protocol]);
    tud_cdc_write(buf, (uint32_t)n);
    tud_cdc_write_flush();

    // 라이브러리에 "마우스 인터페이스"임을 알려 주고,
    // 마우스인 경우에만 첫 리포트를 요청한다.
    if (mouse_host_on_mount(dev_addr, instance)) {
        if (!tuh_hid_receive_report(dev_addr, instance)) {
            tud_cdc_write_str("Error: tuh_hid_receive_report\r\n");
            tud_cdc_write_flush();
        }
    }
}

void tuh_hid_umount_cb(uint8_t dev_addr, uint8_t instance) {
    (void)instance;
    char buf[64];
    int n = sprintf(buf, "[%u] HID unmounted\r\n", dev_addr);
    tud_cdc_write(buf, (uint32_t)n);
    tud_cdc_write_flush();
}

//--------------------------------------------------------------------+
// 마우스 이벤트를 CDC 텍스트로 출력 (라이브러리 콜백 예시)
//--------------------------------------------------------------------+
static void mouse_event_logger(const mouse_host_event_t *ev, void *user_data) {
    (void)user_data;

    char l = (ev->buttons & MOUSE_BUTTON_LEFT)   ? 'L' : '-';
    char m = (ev->buttons & MOUSE_BUTTON_MIDDLE) ? 'M' : '-';
    char r = (ev->buttons & MOUSE_BUTTON_RIGHT)  ? 'R' : '-';

    char buf[48];
    int n = sprintf(buf, "[MH] dev=%u inst=%u  %c%c%c  dx=%d dy=%d wheel=%d\r\n",
                   ev->dev_addr, ev->instance,
                   l, m, r, ev->dx, ev->dy, ev->wheel);
    tud_cdc_write(buf, (uint32_t)n);
    tud_cdc_write_flush();
}

//--------------------------------------------------------------------+
// Host HID: 수신된 리포트 (마우스만 처리)
//--------------------------------------------------------------------+
void tuh_hid_report_received_cb(uint8_t dev_addr, uint8_t instance,
                                uint8_t const *report, uint16_t len) {
    mouse_host_on_report(dev_addr, instance, report, len);

    if (!tuh_hid_receive_report(dev_addr, instance)) {
        tud_cdc_write_str("Error: tuh_hid_receive_report\r\n");
        tud_cdc_write_flush();
    }
}

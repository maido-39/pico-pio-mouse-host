/*
 * Mouse host library implementation
 *
 * TinyUSB 호스트 HID 콜백에서 들어온 리포트를
 * mouse_host_event_t 구조체로 변환해서 콜백으로 넘겨 줍니다.
 * - 블로킹 호출이나 루프를 포함하지 않으므로,
 *   ZMK 같은 리얼타임 펌웨어에서 안전하게 사용할 수 있습니다.
 */

#include "mouse_host.h"

#include "tusb.h"  // hid_mouse_report_t, HID_ITF_PROTOCOL_MOUSE, MOUSE_BUTTON_*

static mouse_host_callback_t s_callback = NULL;
static void *s_callback_user_data = NULL;

void mouse_host_init(void) {
    s_callback = NULL;
    s_callback_user_data = NULL;
}

void mouse_host_set_callback(mouse_host_callback_t cb, void *user_data) {
    s_callback = cb;
    s_callback_user_data = user_data;
}

bool mouse_host_on_mount(uint8_t dev_addr, uint8_t instance) {
    (void)dev_addr;
    // 현재는 프로토콜이 마우스인지 여부만 사용
    uint8_t const itf_protocol = tuh_hid_interface_protocol(dev_addr, instance);
    return itf_protocol == HID_ITF_PROTOCOL_MOUSE;
}

void mouse_host_on_umount(uint8_t dev_addr, uint8_t instance) {
    (void)dev_addr;
    (void)instance;
    // 필요하다면 나중에 언마운트 이벤트를 콜백으로 전달하도록 확장할 수 있습니다.
}

void mouse_host_on_report(uint8_t dev_addr,
                          uint8_t instance,
                          uint8_t const *report,
                          uint16_t len) {
    (void)len;

    if (tuh_hid_interface_protocol(dev_addr, instance) != HID_ITF_PROTOCOL_MOUSE) {
        return;
    }

    hid_mouse_report_t const *r = (hid_mouse_report_t const *)report;

    mouse_host_event_t ev;
    ev.dx = r->x;
    ev.dy = r->y;
    ev.wheel = r->wheel;
    ev.buttons = r->buttons;
    ev.dev_addr = dev_addr;
    ev.instance = instance;

    if (s_callback) {
        s_callback(&ev, s_callback_user_data);
    }
}


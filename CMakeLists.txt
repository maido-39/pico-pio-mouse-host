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

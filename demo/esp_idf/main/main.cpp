// SPDX-License-Identifier: Apache-2.0
// mame, kome and awa in one program: choose one on the display, and it speaks. What you
// type in the monitor is spoken by the chosen one. app.h and the files it includes are
// the same as in the Arduino sketch (demo/arduino/ThreeVoices).
#include <stdio.h>
#include "app.h"
#include "driver/uart.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#if CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
#include "driver/usb_serial_jtag.h"
#endif

static void open_console() {
#if CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
  usb_serial_jtag_driver_config_t c = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
  c.rx_buffer_size = 1024;  // room for a long line
  ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&c));
#else
  ESP_ERROR_CHECK(uart_driver_install((uart_port_t)CONFIG_ESP_CONSOLE_UART_NUM, 1024, 0, 0, nullptr, 0));
#endif
}

/// Reads what has come in, without waiting.
static int read_console(char *out, size_t size) {
#if CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
  return usb_serial_jtag_read_bytes(out, size, 0);
#else
  return uart_read_bytes((uart_port_t)CONFIG_ESP_CONSOLE_UART_NUM, out, size, 0);
#endif
}

static App app;

extern "C" void app_main(void) {
  open_console();
  app.begin();
  while (true) {
    char typed[64];
    for (int n; (n = read_console(typed, sizeof typed)) > 0;)
      for (int i = 0; i < n; i++) app.type(typed[i]);
    app.update();
    vTaskDelay(pdMS_TO_TICKS(15));
  }
}

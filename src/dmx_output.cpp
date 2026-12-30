#include "dmx_output.h"

#include <driver/uart.h>

namespace {
constexpr uart_port_t DMX_UART = UART_NUM_1;
constexpr int DMX_BAUD = 250000;
constexpr int BREAK_BITS = 44;  // 176 us bei 4 us pro Bit (Minimum: 92 us)

// Index 0 ist der Startcode und bleibt 0.
uint8_t slots[DmxOutput::SLOTS + 1] = {0};
portMUX_TYPE slotsMux = portMUX_INITIALIZER_UNLOCKED;

void dmxTask(void *) {
  static uint8_t frame[sizeof(slots)];
  for (;;) {
    portENTER_CRITICAL(&slotsMux);
    memcpy(frame, slots, sizeof(frame));
    portEXIT_CRITICAL(&slotsMux);

    // Ohne TX-Ringpuffer kehrt der Aufruf erst nach dem Break zurueck.
    // Dieser Break leitet das naechste Paket ein, die Pause danach ist
    // dessen Mark-After-Break (mindestens 12 us, hoechstens 1 s).
    uart_write_bytes_with_break(DMX_UART, frame, sizeof(frame), BREAK_BITS);
    delayMicroseconds(20);
    vTaskDelay(1);
  }
}
}  // namespace

namespace DmxOutput {

bool begin(uint8_t txPin, uint8_t dirPin) {
  uart_config_t config = {};
  config.baud_rate = DMX_BAUD;
  config.data_bits = UART_DATA_8_BITS;
  config.parity = UART_PARITY_DISABLE;
  config.stop_bits = UART_STOP_BITS_2;
  config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
  config.source_clk = UART_SCLK_DEFAULT;

  if (uart_driver_install(DMX_UART, 256, 0, 0, nullptr, 0) != ESP_OK) return false;
  if (uart_param_config(DMX_UART, &config) != ESP_OK) return false;
  if (uart_set_pin(DMX_UART, txPin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK) return false;

  // Treiber erst freigeben, wenn die Leitung definiert auf Ruhepegel liegt.
  pinMode(dirPin, OUTPUT);
  digitalWrite(dirPin, HIGH);

  return xTaskCreatePinnedToCore(dmxTask, "dmx", 3072, nullptr, 5, nullptr, 1) == pdPASS;
}

void setSlots(const uint8_t *data, uint16_t count) {
  if (count > SLOTS) count = SLOTS;
  portENTER_CRITICAL(&slotsMux);
  memcpy(&slots[1], data, count);
  portEXIT_CRITICAL(&slotsMux);
}

void clear() {
  portENTER_CRITICAL(&slotsMux);
  memset(&slots[1], 0, SLOTS);
  portEXIT_CRITICAL(&slotsMux);
}

}  // namespace DmxOutput

#include "ring_input.h"
#include "stm32f103_hal_bare.h"

#define CALIBRATION_SAMPLES 32U
#define SAMPLE_PERIOD_MS    20U
#define REPORT_PERIOD_MS    200U

int main(void) {
    board_init();

    uart1_write_str("\r\nRingConController booted (STM32F103 Bare-Metal)\r\n");

    /* Calibrate neutral position: average several samples at startup. */
    uint32_t sum = 0U;
    uint32_t count = 0U;
    for (uint32_t i = 0U; i < CALIBRATION_SAMPLES; i++) {
        uint16_t raw;
        if (board_adc1_read(&raw)) {
            sum += raw;
            count++;
        }
    }

    if (count == 0U) {
        uart1_write_str("ADC error: calibration failed\r\n");
        while (1) {
            board_sleep_wfi();
        }
    }

    uint16_t center_raw = (uint16_t)(sum / count);
    RingInput ring;
    ring_input_init(&ring, center_raw);

    uart1_write_str("Calibrated neutral ADC=");
    uart1_write_uint(center_raw);
    uart1_write_str("\r\nMove slider: left = SQUEEZE, right = PULL\r\n");

    uint16_t last_raw = center_raw;
    uint32_t now = board_millis();
    uint32_t last_sample_ms = now;
    uint32_t last_report_ms = now;

    while (1) {
        now = board_millis();

        if ((now - last_sample_ms) >= SAMPLE_PERIOD_MS) {
            last_sample_ms = now;
            uint16_t raw;
            if (board_adc1_read(&raw)) {
                last_raw = raw;
                ring_input_update(&ring, raw);
                board_led_set(ring.state != RING_STATE_NEUTRAL);

                if (ring.state_changed) {
                    uart1_write_str("EVENT: -> ");
                    uart1_write_str(ring_state_name(ring.state));
                    uart1_write_str("\r\n");
                }
            }
        }

        if ((now - last_report_ms) >= REPORT_PERIOD_MS) {
            last_report_ms = now;
            uart1_write_str("raw=");
            uart1_write_uint(last_raw);
            uart1_write_str(" bend=");
            uart1_write_int(ring.bend);
            uart1_write_str(" state=");
            uart1_write_str(ring_state_name(ring.state));
            uart1_write_str("\r\n");
        }

        /* Sleep until the next 1 ms SysTick interrupt. */
        board_sleep_wfi();
    }

    return 0;
}

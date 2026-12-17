#include "i2c1.h"
#include "mpu6050.h"
#include "ring_game.h"
#include "ring_history.h"
#include "ring_input.h"
#include "ring_motion.h"
#include "ring_rep.h"
#include "ssd1306.h"
#include "stm32f103_hal_bare.h"

#define CALIBRATION_SAMPLES 32U
#define SAMPLE_PERIOD_MS 20U
#define REPORT_PERIOD_MS 200U
#define DISPLAY_PERIOD_MS 500U
#define OLED_ATTEMPTS 3U

/* Explain why the OLED did not answer: bus problem vs. wrong address vs. wiring. */
static void report_oled_failure(void) {
    uart1_write_str("OLED: no answer at 0x");
    uart1_write_hex(SSD1306_ADDRESS, 2U);
    uart1_write_str(" (reason: ");
    uart1_write_str(i2c1_status_name(i2c1_status()));
    uart1_write_str(", SR1=0x");
    uart1_write_hex(i2c1_last_sr1(), 8U);
    uart1_write_str(" SR2=0x");
    uart1_write_hex(i2c1_last_sr2(), 8U);
    uart1_write_str(")\r\n");

    uart1_write_str("I2C scan:");
    uint32_t found = 0U;
    for (uint16_t addr = 0x08U; addr <= 0x77U; addr++) {
        if (i2c1_probe((uint8_t)addr)) {
            uart1_write_str(" 0x");
            uart1_write_hex((uint32_t)addr, 2U);
            found++;
        }
        I2cStatus status = i2c1_status();
        if ((status == I2C_STATUS_START) || (status == I2C_STATUS_BUSY)) {
            uart1_write_str(" (scan aborted: ");
            uart1_write_str(i2c1_status_name(status));
            uart1_write_str(")");
            break;
        }
    }
    if (found == 0U) {
        uart1_write_str(" no devices found");
    }
    uart1_write_str("\r\n");
    uart1_write_str("Check wiring: SDA=PB7, SCL=PB6, 4.7k pull-ups from both lines to 3V3\r\n");
}

static bool oled_start(void) {
    for (uint32_t attempt = 0U; attempt < OLED_ATTEMPTS; attempt++) {
        i2c1_init();
        if (ssd1306_init()) {
            return true;
        }
        board_delay_ms(50U);
    }
    return false;
}

static void report_imu_failure(void) {
    uart1_write_str("MPU6050: not available (");
    I2cStatus status = i2c1_status();
    if (status != I2C_STATUS_OK) {
        uart1_write_str(i2c1_status_name(status));
    } else {
        uart1_write_str("wrong WHO_AM_I");
    }
    uart1_write_str(") - motion disabled\r\n");
}

static void update_display(const RingInput* ring, const RingRepCounter* reps, const RingGame* game,
                           const RingMotion* motion, bool imu_ok) {
    uint8_t x;

    ssd1306_clear();

    ssd1306_draw_text(0U, 0U, "RING CON");

    x = ssd1306_draw_text(0U, 1U, "SCORE ");
    x = ssd1306_draw_uint(x, 1U, game->score);
    x = ssd1306_draw_text(x, 1U, "/");
    (void)ssd1306_draw_uint(x, 1U, RING_GAME_TARGET_SCORE);

    x = ssd1306_draw_text(0U, 2U, "TIME ");
    x = ssd1306_draw_uint(x, 2U, ring_game_time_left_ms(game) / 1000U);
    x = ssd1306_draw_text(x, 2U, "S  REP ");
    (void)ssd1306_draw_uint(x, 2U, reps->completed_reps);

    x = ssd1306_draw_text(0U, 3U, "CHARGE ");
    x = ssd1306_draw_uint(x, 3U, ring_game_charge_percent(game));
    (void)ssd1306_draw_text(x, 3U, "%");

    x = ssd1306_draw_text(0U, 4U, "STATE ");
    (void)ssd1306_draw_text(x, 4U, ring_state_name(ring->state));

    x = ssd1306_draw_text(0U, 5U, "BEST ");
    x = ssd1306_draw_uint(x, 5U, game->best_score);
    x = ssd1306_draw_text(x, 5U, "  LVL ");
    (void)ssd1306_draw_uint(x, 5U, game->level);

    x = ssd1306_draw_text(0U, 6U, "SWING ");
    if (imu_ok) {
        x = ssd1306_draw_uint(x, 6U, ring_motion_swing_dps(motion));
        x = ssd1306_draw_text(x, 6U, " ST ");
        (void)ssd1306_draw_uint(x, 6U, motion->strikes);
    } else {
        (void)ssd1306_draw_text(x, 6U, "- NO IMU");
    }

    x = ssd1306_draw_text(0U, 7U, "ROUND ");
    x = ssd1306_draw_uint(x, 7U, game->round);
    x = ssd1306_draw_text(x, 7U, " TILT ");
    (void)ssd1306_draw_int(x, 7U, motion->tilt);
}

int main(void) {
    board_init();
    /* The SSD1306 needs a moment after power-up before it answers on I2C. */
    board_delay_ms(100U);

    uart1_write_str("\r\nRingConController booted (STM32F103 Bare-Metal)\r\n");

    bool oled_ok = oled_start();
    if (oled_ok) {
        uart1_write_str("OLED: OK at 0x");
        uart1_write_hex(SSD1306_ADDRESS, 2U);
        uart1_write_str("\r\n");
    } else {
        report_oled_failure();
        uart1_write_str("Game continues without the screen.\r\n");
    }

    bool imu_ok = mpu6050_init();
    if (imu_ok) {
        uart1_write_str("MPU6050: OK at 0x");
        uart1_write_hex(MPU6050_ADDRESS, 2U);
        uart1_write_str("\r\n");
    } else {
        report_imu_failure();
    }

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
    RingRepCounter reps;
    RingGame game;
    RingMotion motion;

    uint32_t now = board_millis();
    ring_input_init(&ring, center_raw);
    ring_rep_init(&reps);
    ring_game_init(&game, now);
    ring_motion_init(&motion);
    ring_history_reset();

    uart1_write_str("Calibrated neutral ADC=");
    uart1_write_uint(center_raw);
    uart1_write_str("\r\nSQUEEZE hold+release = ATTACK; PULL hold+release = GUARD\r\n");
    uart1_write_str("Shake the IMU = STRIKE\r\n");
    uart1_write_str("Round: 30s, target 30 points\r\n");
    uart1_write_str("--- ROUND 1 START ---\r\n");

    if (oled_ok) {
        update_display(&ring, &reps, &game, &motion, imu_ok);
        oled_ok = ssd1306_flush();
    }

    uint16_t last_raw = center_raw;
    uint32_t last_sample_ms = now;
    uint32_t last_report_ms = now;
    uint32_t last_display_ms = now;

    while (1) {
        now = board_millis();

        if ((now - last_sample_ms) >= SAMPLE_PERIOD_MS) {
            last_sample_ms = now;
            uint16_t raw;
            if (board_adc1_read(&raw)) {
                last_raw = raw;
                ring_input_update(&ring, raw);

                bool squeezing = (ring.state == RING_STATE_SQUEEZE);
                bool pulling = (ring.state == RING_STATE_PULL);

                RingEvent rep_event = ring_rep_update(&reps, ring.state, now);

                board_led_set(ring.state != RING_STATE_NEUTRAL);

                /* Read the IMU first: a strike and the current tilt feed the game. */
                bool motion_strike = false;
                if (imu_ok) {
                    Mpu6050Sample sample;
                    if (mpu6050_read(&sample)) {
                        if (ring_motion_update(&motion, &sample, now)) {
                            motion_strike = true;
                            uart1_write_str("STRIKE! #");
                            uart1_write_uint(motion.strikes);
                            uart1_write_str(" swing=");
                            uart1_write_uint(ring_motion_swing_dps(&motion));
                            uart1_write_str("dps tilt=");
                            uart1_write_int(motion.tilt);
                            uart1_write_str("\r\n");
                        }
                    }
                }

                RingGameResult game_result =
                    ring_game_update(&game, squeezing, pulling, motion_strike, motion.tilt, now);

                /* 500 ms sliding window: average bend and peak swing. */
                ring_history_add(ring.bend,
                                 (uint16_t)(imu_ok ? ring_motion_swing_dps(&motion) : 0U));

                if (ring.state_changed) {
                    uart1_write_str("EVENT: -> ");
                    uart1_write_str(ring_state_name(ring.state));
                    uart1_write_str("\r\n");
                }

                if (rep_event == RING_EVENT_SQUEEZE_START) {
                    uart1_write_str("SQUEEZE_START\r\n");
                } else if (rep_event == RING_EVENT_SQUEEZE_END) {
                    uart1_write_str("SQUEEZE_END  REP #");
                    uart1_write_uint(reps.completed_reps);
                    uart1_write_str(" held=");
                    uart1_write_uint(reps.squeeze_hold_ms);
                    uart1_write_str("ms\r\n");
                }

                if (game_result.strike_attack) {
                    uart1_write_str("STRIKE ATTACK! +");
                    uart1_write_uint(game.last_points);
                    uart1_write_str(" score=");
                    uart1_write_uint(game.score);
                    uart1_write_str("/");
                    uart1_write_uint(RING_GAME_TARGET_SCORE);
                    uart1_write_str("\r\n");
                } else if (game_result.attack) {
                    uart1_write_str("ATTACK! +");
                    uart1_write_uint(game.last_points);
                    uart1_write_str(" score=");
                    uart1_write_uint(game.score);
                    uart1_write_str("/");
                    uart1_write_uint(RING_GAME_TARGET_SCORE);
                    uart1_write_str("\r\n");
                } else if (game_result.miss) {
                    uart1_write_str("MISS! hold SQUEEZE longer\r\n");
                }

                if (game_result.guard) {
                    uart1_write_str("GUARD! +");
                    uart1_write_uint(game.last_points);
                    uart1_write_str(" score=");
                    uart1_write_uint(game.score);
                    uart1_write_str("/");
                    uart1_write_uint(RING_GAME_TARGET_SCORE);
                    uart1_write_str("\r\n");
                }

                if (game_result.round_end) {
                    uart1_write_str("--- ROUND END: ");
                    uart1_write_str(game_result.round_won ? "WON" : "LOST");
                    uart1_write_str(" best=");
                    uart1_write_uint(game.best_score);
                    uart1_write_str(" level=");
                    uart1_write_uint(game.level);
                    uart1_write_str(" ---\r\n--- ROUND ");
                    uart1_write_uint(game.round);
                    uart1_write_str(" START ---\r\n");
                }
            }
        }

        if ((now - last_report_ms) >= REPORT_PERIOD_MS) {
            last_report_ms = now;
            uart1_write_str("raw=");
            uart1_write_uint(last_raw);
            uart1_write_str(" filt=");
            uart1_write_uint(ring.filtered_raw);
            uart1_write_str(" bend=");
            uart1_write_int(ring.bend);
            uart1_write_str(" state=");
            uart1_write_str(ring_state_name(ring.state));
            uart1_write_str(" charge=");
            uart1_write_uint(ring_game_charge_percent(&game));
            uart1_write_str("% left=");
            uart1_write_uint(ring_game_time_left_ms(&game) / 1000U);
            uart1_write_str("s score=");
            uart1_write_uint(game.score);
            uart1_write_str("/");
            uart1_write_uint(RING_GAME_TARGET_SCORE);
            uart1_write_str(" lvl=");
            uart1_write_uint(game.level);
            uart1_write_str(" reps=");
            uart1_write_uint(reps.completed_reps);
            uart1_write_str(" tilt=");
            uart1_write_int(motion.tilt);
            uart1_write_str(" swing=");
            uart1_write_uint(ring_motion_swing_dps(&motion));
            uart1_write_str("dps str=");
            uart1_write_uint(motion.strikes);
            uart1_write_str(" avgBend=");
            uart1_write_int(ring_history_avg_bend());
            uart1_write_str(" peakSwing=");
            uart1_write_uint(ring_history_peak_swing());
            uart1_write_str("\r\n");
        }

        if (oled_ok && ((now - last_display_ms) >= DISPLAY_PERIOD_MS)) {
            last_display_ms = now;
            update_display(&ring, &reps, &game, &motion, imu_ok);
            if (!ssd1306_flush()) {
                oled_ok = false;
                uart1_write_str("OLED: I2C error, display disabled\r\n");
            }
        }

        /* Sleep until the next 1 ms SysTick interrupt. */
        board_sleep_wfi();
    }

    return 0;
}

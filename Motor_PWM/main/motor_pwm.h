#ifndef MOTOR_PWM_H
#define MOTOR_PWM_H

#include "driver/ledc.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_err.h"

/* ================= CONFIGURACIÓN ================= */

#define MOTOR_PWM_GPIO      26   // ENA (L298N)
#define MOTOR_IN1_GPIO      27
#define MOTOR_IN2_GPIO      14

#define MOTOR_PWM_TIMER     LEDC_TIMER_0
#define MOTOR_PWM_CHANNEL   LEDC_CHANNEL_0
#define MOTOR_PWM_MODE      LEDC_HIGH_SPEED_MODE
#define MOTOR_PWM_RES       LEDC_TIMER_10_BIT
#define MOTOR_PWM_MAX_DUTY  1023

static const char *MOTOR_TAG = "MOTOR";

/* ================= INICIALIZACIÓN ================= */

static inline esp_err_t motor_init(uint32_t freq_hz)
{
    /* Configurar pines de dirección */
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << MOTOR_IN1_GPIO) |
                        (1ULL << MOTOR_IN2_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&io_conf));

    /* Configurar PWM */
    ledc_timer_config_t timer_conf = {
        .speed_mode = MOTOR_PWM_MODE,
        .timer_num = MOTOR_PWM_TIMER,
        .duty_resolution = MOTOR_PWM_RES,
        .freq_hz = freq_hz,
        .clk_cfg = LEDC_AUTO_CLK
    };

    ledc_channel_config_t channel_conf = {
        .gpio_num = MOTOR_PWM_GPIO,
        .speed_mode = MOTOR_PWM_MODE,
        .channel = MOTOR_PWM_CHANNEL,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = MOTOR_PWM_TIMER,
        .duty = 0,
        .hpoint = 0
    };

    ESP_ERROR_CHECK(ledc_timer_config(&timer_conf));
    ESP_ERROR_CHECK(ledc_channel_config(&channel_conf));

    ESP_LOGI(MOTOR_TAG, "Motor inicializado (PWM %lu Hz)", freq_hz);

    return ESP_OK;
}

/* ================= DIRECCIÓN ================= */

static inline void motor_forward(void)
{
    gpio_set_level(MOTOR_IN1_GPIO, 1);
    gpio_set_level(MOTOR_IN2_GPIO, 0);
    ESP_LOGI(MOTOR_TAG, "Dirección: Adelante");
}

static inline void motor_backward(void)
{
    gpio_set_level(MOTOR_IN1_GPIO, 0);
    gpio_set_level(MOTOR_IN2_GPIO, 1);
    ESP_LOGI(MOTOR_TAG, "Dirección: Atrás");
}

static inline void motor_brake(void)
{
    gpio_set_level(MOTOR_IN1_GPIO, 0);
    gpio_set_level(MOTOR_IN2_GPIO, 0);
    ESP_LOGI(MOTOR_TAG, "Motor detenido");
}

/* ================= VELOCIDAD ================= */

static inline esp_err_t motor_set_speed(float duty_percent)
{
    if (duty_percent < 0) duty_percent = 0;
    if (duty_percent > 100) duty_percent = 100;

    uint32_t duty_value =
        (uint32_t)((duty_percent / 100.0) * MOTOR_PWM_MAX_DUTY);

    ESP_ERROR_CHECK(
        ledc_set_duty(MOTOR_PWM_MODE, MOTOR_PWM_CHANNEL, duty_value));

    ESP_ERROR_CHECK(
        ledc_update_duty(MOTOR_PWM_MODE, MOTOR_PWM_CHANNEL));

    ESP_LOGI(MOTOR_TAG, "Velocidad: %.1f %%", duty_percent);

    return ESP_OK;
}

#endif
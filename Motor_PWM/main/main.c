#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "motor_pwm.h"

#define TAG "MAIN"

void app_main(void)
{
    ESP_LOGI(TAG, "Control completo Motor DC");

    // 5 kHz (más compatible con L298N)
    motor_init(5000);

    while (1)
    {
        /* ================= ADELANTE ================= */
        motor_forward();

        for (float speed = 30; speed <= 100; speed += 10)
        {
            motor_set_speed(speed);
            vTaskDelay(pdMS_TO_TICKS(800));
        }

        vTaskDelay(pdMS_TO_TICKS(2000));

        motor_brake();
        vTaskDelay(pdMS_TO_TICKS(2000));

        /* ================= ATRÁS ================= */
        motor_backward();

        for (float speed = 30; speed <= 100; speed += 10)
        {
            motor_set_speed(speed);
            vTaskDelay(pdMS_TO_TICKS(800));
        }

        vTaskDelay(pdMS_TO_TICKS(2000));

        motor_brake();
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}
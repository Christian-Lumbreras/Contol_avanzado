#include <stdio.h>
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h"

#define LOG_LOCAL_LEVEL ESP_LOG_DEBUG
#include "esp_log.h"
#include "esp_err.h"

#define LED 2   // LED embebido en GPIO2 (ESP32)

static uint8_t led_level = 0; 
static uint8_t count = 0;
static const char *TAG = "Inicializacion";

TimerHandle_t blink_timer;   // Handle del timer

// -------------------- Inicializar LED --------------------
esp_err_t init_led(void){
    gpio_reset_pin(LED);
    esp_err_t err = gpio_set_direction(LED, GPIO_MODE_OUTPUT);
    
    if (err == ESP_OK){
        ESP_LOGI(TAG, "El LED se inicializo correctamente en GPIO %d", LED);
        ESP_LOGD(TAG, "Debug: init_led() regreso ESP_OK");
    } else {                
        ESP_LOGE(TAG, "El LED fallo en inicializarse.");
    }
    
    return err;
}

// -------------------- Función de parpadeo --------------------
void blink_led_callback(TimerHandle_t xTimer){
    
    led_level = !led_level;
    gpio_set_level(LED, led_level);

    ESP_LOGD(TAG, "Debug: parpadeo del LED, siguiente estado = %u", led_level);
    ESP_LOGI(TAG, "El estado del LED cambio");

    count++;
    if (count > 30) count = 0;

    if (count < 10){
        ESP_LOGI(TAG, "Log de info");
    } 
    else if (count < 20){
        ESP_LOGW(TAG, "Log de warning");
    } 
    else {
        ESP_LOGE(TAG, "Log de error");
    }
}

// -------------------- app_main --------------------
void app_main(void){

    esp_log_level_set(TAG, ESP_LOG_DEBUG);

    ESP_ERROR_CHECK(init_led());

    // Crear timer periódico de 1 segundo
    blink_timer = xTimerCreate(
        "BlinkTimer",               // Nombre
        pdMS_TO_TICKS(1000),        // Periodo 1000 ms
        pdTRUE,                     // Auto-reload (periódico)
        NULL,                       // ID
        blink_led_callback          // Callback
    );

    if (blink_timer == NULL){
        ESP_LOGE(TAG, "No se pudo crear el timer");
        return;
    }

    // Iniciar el timer
    if (xTimerStart(blink_timer, 0) != pdPASS){
        ESP_LOGE(TAG, "No se pudo iniciar el timer");
        return;
    }

    ESP_LOGI(TAG, "Timer iniciado correctamente");

    // Ya no necesitamos while con delay
}
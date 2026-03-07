#include <stdio.h>              // Librería estándar de C
#include <stdint.h>             // Tipos de datos de tamaño fijo (uint8_t, etc.)
#include "driver/gpio.h"        // Control de pines GPIO del ESP32
#include "freertos/FreeRTOS.h"  // Núcleo del sistema operativo FreeRTOS
#include "freertos/task.h"      // Manejo de tareas (aunque aquí no se usan)
#include "esp_log.h"            // Sistema de logs (ESP_LOGI, ESP_LOGE, etc.)
#include "freertos/timers.h"    // Manejo de timers de FreeRTOS

#define LED GPIO_NUM_2           // Define el GPIO 2 como el pin del LED

uint8_t led_level = 0;          // Variable que guarda el estado del LED (0 = OFF, 1 = ON)
uint8_t count = 0;              // Variable declarada pero NO usada
int timer_interval = 2000;      // Intervalo del timer en milisegundos (2 segundos)
int timerId = 1;                // Identificador del timer

TimerHandle_t xTimers;          // Variable que almacena el timer creado

static const char *TAG = "Logging"; // Etiqueta para identificar los mensajes en consola

// Declaración de funciones
esp_err_t init_led(void);       // Función para inicializar el LED
esp_err_t blink_led(void);      // Función para cambiar el estado del LED
esp_err_t set_timer(void);      // Función para crear e iniciar el timer

// ===== FUNCIÓN PARA INICIALIZAR EL LED =====
esp_err_t init_led(void){
    gpio_reset_pin(LED);        // Reinicia la configuración del pin LED
    esp_err_t err = gpio_set_direction(LED, GPIO_MODE_OUTPUT); // Configura el pin como salida

    if (err == ESP_OK){         // Verifica si la configuración fue correcta
        ESP_LOGI(TAG, "El led se inicializo correctamente %d", LED); // Mensaje informativo
        ESP_LOGD(TAG, "Debug: init_led() regreso ESP-OK");           // Mensaje de depuración
    } else{
        ESP_LOGE(TAG, "Fallo la inicializacion del led");            // Mensaje de error
    }

    return err;                 // Regresa el estado de la operación
}

// ===== FUNCIÓN PARA CAMBIAR EL ESTADO DEL LED =====
esp_err_t blink_led(void){
    ESP_LOGD(TAG, "Debug: parpadeo del siguiente estado=%u", led_level); // Log de depuración
    ESP_LOGI(TAG, "El estado del led cambio");                            // Log informativo

    led_level = !led_level;     // Invierte el estado del LED (0 → 1, 1 → 0)

    return gpio_set_level(LED, led_level); // Aplica el nuevo estado al GPIO
}

// ===== FUNCIÓN CALLBACK DEL TIMER =====
void vTimerCallback(TimerHandle_t pxTimer){
    ESP_LOGI(TAG, "Event was called from timer"); // Mensaje cuando el timer se ejecuta
    blink_led();                                  // Llama a la función que cambia el LED
}

// ===== FUNCIÓN PARA CREAR E INICIAR EL TIMER =====
esp_err_t set_timer(void){
    ESP_LOGI(TAG, "Inicialización del timer"); // Mensaje informativo

    xTimers = xTimerCreate(
        "timer",                               // Nombre del timer
        pdMS_TO_TICKS(timer_interval),         // Periodo del timer en ticks
        pdTRUE,                                // Timer periódico (se repite)
        (void*)timerId,                        // ID del timer
        vTimerCallback                         // Función que se ejecuta al vencer el timer
    );

    if (xTimers == NULL){                      // Verifica si el timer se creó correctamente
        ESP_LOGE(TAG, "El timer no se creo de manera adecuada"); // Error al crear timer
    } else{
        if (xTimerStart(xTimers, 0) != pdPASS){ // Intenta iniciar el timer
            ESP_LOGE(TAG, "El timer no se puede inicializar ");  // Error al iniciar timer
        }
    }

    return ESP_OK;                             // Regresa OK si todo salió bien
}

// ===== FUNCIÓN PRINCIPAL DEL PROGRAMA =====
void app_main(void){
    init_led();    // Inicializa el GPIO del LED
    set_timer();   // Crea e inicia el timer que hará parpadear el LED
}
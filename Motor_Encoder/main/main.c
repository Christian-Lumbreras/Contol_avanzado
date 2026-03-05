#include "encoder_pcnt.h"

// Variables globales definidas
encoder_data_t encoder_data = {0};
static const char *TAG = "ENCODER_PCNT";

// ═══════════════════════════════════════════════════════════════════════════════
// CONFIGURACIÓN PCNT INTERNA
// ═══════════════════════════════════════════════════════════════════════════════
static void pcnt_config(void)
{
    ESP_LOGI(TAG, "🔧 Config PCNT: A=GPIO%d, B=GPIO%d", ENCODER_A_PIN, ENCODER_B_PIN);

    // 1. Configurar GPIOs con pull-up interno
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << ENCODER_A_PIN) | (1ULL << ENCODER_B_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);

    // 2. CANAL 0: A=pulso, B=control (quadrature x4)
    pcnt_config_t pcnt_config0 = {
        .pulse_gpio_num = ENCODER_A_PIN,    // Pulso principal
        .ctrl_gpio_num = ENCODER_B_PIN,     // Control dirección
        .channel = PCNT_CHANNEL_0,
        .unit = PCNT_UNIT,
        .pos_mode = PCNT_COUNT_INC,         // ↑ en A
        .neg_mode = PCNT_COUNT_DIS,         // ↓ en A no cuenta
        .lctrl_mode = PCNT_MODE_REVERSE,    // B=0 → contar ↓
        .hctrl_mode = PCNT_MODE_KEEP,       // B=1 → contar ↑
        .counter_h_lim = 32767,
        .counter_l_lim = -32767,
    };
    ESP_ERROR_CHECK(pcnt_unit_config(&pcnt_config0));

    // 3. CANAL 1: B=pulso, A=control (x4 completo)
    pcnt_config_t pcnt_config1 = {
        .pulse_gpio_num = ENCODER_B_PIN,
        .ctrl_gpio_num = ENCODER_A_PIN,
        .channel = PCNT_CHANNEL_1,
        .unit = PCNT_UNIT,
        .pos_mode = PCNT_COUNT_INC,
        .neg_mode = PCNT_COUNT_DIS,
        .lctrl_mode = PCNT_MODE_KEEP,
        .hctrl_mode = PCNT_MODE_REVERSE,
        .counter_h_lim = 32767,
        .counter_l_lim = -32767,
    };
    ESP_ERROR_CHECK(pcnt_unit_config(&pcnt_config1));

    // 4. Filtro anti-ruido (~1.25µs)
    pcnt_set_filter_value(PCNT_UNIT, 100);
    pcnt_filter_enable(PCNT_UNIT);

    // 5. Reset e iniciar contador
    pcnt_counter_clear(PCNT_UNIT);
    pcnt_counter_resume(PCNT_UNIT);

    ESP_LOGI(TAG, "✅ PCNT x4 configurado correctamente");
}

// ═══════════════════════════════════════════════════════════════════════════════
// INICIALIZACIÓN
// ═══════════════════════════════════════════════════════════════════════════════
esp_err_t encoder_pcnt_init(void)
{
    encoder_data.last_time = xTaskGetTickCount();
    pcnt_config();
    return ESP_OK;
}

// ═══════════════════════════════════════════════════════════════════════════════
// TAREA PRINCIPAL (Posición + RPM)
// ═══════════════════════════════════════════════════════════════════════════════
void encoder_pcnt_print_task(void *pvParameter)
{
    int16_t raw_count;
    int32_t last_position = 0;
    
    ESP_LOGI(TAG, "🚀 Tarea RPM iniciada - Muestreo %dms", RPM_SAMPLE_TIME_MS);
    
    while (1) {
        // Leer contador raw
        pcnt_get_counter_value(PCNT_UNIT, &raw_count);
        encoder_data.position = raw_count;
        
        // Calcular delta posición
        encoder_data.delta_position = encoder_data.position - last_position;
        
        // Calcular RPM
        TickType_t current_time = xTaskGetTickCount();
        uint32_t delta_time_ms = (current_time - encoder_data.last_time) * portTICK_PERIOD_MS;
        
        // Mostrar cada RPM_SAMPLE_TIME_MS
        if (delta_time_ms >= RPM_SAMPLE_TIME_MS) {
            float delta_time_s = delta_time_ms / 1000.0f;
            
            // Fórmula: RPM = (Δpulsos × 60) / (pulsos_por_rev × Δtiempo_s)
            encoder_data.rpm = (float)encoder_data.delta_position * 60.0f / (PULSOS_POR_REV * delta_time_s);
            
            // Log formateado
            ESP_LOGI(TAG, "📊 Pos:%8ld | Δ:%+7ld | RPM:%7.1f | Raw:%6d",
                     encoder_data.position, encoder_data.delta_position, 
                     encoder_data.rpm, raw_count);
            
            // Actualizar para próxima iteración
            encoder_data.last_time = current_time;
            last_position = encoder_data.position;
        }
        
        vTaskDelay(pdMS_TO_TICKS(20));  // Polling 50Hz
    }
}

// ═══════════════════════════════════════════════════════════════════════════════
// FUNCIÓN PRINCIPAL
// ═══════════════════════════════════════════════════════════════════════════════
void app_main(void)
{
    ESP_LOGI("MAIN", "══════════════════════════════════════════════════════════════");
    ESP_LOGI("MAIN", "🔄 ENCODER CUADRATURA X4 + RPM - ESP-IDF v5.5.3");
    ESP_LOGI("MAIN", "📍 Pin A: GPIO%d | Pin B: GPIO%d", ENCODER_A_PIN, ENCODER_B_PIN);
    ESP_LOGI("MAIN", "⚙️  Pulsos/Rev: %d (ajusta PULSOS_POR_REV en .h)", PULSOS_POR_REV);
    ESP_LOGI("MAIN", "⏱️  Muestreo RPM: %dms", RPM_SAMPLE_TIME_MS);
    ESP_LOGI("MAIN", "══════════════════════════════════════════════════════════════");
    
    // Inicializar encoder
    ESP_ERROR_CHECK(encoder_pcnt_init());
    
    // Crear tarea de monitoreo
    xTaskCreate(encoder_pcnt_print_task, "encoder_monitor", 4096, NULL, 5, NULL);
    
    ESP_LOGI("MAIN", "🎯 Listo! Gira el motor para ver POSICIÓN y RPM en tiempo real");
    ESP_LOGI("MAIN", "══════════════════════════════════════════════════════════════");
}

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_adc/adc_oneshot.h"
#include "driver/gpio.h"
#include "esp_log.h"

#define MOTOR_CNTRL_PIN 18
#define LED_PIN 7
#define PTN_PIN 4

#define ADC_UNIT ADC_UNIT_1
#define ADC_CHANNEL ADC_CHANNEL_3
static const char *TAG = "ADC";




void app_main() {
    adc_oneshot_unit_handle_t adc1_handle;
    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = ADC_UNIT
    };
    adc_oneshot_new_unit(&unit_cfg, &adc1_handle);
    adc_oneshot_chan_cfg_t chan_conf = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12
    };
    adc_oneshot_config_channel(adc1_handle, ADC_CHANNEL, &chan_conf);

    gpio_config_t gpio_cfg = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << MOTOR_CNTRL_PIN)|(1ULL<<LED_PIN),
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&gpio_cfg);

    

    while (1)
    {
        int raw = 0;
        adc_oneshot_read(adc1_handle, ADC_CHANNEL, &raw);
        ESP_LOGI(TAG, "ADC raw: %d", raw);

        gpio_set_level(MOTOR_CNTRL_PIN, 1);
        gpio_set_level(LED_PIN, 1);

        vTaskDelay(200);


        
    }
    
    
}
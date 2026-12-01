#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_adc/adc_oneshot.h"
#include "driver/ledc.h"
#include "esp_log.h"

#define MOTOR_CNTRL_PIN 18
#define LED_PIN 7
#define PTN_PIN 4

#define LED_FREQUENCY 1000
#define LED_RESOLUTION 10
#define LED_TIMER 0
#define LED_CHANNEL 0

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

    ledc_timer_config_t led_timer_cfg = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LED_RESOLUTION,
        .timer_num = LED_TIMER,
        .freq_hz = LED_FREQUENCY,
        .clk_cfg = LEDC_AUTO_CLK 
    };
    ESP_ERROR_CHECK(ledc_timer_config(&led_timer_cfg));

    ledc_channel_config_t led_channel_cfg = {
        .gpio_num = LED_PIN,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LED_CHANNEL,
        .timer_sel = LED_TIMER,
        .duty = 512,
        .hpoint = 0
    };
    ESP_ERROR_CHECK(ledc_channel_config(&led_channel_cfg));



    

    while (1)
    {
        int raw = 0;
        adc_oneshot_read(adc1_handle, ADC_CHANNEL, &raw);
        ESP_LOGI(TAG, "ADC raw: %d", raw);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LED_CHANNEL, 1023);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LED_CHANNEL);
        vTaskDelay(200);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LED_CHANNEL, 0);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LED_CHANNEL);
        vTaskDelay(200);
        
    }
    
    
}
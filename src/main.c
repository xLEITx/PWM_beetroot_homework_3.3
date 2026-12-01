#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_adc/adc_oneshot.h"
#include "driver/ledc.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"

#define MOTOR_CNTRL_PIN 18
#define LED_PIN 7
#define PTN_PIN 4
#define BUTTON_PIN 21

#define LED_FREQUENCY 1000
#define LED_RESOLUTION 10
#define LED_TIMER 0
#define LED_CHANNEL 0

#define MOTOR_FREQUENCY 4000
#define MOTOR_RESOLUTION 10
#define MOTOR_TIMER 1
#define MOTOR_CHANNEL 1

#define ADC_UNIT ADC_UNIT_1
#define ADC_CHANNEL ADC_CHANNEL_3
static const char *TAG = "ADC";

volatile bool is_button_pressed = false;
volatile uint64_t last_button_press = 0;
#define DEBOUNCE_MICRO 200000

enum  CONTROL_MODE{
    LED_CONTROL,
    MOTOR_CONTROL
};

enum CONTROL_MODE current_mode = LED_CONTROL; 

static void IRAM_ATTR button_isr(void *arg){
    uint64_t now = esp_timer_get_time();
    if (now - last_button_press > DEBOUNCE_MICRO)
    {
        is_button_pressed = true;
        last_button_press = now;
    }
}

static int32_t map(int32_t x, int32_t in_min, int32_t in_max, int32_t out_min, int32_t out_max)
{
    if (in_max == in_min) {
        return out_min;
    }
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}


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

    ledc_timer_config_t motor_timer_cfg = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = MOTOR_RESOLUTION,
        .timer_num = MOTOR_TIMER,
        .freq_hz = MOTOR_FREQUENCY,
        .clk_cfg = LEDC_AUTO_CLK
    };
    ESP_ERROR_CHECK(ledc_timer_config(&motor_timer_cfg));

    ledc_channel_config_t led_channel_cfg = {
        .gpio_num = LED_PIN,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LED_CHANNEL,
        .timer_sel = LED_TIMER,
        .duty = 512,
        .hpoint = 0
    };
    ESP_ERROR_CHECK(ledc_channel_config(&led_channel_cfg));

    ledc_channel_config_t motor_channel_cfg = {
        .gpio_num = MOTOR_CNTRL_PIN,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = MOTOR_CHANNEL,
        .timer_sel = MOTOR_TIMER,
        .duty = 1023,
        .hpoint = 0
    };
    ESP_ERROR_CHECK(ledc_channel_config(&motor_channel_cfg));

    gpio_config_t button_cfg = {
        .pin_bit_mask = (1ULL << BUTTON_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE
    };
    gpio_config(&button_cfg);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(BUTTON_PIN, button_isr, NULL);


    while (1)
    {
        int raw = 0;
        adc_oneshot_read(adc1_handle, ADC_CHANNEL, &raw);
        ESP_LOGI(TAG, "ADC raw: %d", raw);

        if (is_button_pressed)
        {
            if (current_mode == LED_CONTROL)
            {
                current_mode = MOTOR_CONTROL;
            }else {
                current_mode = LED_CONTROL;
            }
            is_button_pressed = false;
        }

        if (current_mode == LED_CONTROL)
        {
            ledc_set_duty(LEDC_LOW_SPEED_MODE, LED_CHANNEL, (raw >> 2));
            ledc_update_duty(LEDC_LOW_SPEED_MODE, LED_CHANNEL);
        }else if (current_mode == MOTOR_CONTROL)
        {
            ledc_set_duty(LEDC_LOW_SPEED_MODE, MOTOR_CHANNEL, map(raw, 0, 4095, 512, 1023));
            ledc_update_duty(LEDC_LOW_SPEED_MODE, MOTOR_CHANNEL);
        }
        
        
        vTaskDelay(pdMS_TO_TICKS(20));
        
    }
    
    
}
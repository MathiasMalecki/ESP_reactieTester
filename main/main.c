#include <stdio.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/gptimer.h"
#include "esp_attr.h"
#include "myPWM.h"
#include "myUART.h"
#include "myGPTimer.h"
#include "myGPIO.h"

#define KNOP1 25
#define KNOP2 26
#define LED1 33
#define LED2 32

#define LED_AAN 8191
#define LED_UIT 0

extern gptimer_handle_t gptimer;

// gedeelde variabelen met ISR
static volatile bool knop_ingedrukt = false;
static volatile uint8_t gedrukte_knop  = 0;
static volatile uint64_t stop_tijd      = 0;

// ISR voor beide knoppen
static void IRAM_ATTR knop_isr(void* arg)
{
    if (knop_ingedrukt) return;

    uint8_t knop = (uint32_t)arg;
    gptimer_get_raw_count(gptimer, &stop_tijd);

    gedrukte_knop  = knop;
    knop_ingedrukt = true;
}

void app_main(void)
{
    myUART_setup(115200);
    myTimer_setup();

    myPWM_setup(LED1, LEDC_CHANNEL_0);
    myPWM_setup(LED2, LEDC_CHANNEL_1);

    myGPIO_KNOP_Setup(KNOP1);
    myGPIO_KNOP_Setup(KNOP2);

    gpio_install_isr_service(0);

    gpio_set_intr_type(KNOP1, GPIO_INTR_NEGEDGE);
    gpio_isr_handler_add(KNOP1, knop_isr, (void*)1);

    gpio_set_intr_type(KNOP2, GPIO_INTR_NEGEDGE);
    gpio_isr_handler_add(KNOP2, knop_isr, (void*)2);

    srand(42);

    myUART_printf("REACTIE TESTER\r\n");
    myUART_printf("Druk de juiste knop zodra de LED oplicht!\r\n\r\n");

    while (1)
    {
        myUART_printf("Wacht op het signaan\r\n");
        vTaskDelay(pdMS_TO_TICKS(1000 + rand() % 3000));

        uint8_t actieve_led = (rand() % 2) + 1;
        knop_ingedrukt = false;
        gedrukte_knop  = 0;

        uint64_t start_tijd;
        gptimer_get_raw_count(gptimer, &start_tijd);

        // LED aan
        myPWM_set_duty(actieve_led == 1 ? LEDC_CHANNEL_0 : LEDC_CHANNEL_1, LED_AAN);

        myUART_printf("LED %d brandt! Druk KNOP %d!\r\n", actieve_led, actieve_led);

        // wachten op ISR
        while (!knop_ingedrukt)
            vTaskDelay(pdMS_TO_TICKS(1));

        // LED uit
        myPWM_set_duty(actieve_led == 1 ? LEDC_CHANNEL_0 : LEDC_CHANNEL_1, LED_UIT);

        // tijd berekenen
        uint64_t ticks = stop_tijd - start_tijd;
        uint32_t reactie_ms = ticks / 1000;   
        if (gedrukte_knop == actieve_led)
            myUART_printf("JUIST! Reactietijd: %lu ms\r\n\r\n", reactie_ms);
        else
            myUART_printf("FOUT! Verkeerde knop! Tijd: %lu ms\r\n\r\n", reactie_ms);

        vTaskDelay(pdMS_TO_TICKS(1500));
    }
}
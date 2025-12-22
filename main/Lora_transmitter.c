/* 
 *  Raw Lora transmission with ESPIDF
 *  Set pins using idf.py menuconfig if using the Seed Studio WIO SX1262 it uses TCX0 at 1.8v so you will have to enable that but refer to datasheet
 *  Used Radiolib.h as Arduino Component
 * 
 *  You can customize payload in the lora_send_task function
 *  
 *  
 * 
 *
 * 
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "radio_glue.h"


//name of device
static const char *TAG = "ESPTransmit";

// Declerations
void lora_handler();
void lora_send_task(void *pvParameters);


void app_main(void)
{
    lora_handler();

    xTaskCreate(lora_send_task, "lora_send", 4096, NULL, 5, NULL);

    //delays a task using the num which is tick rate into ms this keeps program running
    while(1) {
        vTaskDelay(10000 / portTICK_PERIOD_MS);
    }

  
}

void lora_handler()
{
    // Initialize RadioLib SX1262 and start with defaults
    if (radiolib_lora_init() != 0) {
        ESP_LOGE(TAG, "RadioLib init failed");
        return;
    }
    // RADIO lib should return a 0 if succesfully initalized
    if (radiolib_lora_begin_default() != 0) {
        ESP_LOGE(TAG, "RadioLib begin failed");
        return;
    }

}

//sends the payload
void lora_send_task(void *pvParameters) {
    
    //counter to show an uptick of the packet number
    static uint8_t counter = 0;
    
    while (1) {
            
        uint8_t payload[8] = {
            0xA5,        // sync
            counter++,   // packet counter
            0x01, 0x02,  // filler
            0x03, 0x04,
            0x05,
            0x5A         // footer
        };

        int rc = radiolib_lora_send(payload, sizeof(payload));
        if (rc == 0) {
            ESP_LOGI(TAG, "LoRa sent payload");
        } else {
            ESP_LOGW(TAG, "LoRa send failed: %d", rc);
        }
        vTaskDelay( 10000/ portTICK_PERIOD_MS);
    }
    
}


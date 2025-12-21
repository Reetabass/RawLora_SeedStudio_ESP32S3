idf_component_register(SRCS "Lora_transmitter.c"
                       
                       REQUIRES 
                            spi_flash
                            esp_event 
                            esp_driver_uart
                            lora_arduino
                           
                       INCLUDE_DIRS ".")

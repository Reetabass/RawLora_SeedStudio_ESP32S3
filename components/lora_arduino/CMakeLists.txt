idf_component_register(
        
    SRCS 
         "src/SX1262.cpp"
         "src/SX126x.cpp"
         "src/RadioGlue.cpp"
         "radioLib/Hal.cpp"
         "radioLib/hal/ArduinoHal.cpp"
         "radioLib/protocols/PhysicalLayer.cpp"
         "radioLib/utils/Utils.cpp"
         "radioLib/utils/CRC.cpp"
         "radioLib/utils/FEC.cpp"
         "radioLib/utils/Cryptography.cpp"
         "radioLib/Module.cpp"
         "src/SX126x_LR_FHSS.cpp"
         


    INCLUDE_DIRS 
            "include"
            "radioLib"
            "radioLib/protocols"
            "radioLib/utils"
            "radioLib/hal"

    REQUIRES 
        arduino-esp32       )

# Ensure Arduino build path is enabled for RadioLib
#target_compile_definitions(${COMPONENT_LIB} PUBLIC ARDUINO=10812 ARDUINO_ARCH_ESP32)

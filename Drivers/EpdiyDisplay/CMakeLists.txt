idf_component_register(SRCS "Source/EpdiyDisplay.cpp"
                    INCLUDE_DIRS "Source"
                    REQUIRES epdiy esp_lvgl_port TactilityCore Tactility)

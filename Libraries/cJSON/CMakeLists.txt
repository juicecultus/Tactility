if (DEFINED ENV{ESP_IDF_VERSION})
    idf_component_register(
        SRCS "cJSON/cJSON.c" "cJSON/cJSON_Utils.c"
        INCLUDE_DIRS "cJSON/"
    )
else()
    add_library(cJSON STATIC)
    target_sources(cJSON PRIVATE cJSON/cJSON.c cJSON/cJSON_Utils.c)
    include_directories(cJSON "cJSON/")
    target_include_directories(cJSON PUBLIC "cJSON/")
endif()

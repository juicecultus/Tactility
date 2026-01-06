set(SOURCES
    "Source/Configuration.cpp"
    "Source/devices/Display.cpp"
    "Source/devices/SdCard.cpp"
)

idf_component_register(SRCS ${SOURCES}
    INCLUDE_DIRS "Source"
    REQUIRES FastEpdDisplay GT911 TactilityCore
)

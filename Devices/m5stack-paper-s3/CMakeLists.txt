set(SOURCES
    "Source/Configuration.cpp"
    "Source/devices/Display.cpp"
    "Source/devices/SdCard.cpp"
    "Source/EpdiyPaperS3Board.c"
)

idf_component_register(SRCS ${SOURCES}
    INCLUDE_DIRS "Source"
    REQUIRES EpdiyDisplay GT911 TactilityCore
)

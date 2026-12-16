idf_component_register(
    SRCS "minigb_apu.c"
    INCLUDE_DIRS "include"
)

target_compile_definitions(${COMPONENT_LIB} PRIVATE MINIGB_APU_AUDIO_FORMAT_S16SYS)
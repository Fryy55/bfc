if (${OS_NAME} STREQUAL "Linux")
    set(UTILS_OBJ "${CMAKE_SOURCE_DIR}/utils-object-dump/bfc-utils.o")

    add_custom_command(
        OUTPUT ${UTILS_OBJ}
        COMMAND nasm ${UTILS_ASM} -f elf64 -o ${UTILS_OBJ}
        DEPENDS ${UTILS_ASM}
        COMMENT "Assembling bfc-utils.o for Linux"
    )

    set_property(SOURCE src/compilation/backend/utils-symbols.c APPEND PROPERTY OBJECT_DEPENDS ${UTILS_OBJ})
endif()
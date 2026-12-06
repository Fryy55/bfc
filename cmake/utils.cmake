if (${OS_NAME} STREQUAL "Linux")
    set(UTILS_OBJ "${CMAKE_SOURCE_DIR}/utils-object-dump/bfc-utils.o")

    add_custom_command(
        OUTPUT ${UTILS_OBJ}
        COMMAND nasm ${BUILD_SPECIFIC_PATH}/utils.asm -f elf64 -I${BUILD_SPECIFIC_PATH} -o ${UTILS_OBJ}
        DEPENDS
            ${BUILD_SPECIFIC_PATH}/utils.asm
            ${BUILD_SPECIFIC_PATH}/errPrints.inc
            ${BUILD_SPECIFIC_PATH}/printDebug.inc
        COMMENT "Assembling bfc-utils.o for Linux"
    )

    set_property(SOURCE src/compilation/backend/utils-symbols.c APPEND PROPERTY OBJECT_DEPENDS ${UTILS_OBJ})
endif()
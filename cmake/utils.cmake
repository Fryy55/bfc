if (${OS_NAME} STREQUAL "Linux")
    set(UTILS_PATH "${CMAKE_SOURCE_DIR}/utils-object-dump")

    add_custom_command(
        OUTPUT
            ${UTILS_PATH}/bfc-utils.o
            ${UTILS_PATH}/bfc-ext-hashtag.o
            ${UTILS_PATH}/bfc-ext-hashtag-stub.o
        COMMAND nasm ${BUILD_SPECIFIC_PATH}/utils.asm -f elf64 -I${BUILD_SPECIFIC_PATH} -o ${UTILS_PATH}/bfc-utils.o
        COMMAND nasm ${BUILD_SPECIFIC_PATH}/extensions/hashtag.asm -f elf64 -o ${UTILS_PATH}/bfc-ext-hashtag.o
        COMMAND nasm ${BUILD_SPECIFIC_PATH}/extensions/hashtag-stub.asm -f elf64 -o ${UTILS_PATH}/bfc-ext-hashtag-stub.o
        DEPENDS
            ${BUILD_SPECIFIC_PATH}/utils.asm
            ${BUILD_SPECIFIC_PATH}/errPrints.inc
            ${BUILD_SPECIFIC_PATH}/extensions/hashtag.asm
            ${BUILD_SPECIFIC_PATH}/extensions/hashtag-stub.asm
        COMMENT "Assembling utilities for Linux"
    )

    set_property(SOURCE src/compilation/backend/utils-symbols.c
        APPEND PROPERTY OBJECT_DEPENDS
        ${UTILS_PATH}/bfc-utils.o
        ${UTILS_PATH}/bfc-ext-hashtag.o
        ${UTILS_PATH}/bfc-ext-hashtag-stub.o
    )
endif()
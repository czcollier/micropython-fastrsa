# File: ~/pico-project/modules/fastrsa/micropython.cmake

# Directly add our source files to the list of sources for the firmware.
list(APPEND USER_C_MODULE_SRCS
    ${CMAKE_CURRENT_LIST_DIR}/rsa.c
    ${CMAKE_CURRENT_LIST_DIR}/fastrsa.c
)

# Use include_directories() to add the path for our headers.
# This is a cleaner and more robust way to add include paths.
include_directories(${CMAKE_CURRENT_LIST_DIR})
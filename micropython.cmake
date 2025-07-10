# File: ~/pico-project/modules/fastrsa/micropython.cmake

# Directly add our source files to the list of sources for the firmware.
#list(APPEND USER_C_MODULE_SRCS
#    ${CMAKE_CURRENT_LIST_DIR}/rsa.c
#    ${CMAKE_CURRENT_LIST_DIR}/fastrsa.c
#)

# Use include_directories() to add the path for our headers.
# This is a cleaner and more robust way to add include paths.
#include_directories(${CMAKE_CURRENT_LIST_DIR})


# Create an INTERFACE library for our C module.
#add_library(usermod_fastrsa INTERFACE)

# Add our source files to the lib
target_sources(usermod_cexample INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}/fastrsa.c
)

# Add the current directory as an include directory.
target_include_directories(usermod_fastrsa INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}
)

# Link our INTERFACE library to the usermod target.
target_link_libraries(usermod INTERFACE usermod_fastrsa)

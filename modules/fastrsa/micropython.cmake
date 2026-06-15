add_library(usermod_fastrsa INTERFACE)

target_sources(usermod_fastrsa INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}/fastrsa.c
)

# Add the current directory as an include directory.
target_include_directories(usermod_fastrsa INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}
)

# Link the INTERFACE library to the usermod target.
target_link_libraries(usermod INTERFACE usermod_fastrsa)
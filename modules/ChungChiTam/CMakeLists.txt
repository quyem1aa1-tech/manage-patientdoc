add_library(mod_chungchitam STATIC
    IdUnion.cpp
    TokenSearchEngine.cpp
)

target_include_directories(mod_chungchitam
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(mod_chungchitam
    PRIVATE internal_core
    PRIVATE warning_flags
    PUBLIC api_public
)
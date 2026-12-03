add_library(mod_chungchitam STATIC
    IdUnion.cpp
    TokenSearchEngine.cpp
)

target_include_directories(mod_chungchitam
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../TrinhTranVinh
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../TruongTheVinh
)

target_link_libraries(mod_chungchitam
    PRIVATE mod_trinhtranvinh
    PRIVATE mod_truongthevinh
    PRIVATE internal_core
    PRIVATE warning_flags
    PUBLIC api_public
)
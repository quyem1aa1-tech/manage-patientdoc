add_executable(test_union_tam
    test_union.cpp
)

target_include_directories(test_union_tam
    PRIVATE ${CMAKE_SOURCE_DIR}/modules/TrinhTranVinh
    PRIVATE ${CMAKE_SOURCE_DIR}/modules/TruongTheVinh
)

target_link_libraries(test_union_tam
    PRIVATE mod_chungchitam
    PRIVATE mod_trinhtranvinh
    PRIVATE mod_truongthevinh
    PRIVATE internal_core
    PRIVATE warning_flags
    PUBLIC api_public
)

add_test(NAME ChungChiTamUnionTest COMMAND test_union_tam)

add_executable(test_search_tam
    test_search.cpp
)

target_include_directories(test_search_tam
    PRIVATE ${CMAKE_SOURCE_DIR}/modules/TrinhTranVinh
    PRIVATE ${CMAKE_SOURCE_DIR}/modules/TruongTheVinh
)

target_link_libraries(test_search_tam
    PRIVATE mod_chungchitam
    PRIVATE mod_trinhtranvinh
    PRIVATE mod_truongthevinh
    PRIVATE internal_core
    PRIVATE warning_flags
    PUBLIC api_public
)

add_test(NAME ChungChiTamSearchTest COMMAND test_search_tam)
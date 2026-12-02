add_executable(test_union_search_tam
    test_union_search.cpp
)

target_link_libraries(test_union_search_tam
    PRIVATE mod_chungchitam
    PRIVATE mod_truongthevinh
    PRIVATE internal_core
    PRIVATE warning_flags
    PUBLIC api_public
)

add_test(NAME ChungChiTamUnionSearchTest COMMAND test_union_search_tam)
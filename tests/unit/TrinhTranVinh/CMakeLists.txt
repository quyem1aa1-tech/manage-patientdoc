add_executable(test_trie_vinh
    test_trie.cpp    # Replace with your actual test filename(s)
)

target_link_libraries(test_trie_vinh
    PRIVATE
        mod_trinhtranvinh
        mod_truongthevinh
        internal_core
        warning_flags
)

target_include_directories(test_trie_vinh PRIVATE ${CMAKE_SOURCE_DIR}/modules/TrinhTranVinh)

add_test(NAME TrinhTranVinhTests COMMAND test_trie_vinh)
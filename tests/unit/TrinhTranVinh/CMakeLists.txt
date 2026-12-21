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



add_executable(test_stored_doc
    test_stored_doc.cpp    # Replace with your actual test filename(s)
)

target_link_libraries(test_stored_doc
    PRIVATE
        mod_trinhtranvinh
        mod_truongthevinh
        internal_core
        warning_flags
)

target_include_directories(test_stored_doc PRIVATE ${CMAKE_SOURCE_DIR}/modules/TrinhTranVinh)

add_executable(test_sync
    test_sync.cpp
)
target_link_libraries(test_sync
    PRIVATE
        mod_trinhtranvinh
        mod_truongthevinh
        internal_core
        warning_flags
)
target_include_directories(test_sync PRIVATE ${CMAKE_SOURCE_DIR}/modules/TrinhTranVinh)
target_compile_options(test_sync PRIVATE -O3 -DNDEBUG)
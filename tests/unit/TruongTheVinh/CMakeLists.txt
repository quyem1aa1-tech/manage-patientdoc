
# SMOKE TEST

add_executable(test_vinh test_text_processor.cpp)
target_link_libraries(test_vinh PRIVATE internal_core mod_truongthevinh warning_flags)
target_include_directories(test_vinh PRIVATE ${CMAKE_SOURCE_DIR}/modules/TruongTheVinh)

add_executable(test_token_vinh module_tokens.cpp)
target_link_libraries(test_token_vinh PRIVATE internal_core mod_truongthevinh warning_flags)
target_include_directories(test_token_vinh PRIVATE ${CMAKE_SOURCE_DIR}/modules/TruongTheVinh)

add_executable(user_test_vinh test_user_processor.cpp)
target_link_libraries(user_test_vinh
PRIVATE
    mod_truongthevinh
    warning_flags
    internal_core
)
target_include_directories(user_test_vinh PRIVATE ${CMAKE_SOURCE_DIR}/modules/TruongTheVinh)

add_executable(test_search test_user_search.cpp)

target_link_libraries(test_search
PRIVATE
    mod_truongthevinh
    warning_flags
    internal_core
)

target_include_directories(test_search PRIVATE ${CMAKE_SOURCE_DIR}/modules/TruongTheVinh)


add_executable(google_test_user googletest.cpp)
target_link_libraries(google_test_user 
PRIVATE
    GTest::gtest_main
    mod_truongthevinh
    warning_flags
    internal_core
)
target_include_directories(google_test_user PRIVATE ${CMAKE_SOURCE_DIR}/modules/TruongTheVinh)




# USER TEST


# IO TEST

# INTEGRATION TEST

# E2E TEST


include(GoogleTest)
gtest_discover_tests(google_test_user)
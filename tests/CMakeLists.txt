add_executable(test_sample unit/test_sample.cpp)
target_link_libraries(test_sample PRIVATE warning_flags GTest::gtest_main)

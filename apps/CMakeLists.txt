add_executable(patient_app main.cpp)

target_include_directories(patient_app PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)


target_link_libraries(patient_app PRIVATE 
    warning_flags
    mod_truongthevinh
    mod_trinhtranvinh
    mod_chungchitam
)

set_target_properties(patient_app PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)






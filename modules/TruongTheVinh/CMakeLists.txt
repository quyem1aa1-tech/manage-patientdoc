# LOGIC MODULE

add_library(mod_truongthevinh STATIC
    TextProcessor.cpp
    InvertedIndex.cpp
    PatientDoc.cpp
    IndexInspector.cpp
)

target_include_directories(mod_truongthevinh PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(mod_truongthevinh
    PRIVATE internal_core
    PRIVATE warning_flags
    PUBLIC api_public
)
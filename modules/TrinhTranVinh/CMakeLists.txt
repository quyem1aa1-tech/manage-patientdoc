add_library(mod_trinhtranvinh STATIC
    Trie.cpp
    TopKRanker.cpp
    SnippetExtractor.cpp
    SortedVocab.cpp
    SyncStorage.cpp
)

target_include_directories(mod_trinhtranvinh PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(mod_trinhtranvinh
    PRIVATE internal_core
    PRIVATE warning_flags
    PUBLIC api_public
)
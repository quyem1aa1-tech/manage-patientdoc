#include "Trie.hpp"
#include "IndexInspector.hpp"
#include <cassert>
#include <iostream>
#include <chrono>

using namespace indexing;
using namespace Autocorrect;

using Clock = std::chrono::steady_clock;

auto main(int argc, char* argv[]) -> int {
    TermTrie trie;

    trie.insert("diabetes");
    assert(trie.contains("diabetes"));
    assert(!trie.contains("diab"));

    trie.remove("diabetes");
    assert(!trie.contains("diabetes"));

    


    auto t0 = Clock::now();
    auto tokens = IndexInspector::getFieldTokens(SearchField::Name, InvertedIndex());
    
    auto t1 = Clock::now();

    for (const auto& token : tokens) {
        trie.insert(token);
    }
    auto t2 = Clock::now();

    for (const auto& token : tokens) {
        assert(trie.contains(token));
        std::cout << token << "\n";
    }
    auto t3 = Clock::now();

    std::cout << "Time to get vector tokens: " << std::chrono::duration<double, std::milli>(t1 - t0).count() << " ms\n";
    std::cout << "Time to insert tokens: " << std::chrono::duration<double, std::milli>(t2 - t1).count() << " ms\n";
    std::cout << "Time to check tokens: " << std::chrono::duration<double, std::milli>(t3 - t2).count() << " ms\n";

    std::cout << "All Trie tests passed!\n";
    return 0;
}
#include "InvertedIndex.hpp"
#include "PatientDoc.hpp"
#include "Trie.hpp"
#include "IndexInspector.hpp"

#include <cassert>
#include <iostream>
#include <chrono>

using namespace indexing;
using namespace Autocorrect;
using namespace clinic;

using Clock = std::chrono::steady_clock;

auto main() -> int {
    TermTrie trie;

    trie.insert("diabetes");
    assert(trie.contains("diabetes"));
    assert(!trie.contains("diab"));

    trie.remove("diabetes");
    assert(!trie.contains("diabetes"));

    InvertedIndex map;

    {
        constexpr std::array ages = {10, 4, 16};
        auto p1 = createPatient("IUP-000001-2026", "Minh", ages[0], "Diabetes", "Patient is really fat.");
        auto p2 = createPatient("IUP-000002-2026", "Man", ages[1], "Cardiac", "Patient might be heartbroken.");
        auto p3 = createPatient("IUP-000003-2026", "My", ages[2], "Neurodivergent", "Patient is a bit stupid.");

        if (p1.has_value()) map.addDoc(*p1);
        if (p2.has_value()) map.addDoc(*p2);
        if (p3.has_value()) map.addDoc(*p3);
    }

    auto t0 = Clock::now();
    auto tokens = IndexInspector::getFieldTokens(SearchField::Note, map);
    
    for (const auto& token : tokens) {
        std::cout << "Token: " << token << "\n";
    }
    
    auto t1 = Clock::now();

    for (const auto& token : tokens) {
        trie.insert(token);
    }
    auto t2 = Clock::now();

    for (const auto& token : tokens) {
        assert(trie.contains(token) && "Contains() went wrong.");
    }
    auto t3 = Clock::now();

    auto res = trie.findByPrefix("b");
    auto t4 = Clock::now();

    for (const auto& token : res) {
        std::cout << "Token with prefix 'b': " << token << "\n";
    }

    std::cout << "Time to get vector tokens: " << std::chrono::duration<double, std::milli>(t1 - t0).count() << " ms\n";
    std::cout << "Time to insert tokens: " << std::chrono::duration<double, std::milli>(t2 - t1).count() << " ms\n";
    std::cout << "Time to check tokens: " << std::chrono::duration<double, std::milli>(t3 - t2).count() << " ms\n";
    std::cout << "Time to find by prefix: " << std::chrono::duration<double, std::milli>(t4 - t3).count() << " ms\n";

    std::cout << "All Trie tests passed!\n";
    return 0;
}


// make update && ./build/debug/test_trie_vinh
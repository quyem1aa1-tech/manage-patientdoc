#include "StoredDoc.hpp"
#include "Trie.hpp"
#include "InvertedIndex.hpp"
#include "IndexInspector.hpp"

#include <iostream>
#include <cassert>
#include <chrono>
#include <array>

using namespace indexing;
using namespace Autocorrect;
using namespace clinic;

using Clock = std::chrono::steady_clock;

auto main() -> int {
    module::StoredDoc docs;

    auto t0 = Clock::now();
    {
        constexpr std::array ages = {10, 4, 16};
        auto p1 = createPatient("IUP-000001-2026", "Minh", ages[0], "Diabetes", "Patient is really fat.");
        auto p2 = createPatient("IUP-000002-2026", "Man", ages[1], "Cardiac", "Patient might be heartbroken.");
        auto p3 = createPatient("IUP-000003-2026", "My", ages[2], "Neurodivergent", "Patient is a bit stupid.");
        
        if (p1.has_value()) assert(docs.addDoc(*p1));
        if (p2.has_value()) assert(docs.addDoc(*p2));
        if (p3.has_value()) assert(docs.addDoc(*p3));

        for (int i = 0; i < 10000; i++) {
            docs.deleteDoc("IUP-000002-2026");
            docs.addDoc(*p2);
        }
    }

    auto t1 = Clock::now();

    auto& trie = docs.getTrie();
    auto& index = docs.getIndexing();

    for (const auto& token : IndexInspector::getFieldTokens(SearchField::Note, index)) {
        std::cout << "Token: " << token << "\n";
    }

    assert(trie.contains("diabetes"));
    assert(trie.contains("cardiac"));
    assert(trie.contains("neurodivergent"));

    assert(index.search(SearchField::Name, "Minh").size() == 1);

    std::cout << "All tests passed!" << "\n";
    std::cout << "Time taken: " << std::chrono::duration<double, std::milli>(t1 - t0).count() << " ms" << "\n";

    return 0;
}
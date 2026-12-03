#include "SyncStorage.hpp"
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
    module::SyncStorage docs;
    auto count = 0;

    auto words = std::vector<std::string>{"Minh", "Man", "My", "Patient",
        "Diagnosis", "Note", "Diabetes", "Cardiac", "Neurodivergent", "Healthy", 
        "Drink", "more", "water", "High", "Heat", "lives", "perfectly", "normal", 
        "Nothing", "here", "Patient", "is", "really", "fat", "might", "be", "heartbroken", "a", "bit", "stupid"};

    auto t0 = Clock::now();
    {
        constexpr std::array ages = {10, 4, 16};
        auto p1 = createPatient("IUP-000001-2026", "Minh", ages[0], "Diabetes", "Patient is really fat.");
        auto p2 = createPatient("IUP-000002-2026", "Man", ages[1], "Cardiac", "Patient might be heartbroken.");
        auto p3 = createPatient("IUP-000003-2026", "My", ages[2], "Neurodivergent", "Patient is a bit stupid.");
        
        if (p1.has_value()) assert(docs.addDoc(*p1));
        if (p2.has_value()) assert(docs.addDoc(*p2));
        if (p3.has_value()) assert(docs.addDoc(*p3));

        for (int l = 0; l < 10; l++) {
            for (int k = 0; k < 10; k++) {
                for (int j = 0; j < 10; j++) {
                    for (int i = 0; i < 10; i++) {
                        auto p = createPatient("IUP-10" + std::to_string(l) + std::to_string(k) + std::to_string(j) + std::to_string((i+4)%10) + "-2026", "Patient", (i*j) % 100, "Diagnosis", "Note" + words[(i*j)%27] + words[(j*l%27)] + words[k] + words[l]);
                        if (p.has_value()) {
                            assert(docs.addDoc(*p));
                            count++;
                        }
                    }
                }
            }
        }
    }

    auto t1 = Clock::now();

    auto& trie = docs.getTrie();
    auto& index = docs.getIndexing();

    for (const auto& token : IndexInspector::getFieldTokens(SearchField::Note, index)) {
        std::cout << "Token: " << token << "\n";
        assert(trie.contains(token));
    }

    assert(trie.contains("cardiac"));
    assert(trie.contains("neurodivergent"));

    assert(index.search(SearchField::Name, "Minh").size() == 1);

    auto p4 = createPatient("IUP-000004-2026", "VinhTruong", 20, "Healthy", "Patient lives perfectly normal");

    TermTrie trieTest;
    InvertedIndex indexTest;

    auto t2 = Clock::now();
    indexTest.addDoc(createPatient("IUP-000004-2026", "VinhTruong", 20, "Healthy", "Patient lives perfectly normal").value());
    
    auto t3 = Clock::now();
    const auto* p4_tokens = indexTest.findPatientTokensId("IUP-000004-2026");
    assert(p4_tokens != nullptr);

    for (const auto& token : p4_tokens->noteTokens) {
        trieTest.insert(token);
    }
    for (const auto& token : p4_tokens->diagnosisTokens) {
        trieTest.insert(token);
    }
    for (const auto& token : p4_tokens->nameTokens) {
        trieTest.insert(token);
    }
    
    auto t4 = Clock::now();
    docs.addDoc(*p4);

    auto t5 = Clock::now();

    std::cout << "All tests passed! " << count << "\n";
    std::cout << "Time taken: " << std::chrono::duration<double, std::milli>(t1 - t0).count() << " ms" << "\n";
    std::cout << "Time taken to insert into inverted index: " << std::chrono::duration<double, std::milli>(t3 - t2).count() << " ms" << "\n";
    std::cout << "Time taken to insert into trie: " << std::chrono::duration<double, std::milli>(t4 - t3).count() << " ms" << "\n";
    std::cout << "Time taken to insert into SyncStorage: " << std::chrono::duration<double, std::milli>(t5 - t4).count() << " ms" << "\n";

    return 0;
}
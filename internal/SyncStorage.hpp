#pragma once

#include "PatientDoc.hpp"
#include "Trie.hpp"
#include "InvertedIndex.hpp"

// Testing addDoc runtime
extern long long g_index_ns;
extern long long g_get_tokens_ns;
extern long long g_trie_ns;


namespace module {

class SyncStorage {
    private:
        Autocorrect::TermTrie prefix_tree;
        indexing::InvertedIndex token_indexing;

        auto getTokens(const std::string& patient_id) -> std::vector<std::string>;

    public:
        auto addDoc(const clinic::Patient& patient) -> bool;
        auto addDoc(const std::vector<clinic::Patient>& patients) -> bool;

        auto updateDoc(const clinic::Patient& patient) -> bool;
        auto updateDoc(const std::vector<clinic::Patient>& patients) -> bool;

        auto deleteDoc(const std::string& patient_id) -> bool;
        auto deleteDoc(const std::vector<std::string>& patient_ids) -> bool;

        // Get indexing vectors && autocorrect trie
        auto getIndexing() -> indexing::InvertedIndex& { return token_indexing; }
        auto getTrie() -> Autocorrect::TermTrie& { return prefix_tree; }
};

}
#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace Autocorrect {

class SortedVocab {
    private:
        std::vector<std::string> vocab;

    public:
        /*
        Check if a word is in the sorted vocabulary
        */
        bool contains(const std::string& word) const;

        /*
        Insert a word into the sorted vocabulary (Handle duplicates)
        */
        void insert(const std::string& word);

        /*
        Delete a word from the sorted vocabulary
        */
        void remove(const std::string& word);

        /*
        Autocomplete unifinished token
        */
        std::vector<std::string> findByPrefix(const std::string& prefix) const;

        /*
        Measure RAM footprint
        */
        size_t ramBytes() const;
        size_t size() const;
};

}
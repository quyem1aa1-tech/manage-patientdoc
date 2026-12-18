#include "SortedVocab.hpp"

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

namespace Autocorrect {

    /*
    Check if a word is in the sorted vocabulary
    */
    bool SortedVocab::contains(const std::string& word) const {
        return std::binary_search(vocab.begin(), vocab.end(), word);
    }

    /*
    Insert a word into the sorted vocabulary (Handle duplicates)
    */
    void SortedVocab::insert(const std::string& word) {
        if (word.empty()) return;

        auto it = std::lower_bound(vocab.begin(), vocab.end(), word);
        if (it != vocab.end() && *it == word) return; // Word already exists

        vocab.insert(it, word); // Shifts elements to the right
    }

    /*
    Delete a word from the sorted vocabulary
    */
    void SortedVocab::remove(const std::string& word) {
        if (word.empty()) return;
        
        auto it = std::lower_bound(vocab.begin(), vocab.end(), word);
        if (it != vocab.end() && *it == word) {
            vocab.erase(it); // Shifts elements to the left
        }
    }

    /*
    Autocomplete unifinished token
    */
    std::vector<std::string> SortedVocab::findByPrefix(const std::string& prefix) const {
        std::vector<std::string> res;
        auto it = std::lower_bound(vocab.begin(), vocab.end(), prefix);

        while (it != vocab.end() && it->compare(0, prefix.size(), prefix) == 0) {
            res.push_back(*it);
            ++it;
        }
        return res;
    }

    /*
    Measure RAM footprint
    */
    size_t SortedVocab::ramBytes() const {
        size_t total = sizeof(SortedVocab) + vocab.capacity() * sizeof(std::string);

        for (const auto& w : vocab) {
            // On 64-bit GCC, strings > 15 chars allocate separate heap buffers
            if (w.capacity() > 15) {
                total += w.capacity() + 1;
            }
        }
        return total;
    }
}



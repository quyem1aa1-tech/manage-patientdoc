#include "Trie.hpp"

#include <map>
#include <vector>
#include <string>
#include <memory>

namespace Autocorrect {
    /*
    DFS collect all words in subtree (alphabetical order)
    */
    void TermTrie::dfsCollect(const TrieNode* node,
                    std::string& currentWord,
                    std::vector<std::string>& res) const {
        
        if (!node) return;
        if (node->is_end) res.push_back(currentWord);

        for (const auto& [ch, childNode] : node->children) {
            currentWord.push_back(ch);
            dfsCollect(childNode.get(), currentWord, res);
            currentWord.pop_back();
        }
    }

    /*
    Count RAM usage of TermTrie (in bytes)
    */
    size_t TermTrie::countNodes(const TrieNode* node) const {
        if (!node) return 0;

        size_t count = 1;
        for (const auto& [ch, childNode] : node->children) {
            count += countNodes(childNode.get());
        }
        return count;
    }

    /*
    Check if a word is in the Trie
    */
    bool TermTrie::contains(const std::string& word) const {
        const TrieNode* cur = root.get();
        for (char ch : word) {
            auto it = cur->children.find(ch);
            
            if (it == cur->children.end()) return false;

            cur = it->second.get();
        }
        return cur->is_end;
    }

    /*
    Insert a word into the Trie (Handle duplicates)
    */
    void TermTrie::insert(const std::string& word) {
        if (word.empty() || contains(word)) return;
        
        TrieNode* cur = root.get();
        cur->subtree_words++;

        for (char ch : word) {
            if (cur->children.find(ch) == cur->children.end()) {
                cur->children[ch] = std::make_unique<TrieNode>();
            }

            cur = cur->children[ch].get();
            cur->subtree_words++;
        }
        cur->is_end = true;
    }

    /*
    Delete a word from the Trie
    */
    void TermTrie::remove(const std::string& word) {
        if (word.empty() || !contains(word)) return;

        TrieNode* cur = root.get();
        cur->subtree_words--;

        for (char ch : word) {
            auto it = cur->children.find(ch);
            TrieNode* next = it->second.get();

            if (next->subtree_words == 1) {
                cur->children.erase(it);
                return;
            }

            next->subtree_words--;
            cur = next;
        }
        cur->is_end = false;
    }

    /*
    Autocomplete (find words from unfinished token)
    */
    std::vector<std::string> TermTrie::findByPrefix(const std::string& prefix) const {
        std::vector<std::string> res;
        const TrieNode* cur = root.get();

        // Check if prefix exists in the Trie
        for (char ch : prefix) {
            auto it = cur->children.find(ch);
            if (it == cur->children.end()) return res;

            cur = it->second.get();
        }

        // Collect all words in subtree
        std::string currentWord = prefix;
        dfsCollect(cur, currentWord, res);
        return res;
    }

    /*
    Measure RAM footprint
    */
    size_t TermTrie::ramBytes() const {
        size_t nodes = countNodes(root.get());
        size_t edges = (nodes > 0) ? (nodes - 1) : 0;
        return nodes * sizeof(TrieNode) + edges * 48;
    }
}

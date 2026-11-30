#pragma once

#include <map>
#include <vector>
#include <string>
#include <memory>

namespace Autocorrect {

class TermTrie {
    private:
        struct TrieNode {
            std::map<char, std::unique_ptr<TrieNode>> children;
            bool is_end;
            int subtree_words;

            TrieNode() : is_end(false), subtree_words(0) {}
        };
        
        std::unique_ptr<TrieNode> root = std::make_unique<TrieNode>();

        /*
        DFS collect all words in subtree (alphabetical order)
        */
        void dfsCollect(const TrieNode* node,
                        std::string& currentWord,
                        std::vector<std::string>& res) const;
        
        /*
        Count RAM usage of TermTrie (in bytes)
        */
        size_t countNodes(const TrieNode* node) const;
    
    public:
        /*
        Check if a word is in the Trie
        */
        bool contains(const std::string& word) const;

        /*
        Insert a word into the Trie (Handle duplicates)
        */
        void insert(const std::string& word);

        /*
        Delete a word from the Trie
        */
        void remove(const std::string& word);

        /*
        Autocomplete (find words from unfinished token)
        */
        std::vector<std::string> findByPrefix(const std::string& prefix) const;

        /*
        Measure RAM footprint
        */
        size_t ramBytes() const;
};

}
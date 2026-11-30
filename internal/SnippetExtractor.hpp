#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace Autocorrect {

// Main document structure
struct PatientDoc {
    std::string id;
    std::string name;
    std::string diagnosis;
    std::string notes;
};

class SnippetExtractor {
    private:
        size_t context_before;
        size_t context_after;
        std::string open_tag;
        std::string close_tag;

        /*
        Check matches at a position (case insensitive)
        */
        static bool matchesAt(const std::string& text, size_t pos, const std::string& lower_token);

        /*
        Find first match (case insensitive); return full word
        */
        static std::pair<size_t, size_t> findFirstMatch(const std::string& text, const std::vector<std::string>& query_tokens);

        /*
        Return the best display field (required ScoredDoc.matched_fields) for a given PatientDoc.
        */
        static const std::string& selectDisplayField(const PatientDoc& doc, uint8_t matched_fields);
    
    public:
        /*
        Set display window [context_before, context_after] around the first match
        */
        SnippetExtractor(size_t context_before = 30,
                     size_t context_after = 45,
                     std::string open_tag = "[",
                     std::string close_tag = "]")
        : context_before(context_before),
          context_after(context_after),
          open_tag(std::move(open_tag)),
          close_tag(std::move(close_tag)) {}
        
        /*
        Create a snippet(higtlight) on a list of queries, required ScoredDoc.matched_fields for a given PatientDoc.
        */
        std::string buildSnippet(const PatientDoc& doc,
                             const std::vector<std::string>& query_tokens,
                             uint8_t matched_fields) const;

};

}

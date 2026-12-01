#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "PatientDoc.hpp"

namespace Autocorrect {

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
        static const std::string& selectDisplayField(const clinic::Patient& doc, uint8_t matched_fields);
    
    public:
        static constexpr size_t DefaultContextBefore = 30;
        static constexpr size_t DefaultContextAfter = 45;

        /*
        Set display window [context_before, context_after] around the first match
        */
        SnippetExtractor(size_t context_before_ = DefaultContextBefore,
                     size_t context_after_ = DefaultContextAfter,
                     std::string open_tag_ = "[",
                     std::string close_tag_ = "]")
        : context_before(context_before_),
          context_after(context_after_), 
          open_tag(std::move(open_tag_)),
          close_tag(std::move(close_tag_)) {}
        
        /*
        Create a snippet(higtlight) on a list of queries, required ScoredDoc.matched_fields for a given PatientDoc.
        */
        std::string buildSnippet(const clinic::Patient& doc,
                             const std::vector<std::string>& query_tokens,
                             uint8_t matched_fields) const;

};

}

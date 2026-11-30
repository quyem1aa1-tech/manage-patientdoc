#include <algorithm>
#include <cctype>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#include "SnippetExtractor.hpp"

#include "TopKRanker.hpp"

namespace Autocorrect {
    /*
    Check matches at a position (case insensitive)
    */
    bool SnippetExtractor::matchesAt(const std::string& text,
                          size_t pos,
                          const std::string& lower_token) {
        if (lower_token.empty() || pos + lower_token.size() > text.size()) {
            return false;
        }

        for (size_t j = 0; j < lower_token.size(); ++j) {
            auto ch = static_cast<unsigned char>(text[pos + j]);

            if (static_cast<char>(std::tolower(ch)) != lower_token[j]) {
                return false;
            }
        }

        return true;
    }

    /*
    Find first match (case insensitive); return full word
    */
    std::pair<size_t, size_t> SnippetExtractor::findFirstMatch(
        const std::string& text,
        const std::vector<std::string>& query_tokens) {
        
        for (size_t i = 0; i < text.size(); ++i) {
            bool is_word_start = (i == 0) ||
                !std::isalnum(static_cast<unsigned char>(text[i - 1]));
            
            if (!is_word_start) continue;

            for (const auto& token : query_tokens) {
                if (matchesAt(text, i, token)) {
                    // Expand to full word so prefix "arrhy" highlights "[Arrhythmia]"
                    size_t end = i + token.size();
                    while (end < text.size() &&
                           std::isalnum(static_cast<unsigned char>(text[end]))) {
                        ++end;
                    }
                    return {i, end};
                }
            }
        }
        return {std::string::npos, std::string::npos};
    }

    /*
    Return the best display field (required ScoredDoc.matched_fields) for a given PatientDoc.
    */
    const std::string& SnippetExtractor::selectDisplayField(const clinic::Patient& doc, uint8_t matched_fields) {
        if ((matched_fields & Autocorrect::FIELD_DIAG) && !doc.diagnosis.empty()) {
            return doc.diagnosis;
        }
        if ((matched_fields & Autocorrect::FIELD_NAME) && !doc.name.empty()) {
            return doc.name;
        }
        if ((matched_fields & Autocorrect::FIELD_NOTES) && !doc.note.empty()) {
            return doc.note;
        }

        // Fallback for empty queries
        if (!doc.diagnosis.empty()) return doc.diagnosis;
        if (!doc.name.empty()) return doc.name;
        return doc.note;
    }

    /*
    Create a snippet(highlight) on a list of queries, required ScoredDoc.matched_fields for a given PatientDoc.
    */
    std::string SnippetExtractor::buildSnippet(const clinic::Patient& doc,
                             const std::vector<std::string>& query_tokens,
                             uint8_t matched_fields) const {
                            
        const std::string& text = selectDisplayField(doc, matched_fields);
        if (text.empty()) return "";

        auto [match_start, match_end] = findFirstMatch(text, query_tokens);

        // Fallback preview when query is empty or no token appears in chosen field
        if (match_start == std::string::npos) {
            size_t max_len = context_before + context_after;
            
            if (text.size() <= max_len) return text;

            size_t cut = text.rfind(' ', max_len);
            if (cut == std::string::npos || cut == 0) cut = max_len;
            
            return text.substr(0, cut) + "...";
        }

        // Compute safe slice window [raw_start, raw_end)
        size_t raw_start = (match_start > context_before)
                               ? (match_start - context_before)
                               : 0;
        if (raw_start > 0) {
            size_t space_pos = text.find(' ', raw_start);
            if (space_pos != std::string::npos && space_pos < match_start) {
                raw_start = space_pos + 1;  // Snap forward to clean word start
            }
        }

        size_t raw_end = std::min(text.size(), match_end + context_after);
        if (raw_end < text.size()) {
            size_t space_pos = text.rfind(' ', raw_end);
            if (space_pos != std::string::npos && space_pos >= match_end) {
                raw_end = space_pos;  // Snap backward to clean word end
            }
        }

        std::string snippet;
        if (raw_start > 0) snippet += "...";
        snippet += text.substr(raw_start, match_start - raw_start);
        snippet += open_tag;
        snippet += text.substr(match_start, match_end - match_start);
        snippet += close_tag;
        snippet += text.substr(match_end, raw_end - match_end);
        if (raw_end < text.size()) snippet += "...";

        return snippet;
    }
}


#pragma once

#include <IdUnion.hpp>
#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
#include <PatientSearch.hpp>
// [TRINH TRAN VINH MODULE INTEGRATION - Trie]
// Use Autocorrect::TermTrie to collect prefix suggestions for each token after splitCommaQueries
#include <Trie.hpp>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace chungchitam {

// [TRUONG THE VINH INTEGRATION - indexing::SearchField]
// Standard field priority order by enum: Name (0) -> Diagosis (1) -> Age (2) -> Note (3) -> All/other (4)
[[nodiscard]] auto localFieldRank(indexing::SearchField field) noexcept -> int;

// Overload taking a string field name (e.g., FieldTagEntry::field) and mapping it to indexing::SearchField
[[nodiscard]] auto localFieldRank(std::string_view field) noexcept -> int;

// [CHUNGCHITAM CORE LOGIC] Galloping Search on an ascending sorted key array; returns index or -1
[[nodiscard]] auto gallopingSearchKey(const std::vector<std::string>& sorted_keys,
                                      std::string_view target) -> int;

// [CHUNGCHITAM CORE LOGIC] Split comma-separated query, trim, lowercase, deduplicate, and sort
[[nodiscard]] auto splitCommaQueries(std::string_view raw_query) -> std::vector<std::string>;

// [TRINH TRAN VINH MODULE INTEGRATION - TermTrie::findByPrefix]
// Return (token, prefix_suggestions) pairs for each token
[[nodiscard]] auto collectPrefixSuggestions(
    Autocorrect::TermTrie& trie,
    const std::vector<std::string>& tokens)
    -> std::vector<std::pair<std::string, std::vector<std::string>>>;

// [CHUNGCHITAM CORE LOGIC] Search and rank a single token (Galloping exact -> substring fallback + unionAcrossFields)
[[nodiscard]] auto searchAndRankSingleToken(
    const indexing::InvertedIndex& index,
    const std::unordered_map<std::string, clinic::Patient>& patients_by_id,
    const std::vector<std::string>& sorted_all_keys,
    std::string_view target) -> std::vector<RankedPatientResult>;

} // namespace chungchitam
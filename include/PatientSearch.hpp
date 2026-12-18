#pragma once

#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
// [TRINH TRAN VINH MODULE INTEGRATION - SyncStorage & TopKRanker]
// Use SyncStorage (synchronized store for index + trie) and TopKRanker (ScoredDoc, CandidatePosting)
#include <SyncStorage.hpp>
#include <TopKRanker.hpp>
#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace chungchitam {

struct FieldTagEntry {
    std::string field; // "name", "diagnose", "age", "notes"
    std::string key;
};

struct RankedPatientResult {
    std::string patient_id;
    int match_count = 0;
    bool exact_match = false;
    std::vector<std::string> keys;
    std::vector<FieldTagEntry> field_keys;
};

// [CHUNGCHITAM CORE LOGIC] Multi-token search and ranking over plain InvertedIndex
[[nodiscard]] auto searchAndRankMultiComma(
    const indexing::InvertedIndex& index,
    const std::unordered_map<std::string, clinic::Patient>& patients_by_id,
    std::string_view raw_query) -> std::vector<RankedPatientResult>;

// [TRINH TRAN VINH MODULE INTEGRATION - TopKRanker]
// Convert RankedPatientResult into CandidatePosting (name_tf, diag_tf, note_tf)
[[nodiscard]] auto buildCandidatePostings(
    const std::vector<RankedPatientResult>& ranked)
    -> std::vector<Autocorrect::CandidatePosting>;

// [TRINH TRAN VINH MODULE INTEGRATION - SyncStorage + TopKRanker]
// Pull index from SyncStorage -> searchAndRankMultiComma -> buildCandidatePostings -> TopKRanker::selectTopK
[[nodiscard]] auto searchAndRankWithSyncStorage(
    module::SyncStorage& storage,
    const std::unordered_map<std::string, clinic::Patient>& patients_by_id,
    std::string_view raw_query,
    std::size_t top_k = 10) -> std::vector<Autocorrect::ScoredDoc>;

// [CHUNGCHITAM CORE LOGIC] Highlight matched tokens on a text string using ANSI escape codes
[[nodiscard]] auto highlightAnsiMulti(std::string_view text,
                                      const std::vector<std::string>& tokens,
                                      std::string_view ansi_start = "\033[1;33m",
                                      std::string_view ansi_end = "\033[0m") -> std::string;

} // namespace chungchitam
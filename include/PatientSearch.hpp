#pragma once

#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
// [TICH HOP MODUL TRINH TRAN VINH - SyncStorage & TopKRanker]
// Su dung SyncStorage (kho du lieu dong bo index + trie) va TopKRanker (ScoredDoc, CandidatePosting)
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

// [LOGIC GOC CHUNGCHITAM] Tim kiem & xep hang da token tren InvertedIndex thuan
[[nodiscard]] auto searchAndRankMultiComma(
    const indexing::InvertedIndex& index,
    const std::unordered_map<std::string, clinic::Patient>& patients_by_id,
    std::string_view raw_query) -> std::vector<RankedPatientResult>;

// [TICH HOP MODUL TRINH TRAN VINH - TopKRanker]
// Chuyen RankedPatientResult thanh CandidatePosting (name_tf, diag_tf, note_tf)
[[nodiscard]] auto buildCandidatePostings(
    const std::vector<RankedPatientResult>& ranked)
    -> std::vector<Autocorrect::CandidatePosting>;

// [TICH HOP MODUL TRINH TRAN VINH - SyncStorage + TopKRanker]
// Lay index tu SyncStorage -> searchAndRankMultiComma -> buildCandidatePostings -> TopKRanker::selectTopK
[[nodiscard]] auto searchAndRankWithSyncStorage(
    module::SyncStorage& storage,
    const std::unordered_map<std::string, clinic::Patient>& patients_by_id,
    std::string_view raw_query,
    std::size_t top_k = 10) -> std::vector<Autocorrect::ScoredDoc>;

// [LOGIC GOC CHUNGCHITAM] To mau ANSI cho cac token khop tren chuoi van ban
[[nodiscard]] auto highlightAnsiMulti(std::string_view text,
                                      const std::vector<std::string>& tokens,
                                      std::string_view ansi_start = "\033[1;33m",
                                      std::string_view ansi_end = "\033[0m") -> std::string;

} // namespace chungchitam
#pragma once

#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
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

// API chinh cho user: tim kiem nhieu key cach nhau dau phay ',', cong don diem & xep hang
[[nodiscard]] auto searchAndRankMultiComma(
    const indexing::InvertedIndex& index,
    const std::unordered_map<std::string, clinic::Patient>& patients_by_id,
    std::string_view raw_query) -> std::vector<RankedPatientResult>;

// To mau ANSI cho cac token khop trong chuoi hien thi
[[nodiscard]] auto highlightAnsiMulti(std::string_view text,
                                      const std::vector<std::string>& tokens,
                                      std::string_view ansi_start = "\033[1;33m",
                                      std::string_view ansi_end = "\033[0m") -> std::string;

} // namespace chungchitam
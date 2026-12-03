#pragma once

#include <IdUnion.hpp>
#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
#include <PatientSearch.hpp>
// [TICH HOP MODUL TRINH TRAN VINH - Trie]
// Dung Autocorrect::TermTrie de lay goi y tien to cho tung token sau khi splitCommaQueries
#include <Trie.hpp>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace chungchitam {

// [TICH HOP TRUONG THE VINH - indexing::SearchField]
// Thu tu uu tien truong chuan theo enum: Name (0) -> Diagosis (1) -> Age (2) -> Note (3) -> All/khac (4)
[[nodiscard]] auto localFieldRank(indexing::SearchField field) noexcept -> int;

// Overload nhan ten truong dang chuoi (vd: FieldTagEntry::field) va quy doi sang indexing::SearchField
[[nodiscard]] auto localFieldRank(std::string_view field) noexcept -> int;

// [LOGIC GOC CHUNGCHITAM] Galloping Search tren mang key da sap xep tang dan; tra ve index hoac -1
[[nodiscard]] auto gallopingSearchKey(const std::vector<std::string>& sorted_keys,
                                      std::string_view target) -> int;

// [LOGIC GOC CHUNGCHITAM] Tach chuoi dau phay ',', trim, lower, dedup & sort
[[nodiscard]] auto splitCommaQueries(std::string_view raw_query) -> std::vector<std::string>;

// [TICH HOP MODUL TRINH TRAN VINH - TermTrie::findByPrefix]
// Tra ve cap (token, danh_sach_goi_y_tien_to) cho tung token
[[nodiscard]] auto collectPrefixSuggestions(
    Autocorrect::TermTrie& trie,
    const std::vector<std::string>& tokens)
    -> std::vector<std::pair<std::string, std::vector<std::string>>>;

// [LOGIC GOC CHUNGCHITAM] Tim & xep hang 1 token (Galloping exact -> fallback substring + unionAcrossFields)
[[nodiscard]] auto searchAndRankSingleToken(
    const indexing::InvertedIndex& index,
    const std::unordered_map<std::string, clinic::Patient>& patients_by_id,
    const std::vector<std::string>& sorted_all_keys,
    std::string_view target) -> std::vector<RankedPatientResult>;

} // namespace chungchitam
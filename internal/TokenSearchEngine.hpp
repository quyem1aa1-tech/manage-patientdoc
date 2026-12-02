#pragma once

#include <IdUnion.hpp>
#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
#include <PatientSearch.hpp>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace chungchitam {

// Galloping Search tren danh sach key da sap xep tang dan; tra ve index hoac -1
[[nodiscard]] auto gallopingSearchKey(const std::vector<std::string>& sorted_keys,
                                      std::string_view target) -> int;

// Tach chuoi cach nhau dau phay ',', cat khoang trang dau/cuoi, bo token rong & loai trung
[[nodiscard]] auto splitCommaQueries(std::string_view raw_query) -> std::vector<std::string>;

// Tim kiem & xep hang cho 1 token don le (Galloping Search exact -> fallback substring)
[[nodiscard]] auto searchAndRankSingleToken(
    const indexing::InvertedIndex& index,
    const std::unordered_map<std::string, clinic::Patient>& patients_by_id,
    const std::vector<std::string>& sorted_all_keys,
    std::string_view target) -> std::vector<RankedPatientResult>;

} // namespace chungchitam
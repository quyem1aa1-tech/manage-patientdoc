#pragma once

#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace chungchitam {

struct FieldTagEntry {
    std::string field; // "name", "diagnose", "age", "notes"
    std::string key;
};

// Hop 2 danh sach ID da sap xep tang dan bang Hai Con Tro, khong trung ID
[[nodiscard]] auto unionSortedIds(const indexing::IdList& first_ids,
                                  const indexing::IdList& second_ids) -> indexing::IdList;

// Hop danh sach ID qua cac truong cua InvertedIndex theo thu tu cho truoc
[[nodiscard]] auto unionAcrossFields(const indexing::InvertedIndex& index,
                                     const std::vector<indexing::SearchField>& fields,
                                     std::string_view query) -> indexing::IdList;

// Thu tu uu tien truong: name (0) -> diagnose (1) -> age (2) -> notes (3)
[[nodiscard]] auto fieldPriorityRank(std::string_view field) noexcept -> int;

// Sap xep on dinh danh sach (field, key) theo thu tu name -> diagnose -> age -> notes
void orderFieldTagsByPriority(std::vector<FieldTagEntry>& tags);

// Gom cac (field, key) da khử trung va sap xep dung thu tu 4 truong cho 1 benh nhan
[[nodiscard]] auto buildPatientFieldTags(const clinic::Patient& patient)
    -> std::vector<FieldTagEntry>;

// Gom danh sach token da sort + unique cua 1 benh nhan
[[nodiscard]] auto buildPatientSortedTokens(const clinic::Patient& patient)
    -> std::vector<std::string>;

} // namespace chungchitam
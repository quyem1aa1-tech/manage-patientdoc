#pragma once

#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
#include <PatientSearch.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace chungchitam {

// [LOGIC GOC CHUNGCHITAM] Hop 2 danh sach ID da sap xep tang dan bang 2 con tro, khong trung ID
[[nodiscard]] auto unionSortedIds(const indexing::IdList& first_ids,
                                  const indexing::IdList& second_ids) -> indexing::IdList;

// [TICH HOP TRUONG THE VINH - InvertedIndex::search]
// Duyet cac SearchField, goi index.search(field, query) va hop ID bang unionSortedIds
[[nodiscard]] auto unionAcrossFields(const indexing::InvertedIndex& index,
                                     const std::vector<indexing::SearchField>& fields,
                                     std::string_view query) -> indexing::IdList;

// [LOGIC GOC CHUNGCHITAM] Do uu tien truong: name (0) -> diagnose (1) -> age (2) -> notes (3)
[[nodiscard]] auto fieldPriorityRank(std::string_view field) noexcept -> int;

// Sap xep danh sach FieldTagEntry theo fieldPriorityRank (giu thu tu tuong doi bang stable_sort)
void orderFieldTagsByPriority(std::vector<FieldTagEntry>& tags);

// [TICH HOP TRUONG THE VINH - indexing::processPatient]
// Trich danh sach (field, key) duy nhat da sap xep theo thu tu uu tien truong
[[nodiscard]] auto buildPatientFieldTags(const clinic::Patient& patient)
    -> std::vector<FieldTagEntry>;

// [TICH HOP TRUONG THE VINH - indexing::processPatient]
// Trich danh sach token duy nhat da sap xep tang dan cua 1 benh nhan
[[nodiscard]] auto buildPatientSortedTokens(const clinic::Patient& patient)
    -> std::vector<std::string>;

} // namespace chungchitam
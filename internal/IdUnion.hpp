#pragma once

#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
#include <PatientSearch.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace chungchitam {

[[nodiscard]] auto unionSortedIds(const indexing::IdList& first_ids,
                                  const indexing::IdList& second_ids) -> indexing::IdList;

[[nodiscard]] auto unionAcrossFields(const indexing::InvertedIndex& index,
                                     const std::vector<indexing::SearchField>& fields,
                                     std::string_view query) -> indexing::IdList;

[[nodiscard]] auto fieldPriorityRank(std::string_view field) noexcept -> int;

void orderFieldTagsByPriority(std::vector<FieldTagEntry>& tags);

[[nodiscard]] auto buildPatientFieldTags(const clinic::Patient& patient)
    -> std::vector<FieldTagEntry>;

[[nodiscard]] auto buildPatientSortedTokens(const clinic::Patient& patient)
    -> std::vector<std::string>;

} // namespace chungchitam
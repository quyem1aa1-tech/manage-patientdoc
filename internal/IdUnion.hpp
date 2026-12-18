#pragma once

#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
#include <PatientSearch.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace chungchitam {

// [CHUNGCHITAM CORE LOGIC] Merge two ascending sorted ID lists using two pointers without duplicate IDs
[[nodiscard]] auto unionSortedIds(const indexing::IdList& first_ids,
                                  const indexing::IdList& second_ids) -> indexing::IdList;

// [TRUONG THE VINH INTEGRATION - InvertedIndex::search]
// Iterate over SearchField values, call index.search(field, query), and union IDs via unionSortedIds
[[nodiscard]] auto unionAcrossFields(const indexing::InvertedIndex& index,
                                     const std::vector<indexing::SearchField>& fields,
                                     std::string_view query) -> indexing::IdList;

// [CHUNGCHITAM CORE LOGIC] Field priority rank: name (0) -> diagnose (1) -> age (2) -> notes (3)
[[nodiscard]] auto fieldPriorityRank(std::string_view field) noexcept -> int;

// Sort FieldTagEntry items by fieldPriorityRank (preserving relative order via stable_sort)
void orderFieldTagsByPriority(std::vector<FieldTagEntry>& tags);

// [TRUONG THE VINH INTEGRATION - indexing::processPatient]
// Extract unique (field, key) pairs sorted by field priority
[[nodiscard]] auto buildPatientFieldTags(const clinic::Patient& patient)
    -> std::vector<FieldTagEntry>;

// [TRUONG THE VINH INTEGRATION - indexing::processPatient]
// Extract deduplicated, ascending sorted tokens for a single patient
[[nodiscard]] auto buildPatientSortedTokens(const clinic::Patient& patient)
    -> std::vector<std::string>;

} // namespace chungchitam
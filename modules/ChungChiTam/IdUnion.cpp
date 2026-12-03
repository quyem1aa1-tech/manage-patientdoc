#include "IdUnion.hpp"

// [TICH HOP TRUONG THE VINH] processPatient dung de tach token 4 truong cua clinic::Patient
#include <TextProcessor.hpp>
#include <algorithm>
#include <unordered_set>

namespace chungchitam {

namespace {

void dedupAndSort(std::vector<std::string>& items) {
    std::sort(items.begin(), items.end());
    items.erase(std::unique(items.begin(), items.end()), items.end());
}

} // namespace

// Hop 2 danh sach ID da sort tang dan bang 2 con tro (idx_a, idx_b)
auto unionSortedIds(const indexing::IdList& first_ids,
                    const indexing::IdList& second_ids) -> indexing::IdList {
    indexing::IdList merged;
    merged.reserve(first_ids.size() + second_ids.size());

    std::size_t idx_a = 0;
    std::size_t idx_b = 0;

    while (idx_a < first_ids.size() && idx_b < second_ids.size()) {
        if (first_ids[idx_a] < second_ids[idx_b]) {
            merged.push_back(first_ids[idx_a]);
            ++idx_a;
        } else if (first_ids[idx_a] > second_ids[idx_b]) {
            merged.push_back(second_ids[idx_b]);
            ++idx_b;
        } else {
            merged.push_back(first_ids[idx_a]);
            ++idx_a;
            ++idx_b;
        }
    }

    while (idx_a < first_ids.size()) {
        merged.push_back(first_ids[idx_a]);
        ++idx_a;
    }
    while (idx_b < second_ids.size()) {
        merged.push_back(second_ids[idx_b]);
        ++idx_b;
    }

    return merged;
}

// Goi index.search(field, query) [Truong The Vinh] roi gop ID bang unionSortedIds
auto unionAcrossFields(const indexing::InvertedIndex& index,
                     const std::vector<indexing::SearchField>& fields,
                     std::string_view query) -> indexing::IdList {
    indexing::IdList combined;
    for (indexing::SearchField field : fields) {
        indexing::IdList field_ids = index.search(field, query);
        dedupAndSort(field_ids);
        combined = unionSortedIds(combined, field_ids);
    }
    return combined;
}

// Thu tu uu tien truong: name (0) -> diagnose (1) -> age (2) -> notes (3)
auto fieldPriorityRank(std::string_view field) noexcept -> int {
    if (field == "name") return 0;
    if (field == "diagnose") return 1;
    if (field == "age") return 2;
    if (field == "notes") return 3;
    return 4;
}

void orderFieldTagsByPriority(std::vector<FieldTagEntry>& tags) {
    std::stable_sort(tags.begin(), tags.end(),
                     [](const FieldTagEntry& lhs, const FieldTagEntry& rhs) {
                         const int rank_lhs = fieldPriorityRank(lhs.field);
                         const int rank_rhs = fieldPriorityRank(rhs.field);
                         if (rank_lhs != rank_rhs) {
                             return rank_lhs < rank_rhs;
                         }
                         return lhs.key < rhs.key;
                     });
}

// Goi indexing::processPatient(patient) [Truong The Vinh], loc trung (field, key) va sort theo uu tien truong
auto buildPatientFieldTags(const clinic::Patient& patient) -> std::vector<FieldTagEntry> {
    auto tokenized = indexing::processPatient(patient);
    std::vector<FieldTagEntry> raw_tags;

    for (const auto& tok : tokenized.name) {
        raw_tags.push_back({"name", tok});
    }
    for (const auto& tok : tokenized.diagnostic) {
        raw_tags.push_back({"diagnose", tok});
    }
    for (const auto& tok : tokenized.age) {
        raw_tags.push_back({"age", tok});
    }
    for (const auto& tok : tokenized.note) {
        raw_tags.push_back({"notes", tok});
    }

    std::unordered_set<std::string> seen;
    std::vector<FieldTagEntry> unique_tags;
    unique_tags.reserve(raw_tags.size());
    for (auto& tag : raw_tags) {
        std::string composite = tag.field + "\x1f" + tag.key;
        if (seen.insert(composite).second) {
            unique_tags.push_back(std::move(tag));
        }
    }

    orderFieldTagsByPriority(unique_tags);
    return unique_tags;
}

// Goi indexing::processPatient(patient) [Truong The Vinh] va tra ve mang token da dedup & sort
auto buildPatientSortedTokens(const clinic::Patient& patient) -> std::vector<std::string> {
    auto tokenized = indexing::processPatient(patient);
    std::vector<std::string> tokens;
    tokens.insert(tokens.end(), tokenized.name.begin(), tokenized.name.end());
    tokens.insert(tokens.end(), tokenized.diagnostic.begin(), tokenized.diagnostic.end());
    tokens.insert(tokens.end(), tokenized.age.begin(), tokenized.age.end());
    tokens.insert(tokens.end(), tokenized.note.begin(), tokenized.note.end());
    dedupAndSort(tokens);
    return tokens;
}

} // namespace chungchitam
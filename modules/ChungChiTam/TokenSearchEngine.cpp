#include "TokenSearchEngine.hpp"

// [TRUONG THE VINH INTEGRATION] IndexInspector::getFieldTokens retrieves token lists from InvertedIndex
#include <IndexInspector.hpp>
// [TRUONG THE VINH INTEGRATION] InvertedIndex & SearchField enum for field-level lookup
#include <InvertedIndex.hpp>
// [TRUONG THE VINH INTEGRATION] processPatient tokenizes and normalizes 4 patient fields
#include <TextProcessor.hpp>
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <unordered_set>
#include <utility>

namespace chungchitam {

namespace {

auto trimAscii(std::string_view sv) -> std::string {
    std::size_t left = 0;
    while (left < sv.size() && std::isspace(static_cast<unsigned char>(sv[left])) != 0) {
        ++left;
    }
    std::size_t right = sv.size();
    while (right > left && std::isspace(static_cast<unsigned char>(sv[right - 1])) != 0) {
        --right;
    }
    return std::string{sv.substr(left, right - left)};
}

auto toLowerAscii(std::string_view sv) -> std::string {
    std::string out(sv.size(), '\0');
    std::transform(sv.begin(), sv.end(), out.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return out;
}

void dedupAndSort(std::vector<std::string>& items) {
    std::sort(items.begin(), items.end());
    items.erase(std::unique(items.begin(), items.end()), items.end());
}

// [CHUNGCHITAM CORE LOGIC] Field priority order: name (0) -> diagnose (1) -> age (2) -> notes (3)
auto localFieldRank(std::string_view field) noexcept -> int {
    if (field == "name") return 0;
    if (field == "diagnose") return 1;
    if (field == "age") return 2;
    if (field == "notes") return 3;
    return 4;
}

// [TRUONG THE VINH INTEGRATION - indexing::SearchField]
// Map SearchField enum values to standard chungchitam field labels
auto searchFieldToLabel(indexing::SearchField field) noexcept -> std::string_view {
    switch (field) {
        case indexing::SearchField::Name:
            return "name";
        case indexing::SearchField::Diagosis:
            return "diagnose";
        case indexing::SearchField::Age:
            return "age";
        case indexing::SearchField::Note:
            return "notes";
        case indexing::SearchField::All:
            return "all";
    }
    return "all";
}

// [TRUONG THE VINH INTEGRATION - indexing::SearchField]
// Collect matching IDs for a given SearchField enum via InvertedIndex::search
auto collectIdsBySearchField(const indexing::InvertedIndex& index,
                             indexing::SearchField field,
                             std::string_view clean_target) -> indexing::IdList {
    indexing::IdList ids = index.search(field, clean_target);
    dedupAndSort(ids);
    return ids;
}

void sortTagsInPlace(std::vector<FieldTagEntry>& tags) {
    std::stable_sort(tags.begin(), tags.end(),
                     [](const FieldTagEntry& lhs, const FieldTagEntry& rhs) {
                         const int rank_lhs = localFieldRank(lhs.field);
                         const int rank_rhs = localFieldRank(rhs.field);
                         if (rank_lhs != rank_rhs) {
                             return rank_lhs < rank_rhs;
                         }
                         return lhs.key < rhs.key;
                     });
}

void sortRankedResults(std::vector<RankedPatientResult>& items) {
    std::sort(items.begin(), items.end(),
              [](const RankedPatientResult& lhs, const RankedPatientResult& rhs) {
                  if (lhs.match_count != rhs.match_count) {
                      return lhs.match_count > rhs.match_count;
                  }
                  return lhs.patient_id < rhs.patient_id;
              });
}

// Call indexing::processPatient(patient) [Truong The Vinh], build p_keys & p_tags (sortTagsInPlace)
void extractPatientKeysAndTags(const clinic::Patient& patient,
                               std::vector<std::string>& out_sorted_keys,
                               std::vector<FieldTagEntry>& out_ordered_tags) {
    const indexing::TokenizedPatient tokenized = indexing::processPatient(patient);

    std::vector<std::string> keys;
    keys.reserve(tokenized.name.size() + tokenized.diagnostic.size() +
                 tokenized.age.size() + tokenized.note.size());
    keys.insert(keys.end(), tokenized.name.begin(), tokenized.name.end());
    keys.insert(keys.end(), tokenized.diagnostic.begin(), tokenized.diagnostic.end());
    keys.insert(keys.end(), tokenized.age.begin(), tokenized.age.end());
    keys.insert(keys.end(), tokenized.note.begin(), tokenized.note.end());
    dedupAndSort(keys);

    std::vector<FieldTagEntry> raw_tags;
    raw_tags.reserve(keys.size());
    for (const auto& tok : tokenized.name) {
        raw_tags.push_back(
            FieldTagEntry{std::string{searchFieldToLabel(indexing::SearchField::Name)}, tok});
    }
    for (const auto& tok : tokenized.diagnostic) {
        raw_tags.push_back(
            FieldTagEntry{std::string{searchFieldToLabel(indexing::SearchField::Diagosis)}, tok});
    }
    for (const auto& tok : tokenized.age) {
        raw_tags.push_back(
            FieldTagEntry{std::string{searchFieldToLabel(indexing::SearchField::Age)}, tok});
    }
    for (const auto& tok : tokenized.note) {
        raw_tags.push_back(
            FieldTagEntry{std::string{searchFieldToLabel(indexing::SearchField::Note)}, tok});
    }

    std::unordered_set<std::string> seen;
    std::vector<FieldTagEntry> unique_tags;
    unique_tags.reserve(raw_tags.size());
    for (auto& tag : raw_tags) {
        const std::string composite = tag.field + "\x1f" + tag.key;
        if (seen.insert(composite).second) {
            unique_tags.push_back(std::move(tag));
        }
    }

    sortTagsInPlace(unique_tags);

    out_sorted_keys = std::move(keys);
    out_ordered_tags = std::move(unique_tags);
}

} // namespace

// [TRUONG THE VINH INTEGRATION - indexing::SearchField]
auto localFieldRank(indexing::SearchField field) noexcept -> int {
    switch (field) {
        case indexing::SearchField::Name:
            return 0;
        case indexing::SearchField::Diagosis:
            return 1;
        case indexing::SearchField::Age:
            return 2;
        case indexing::SearchField::Note:
            return 3;
        case indexing::SearchField::All:
        default:
            return 4;
    }
}

auto localFieldRank(std::string_view field) noexcept -> int {
    if (field == "name") {
        return localFieldRank(indexing::SearchField::Name);
    }
    if (field == "diagnose" || field == "diagnosis") {
        return localFieldRank(indexing::SearchField::Diagosis);
    }
    if (field == "age") {
        return localFieldRank(indexing::SearchField::Age);
    }
    if (field == "notes" || field == "note") {
        return localFieldRank(indexing::SearchField::Note);
    }
    return localFieldRank(indexing::SearchField::All);
}

// [CHUNGCHITAM CORE LOGIC] Galloping Search: exponential bounds (1, 2, 4...) + Binary Search
auto gallopingSearchKey(const std::vector<std::string>& sorted_keys,
                        std::string_view target) -> int {
    const int n = static_cast<int>(sorted_keys.size());
    if (n == 0 || target.empty()) {
        return -1;
    }

    const std::string normalized_target = toLowerAscii(target);
    if (sorted_keys[0] == normalized_target) {
        return 0;
    }

    long long bound = 1;
    while (bound < n && sorted_keys[static_cast<std::size_t>(bound)] < normalized_target) {
        bound *= 2;
    }

    int left = static_cast<int>(bound / 2);
    int right = std::min(static_cast<int>(bound), n - 1);

    while (left <= right) {
        const int mid = left + (right - left) / 2;
        if (sorted_keys[static_cast<std::size_t>(mid)] == normalized_target) {
            return mid;
        }
        if (sorted_keys[static_cast<std::size_t>(mid)] < normalized_target) {
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }

    return -1;
}

// [CHUNGCHITAM CORE LOGIC] Split comma-separated query, trim, lowercase, deduplicate, and sort
auto splitCommaQueries(std::string_view raw_query) -> std::vector<std::string> {
    std::vector<std::string> tokens;
    std::size_t pos = 0;

    while (pos <= raw_query.size()) {
        const std::size_t comma = raw_query.find(',', pos);
        const std::string_view piece = (comma == std::string_view::npos)
                                           ? raw_query.substr(pos)
                                           : raw_query.substr(pos, comma - pos);
        std::string cleaned = toLowerAscii(trimAscii(piece));
        if (!cleaned.empty()) {
            tokens.push_back(std::move(cleaned));
        }
        if (comma == std::string_view::npos) {
            break;
        }
        pos = comma + 1;
    }

    dedupAndSort(tokens);
    return tokens;
}

// [TRINH TRAN VINH MODULE INTEGRATION - Autocorrect::TermTrie::findByPrefix]
auto collectPrefixSuggestions(
    Autocorrect::TermTrie& trie,
    const std::vector<std::string>& tokens)
    -> std::vector<std::pair<std::string, std::vector<std::string>>> {
    std::vector<std::pair<std::string, std::vector<std::string>>> out;
    out.reserve(tokens.size());
    for (const auto& tok : tokens) {
        out.emplace_back(tok, trie.findByPrefix(tok));
    }
    return out;
}

// Search and rank a single token:
// Exact: Galloping Search -> InvertedIndex::search() -> unionSortedIds()
// Fallback (Scenario 2): TermTrie::findByPrefix() -> InvertedIndex::search() -> unionSortedIds()
auto searchAndRankSingleToken(
    const indexing::InvertedIndex& index,
    Autocorrect::TermTrie& trie,
    const std::unordered_map<std::string, clinic::Patient>& patients_by_id,
    const std::vector<std::string>& sorted_all_keys,
    std::string_view target) -> std::vector<RankedPatientResult> {
    const std::string clean_target = toLowerAscii(trimAscii(target));
    if (clean_target.empty() || patients_by_id.empty()) {
        return {};
    }

    // [TRUONG THE VINH INTEGRATION - indexing::SearchField]
    constexpr std::array<indexing::SearchField, 4> kEnumFields = {
        indexing::SearchField::Name,
        indexing::SearchField::Diagosis,
        indexing::SearchField::Age,
        indexing::SearchField::Note,
    };

    const bool is_exact = (gallopingSearchKey(sorted_all_keys, clean_target) != -1);

    std::vector<std::string> matched_tokens;
    if (is_exact) {
        matched_tokens.push_back(clean_target);
    } else {
        matched_tokens = trie.findByPrefix(clean_target);
        if (matched_tokens.empty()) {
            return {};
        }
    }

    indexing::IdList candidate_ids;
    for (const auto& tok : matched_tokens) {
        for (indexing::SearchField sf : kEnumFields) {
            const indexing::IdList field_ids =
                collectIdsBySearchField(index, sf, tok);
            candidate_ids = unionSortedIds(candidate_ids, field_ids);
        }
    }

    std::vector<RankedPatientResult> results;
    for (const auto& pid : candidate_ids) {
        const auto patient_it = patients_by_id.find(pid);
        if (patient_it == patients_by_id.end()) {
            continue;
        }

        std::vector<std::string> p_keys;
        std::vector<FieldTagEntry> p_tags;
        extractPatientKeysAndTags(patient_it->second, p_keys, p_tags);

        int hits = 0;
        for (const auto& k : p_keys) {
            const bool matched = is_exact ? (k == clean_target)
                                          : (k.rfind(clean_target, 0) == 0);
            if (matched) {
                ++hits;
            }
        }

        if (hits > 0) {
            RankedPatientResult item;
            item.patient_id = pid;
            item.match_count = hits;
            item.exact_match = is_exact;
            item.keys = std::move(p_keys);
            item.field_keys = std::move(p_tags);
            results.push_back(std::move(item));
        }
    }

    sortRankedResults(results);
    return results;
}

// Search and rank comma-separated tokens using IndexInspector::getFieldTokens [Truong The Vinh]
// and TermTrie [Trinh Tran Vinh] for prefix fallback
auto searchAndRankMultiComma(
    const indexing::InvertedIndex& index,
    Autocorrect::TermTrie& trie,
    const std::unordered_map<std::string, clinic::Patient>& patients_by_id,
    std::string_view raw_query) -> std::vector<RankedPatientResult> {
    const std::vector<std::string> tokens = splitCommaQueries(raw_query);
    if (tokens.empty() || patients_by_id.empty()) {
        return {};
    }

    std::vector<std::string> sorted_all_keys =
        indexing::IndexInspector::getFieldTokens(indexing::SearchField::All, index);
    dedupAndSort(sorted_all_keys);

    std::unordered_map<std::string, int> total_score_by_id;
    std::unordered_map<std::string, bool> exact_by_id;

    for (const auto& tok : tokens) {
        auto single_results =
            searchAndRankSingleToken(index, trie, patients_by_id, sorted_all_keys, tok);
        for (const auto& item : single_results) {
            total_score_by_id[item.patient_id] += item.match_count;
            if (item.exact_match) {
                exact_by_id[item.patient_id] = true;
            }
        }
    }

    if (total_score_by_id.empty()) {
        return {};
    }

    std::vector<RankedPatientResult> ranked;
    ranked.reserve(total_score_by_id.size());

    for (const auto& [pid, score] : total_score_by_id) {
        if (score <= 0) {
            continue;
        }
        const auto patient_it = patients_by_id.find(pid);
        if (patient_it == patients_by_id.end()) {
            continue;
        }

        const auto exact_it = exact_by_id.find(pid);
        const bool is_exact_for_patient =
            (exact_it != exact_by_id.end()) ? exact_it->second : false;

        std::vector<std::string> p_keys;
        std::vector<FieldTagEntry> p_tags;
        extractPatientKeysAndTags(patient_it->second, p_keys, p_tags);

        RankedPatientResult item;
        item.patient_id = pid;
        item.match_count = score;
        item.exact_match = is_exact_for_patient;
        item.keys = std::move(p_keys);
        item.field_keys = std::move(p_tags);
        ranked.push_back(std::move(item));
    }

    sortRankedResults(ranked);
    return ranked;
}

// [TRINH TRAN VINH MODULE INTEGRATION - Autocorrect::CandidatePosting]
auto buildCandidatePostings(
    const std::vector<RankedPatientResult>& ranked)
    -> std::vector<Autocorrect::CandidatePosting> {
    std::vector<Autocorrect::CandidatePosting> out;
    out.reserve(ranked.size());

    for (const auto& item : ranked) {
        uint16_t name_tf = 0;
        uint16_t diag_tf = 0;
        uint16_t note_tf = 0;

        for (const auto& tag : item.field_keys) {
            if (tag.field == "name") {
                ++name_tf;
            } else if (tag.field == "diagnose") {
                ++diag_tf;
            } else if (tag.field == "notes") {
                ++note_tf;
            }
        }

        out.push_back(Autocorrect::CandidatePosting{
            item.patient_id, name_tf, diag_tf, note_tf});
    }

    return out;
}

// [TRINH TRAN VINH MODULE INTEGRATION - module::SyncStorage + Autocorrect::TermTrie + Autocorrect::TopKRanker]
auto searchAndRankWithSyncStorage(
    module::SyncStorage& storage,
    Autocorrect::TermTrie& trie,
    const std::unordered_map<std::string, clinic::Patient>& patients_by_id,
    std::string_view raw_query,
    std::size_t top_k) -> std::vector<Autocorrect::ScoredDoc> {
    const std::vector<RankedPatientResult> ranked =
        searchAndRankMultiComma(storage.getIndexing(), trie, patients_by_id, raw_query);
    const std::vector<Autocorrect::CandidatePosting> postings =
        buildCandidatePostings(ranked);
    const Autocorrect::TopKRanker ranker;
    return ranker.selectTopK(postings, top_k);
}

// [CHUNGCHITAM CORE LOGIC] Highlight matched prefixes in text using ANSI escape sequences
auto highlightAnsiMulti(std::string_view text,
                        const std::vector<std::string>& tokens,
                        std::string_view ansi_start,
                        std::string_view ansi_end) -> std::string {
    if (text.empty() || tokens.empty()) {
        return std::string{text};
    }

    const std::string lower_text = toLowerAscii(text);
    std::vector<bool> marked(text.size(), false);

    for (const auto& raw_tok : tokens) {
        const std::string tok = toLowerAscii(trimAscii(raw_tok));
        if (tok.empty()) {
            continue;
        }
        std::size_t pos = 0;
        while (pos < lower_text.size()) {
            const std::size_t found = lower_text.find(tok, pos);
            if (found == std::string::npos) {
                break;
            }
            const bool at_word_start =
                (found == 0) || !std::isalnum(static_cast<unsigned char>(lower_text[found - 1]));
            if (at_word_start) {
                for (std::size_t idx = found; idx < found + tok.size(); ++idx) {
                    marked[idx] = true;
                }
            }
            pos = found + 1;
        }
    }

    std::string rendered;
    rendered.reserve(text.size() + 24);
    bool active_ansi = false;

    for (std::size_t i = 0; i < text.size(); ++i) {
        if (marked[i] && !active_ansi) {
            rendered.append(ansi_start);
            active_ansi = true;
        } else if (!marked[i] && active_ansi) {
            rendered.append(ansi_end);
            active_ansi = false;
        }
        rendered.push_back(text[i]);
    }

    if (active_ansi) {
        rendered.append(ansi_end);
    }

    return rendered;
}

} // namespace chungchitam
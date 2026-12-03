#pragma once

#include <PatientDoc.hpp>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace indexing {

struct IndexInspector;
using IdList = std::vector<std::string>;

enum class SearchField : std::uint8_t { Name, Age, Diagosis, Note, All };

class InvertedIndex {

    friend struct IndexInspector;

private:
    using IdSet = std::unordered_set<std::string>;
    using TokenList = std::vector<std::string>;
    using FieldIndex = std::unordered_map<std::string, IdSet>;

    struct DocTokens {
        TokenList nameTokens;
        TokenList diagnosisTokens;
        TokenList ageTokens;
        TokenList noteTokens;
    };

    // find token -> list Ids
    FieldIndex nameIndex_;
    FieldIndex diagnosisIndex_;
    FieldIndex ageIndex_;
    FieldIndex noteIndex_;

    // find id -> return list tokens (DocTokens)
    std::unordered_map<std::string, DocTokens> forwardIndex_;

    // search all
    [[nodiscard]] auto searchAll(const TokenList& in_tokens) const -> IdList;

public:
    auto addDoc(const clinic::Patient& in_patient) -> bool;

    auto deleteDoc(std::string_view in_id) -> bool;

    auto updateDoc(const clinic::Patient& in_patient) -> bool;

    // Core lookup (fields: Name, Age, Diagnosis, Note)
    [[nodiscard]] auto search(SearchField in_field,
                              std::string_view in_query) const -> IdList; // List Ids

    // Check && List
    [[nodiscard]] auto contains(std::string_view in_id) const -> bool; // Check if ID exists
    [[nodiscard]] auto size() const noexcept -> std::size_t;           // The number of existing Ids
    [[nodiscard]] auto getAllIds() const -> IdList;                    // List all Ids

    [[nodiscard]] auto findPatientTokensId(std::string_view patient_id) const
        -> const DocTokens*; // find patient's tokens

    InvertedIndex() = default;

    // avoid copy constructor
    ~InvertedIndex() = default;
    InvertedIndex(const InvertedIndex&) = delete;
    auto operator=(const InvertedIndex&) -> InvertedIndex& = delete;
    InvertedIndex(InvertedIndex&&) noexcept = default;
    auto operator=(InvertedIndex&&) noexcept -> InvertedIndex& = default;
};
} // namespace indexing
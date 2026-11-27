#pragma once

#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace indexing {

using IdList = std::vector<std::string>;

class InvertedIndex {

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

    FieldIndex nameIndex_;
    FieldIndex diagnosisIndex_;
    FieldIndex ageIndex_;
    FieldIndex noteIndex_;

    // find id -> return list tokens (DocTokens)
    std::unordered_map<std::string, DocTokens> forwardIndex_;

public:
    auto addDoc(std::string_view in_id, std::string_view in_name, int in_age,
                std::string_view in_diagnosis, std::string_view in_note) -> bool;

    auto deleteDoc(std::string_view in_id) -> bool;

    auto updateDoc(std::string_view in_id, std::string_view in_name, int in_age,
                   std::string_view in_diagnosis, std::string_view in_note) -> bool;

    [[nodiscard]] auto static isValidPatientId(std::string_view in_id) noexcept -> bool;
    [[nodiscard]] auto searchName(std::string_view in_name) const -> IdList;
    [[nodiscard]] auto searchDiagnosis(std::string_view in_diagnosis) const -> IdList;
    [[nodiscard]] auto searchAge(int in_age) const -> IdList;
    [[nodiscard]] auto searchNote(std::string_view in_note) const -> IdList;

    InvertedIndex() = default;
    ~InvertedIndex() = default;

    // avoid copy constructor
    InvertedIndex(const InvertedIndex&) = delete;
    auto operator=(const InvertedIndex&) -> InvertedIndex& = delete;
    InvertedIndex(InvertedIndex&&) noexcept = default;
    auto operator=(InvertedIndex&&) noexcept -> InvertedIndex& = default;
};
} // namespace indexing
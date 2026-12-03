#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
#include <TextProcessor.hpp>
#include <algorithm>
#include <array>
#include <cctype>

namespace indexing {

auto InvertedIndex::addDoc(const clinic::Patient& in_patient) -> bool {
    if (!clinic::isValidPatientId(in_patient.id) || !clinic::isValidName(in_patient.name) ||
        !clinic::isValidAge(in_patient.age)) {
        return false;
    }

    std::string idStr{in_patient.id};

    // no duplicated Id
    if (forwardIndex_.find(idStr) != forwardIndex_.end()) {
        return false;
    }

    auto processed = indexing::processPatient(in_patient);

    auto insertTokens = [](FieldIndex& indexMap, const TokenList& tokens,
                           const std::string& in_id) {
        for (const auto& token : tokens) {
            indexMap[token].insert(in_id);
        }
    };

    // Insert Token to find list of IDs
    insertTokens(nameIndex_, processed.name, in_patient.id);
    insertTokens(diagnosisIndex_, processed.diagnostic, in_patient.id);
    insertTokens(ageIndex_, processed.age, in_patient.id);
    insertTokens(noteIndex_, processed.note, in_patient.id);

    // insert ID to find Patient Information
    forwardIndex_.emplace(in_patient.id,
                          DocTokens{std::move(processed.name), std::move(processed.diagnostic),
                                    std::move(processed.age), std::move(processed.note)});

    return true;
}

auto InvertedIndex::deleteDoc(std::string_view in_id) -> bool {

    if (!clinic::isValidPatientId(in_id)) {
        return false;
    }

    std::string idStr{in_id};
    auto docId = forwardIndex_.find(idStr);

    if (docId == forwardIndex_.end()) {
        return false;
    }

    auto removeToken = [&docId](FieldIndex& indexMap, const TokenList& tokens) {
        for (const auto& token : tokens) {
            auto listId = indexMap.find(token);

            if (listId != indexMap.end()) {
                listId->second.erase(docId->first);

                if (listId->second.empty()) {
                    // delete the key if there doesn't have any Id
                    indexMap.erase(listId);
                }
            }
        }
    };

    const auto& docToken = docId->second;

    removeToken(nameIndex_, docToken.nameTokens);
    removeToken(ageIndex_, docToken.ageTokens);
    removeToken(diagnosisIndex_, docToken.diagnosisTokens);
    removeToken(noteIndex_, docToken.noteTokens);

    forwardIndex_.erase(docId);

    return true;
}

auto InvertedIndex::updateDoc(const clinic::Patient& in_patient) -> bool {
    if (!clinic::isValidPatientId(in_patient.id) || !clinic::isValidAge(in_patient.age) ||
        !clinic::isValidName(in_patient.name)) {
        return false;
    }

    if (!deleteDoc(in_patient.id)) {
        return false;
    }

    return addDoc(in_patient);
}

[[nodiscard]] auto InvertedIndex::size() const noexcept -> std::size_t {
    return forwardIndex_.size();
}

[[nodiscard]] auto InvertedIndex::contains(std::string_view in_id) const -> bool {
    if (in_id.empty() || !clinic::isValidPatientId(in_id)) {
        return false;
    }

    std::string idStr{in_id};

    auto docId = forwardIndex_.find(idStr);

    return docId != forwardIndex_.end();
}

[[nodiscard]] auto InvertedIndex::getAllIds() const -> IdList {
    IdList result;
    result.reserve(forwardIndex_.size());

    for (const auto& [id, tokens] : forwardIndex_) {
        result.push_back(id);
    }

    return result;
}

auto InvertedIndex::searchAll(const TokenList& in_tokens) const -> IdList {
    if (in_tokens.empty()) {
        return {};
    }

    const std::array<const FieldIndex*, 4> allIndexes = {&nameIndex_, &ageIndex_, &diagnosisIndex_,
                                                         &noteIndex_};

    // Helper lambda: collect all IDs matching a single token across all 4 fields (OR)
    auto collectIdsAcrossFields = [&allIndexes](const std::string& in_token) -> IdSet {
        IdSet matchedIds;
        for (const FieldIndex* fieldIndex : allIndexes) {
            const auto tokenIterator = fieldIndex->find(in_token);
            if (tokenIterator != fieldIndex->end()) {
                matchedIds.insert(tokenIterator->second.begin(), tokenIterator->second.end());
            }
        }
        return matchedIds;
    };

    // Step 1: Initialize candidates with IDs matching the first token across all fields
    const IdSet firstMatchedSet = collectIdsAcrossFields(in_tokens[0]);
    if (firstMatchedSet.empty()) {
        return {};
    }
    IdList candidate(firstMatchedSet.begin(), firstMatchedSet.end());

    // Step 2: Intersect (AND) candidates with the remaining tokens
    for (std::size_t i = 1; i < in_tokens.size(); ++i) {
        const IdSet currentSet = collectIdsAcrossFields(in_tokens[i]);
        if (currentSet.empty()) {
            return {};
        }

        IdList nextCandidate;
        nextCandidate.reserve(candidate.size());

        for (const auto& patient_id : candidate) {
            if (currentSet.find(patient_id) != currentSet.end()) {
                nextCandidate.push_back(patient_id);
            }
        }

        candidate = std::move(nextCandidate);
        if (candidate.empty()) {
            return {};
        }
    }

    // Step 3: Sort IDs for deterministic output and return
    std::sort(candidate.begin(), candidate.end());
    return candidate;
}

[[nodiscard]] auto InvertedIndex::search(SearchField in_field,
                                         std::string_view in_query) const -> IdList {

    // Step 1: check and selecte
    if (in_query.empty()) {
        return {};
    }

    const auto tokens = indexing::tokenize(in_query);
    if (tokens.empty()) {
        return {};
    }

    const FieldIndex* targetMap = nullptr;

    switch (in_field) {
        case indexing::SearchField::Name:
            targetMap = &nameIndex_;
            break;
        case indexing::SearchField::Age:
            targetMap = &ageIndex_;
            break;
        case indexing::SearchField::Diagosis:
            targetMap = &diagnosisIndex_;
            break;
        case indexing::SearchField::Note:
            targetMap = &noteIndex_;
            break;
        case indexing::SearchField::All:
            return searchAll(tokens);
    }

    if (targetMap == nullptr) {
        return {};
    }

    // Step 2: Initialize candidates with IDs matching the first token
    const auto firstTokenIterator = targetMap->find(tokens[0]);
    if (firstTokenIterator == targetMap->end()) {
        return {};
    }
    IdList candidate(firstTokenIterator->second.begin(), firstTokenIterator->second.end());

    // Step 3: Intersect (AND) candidates with the remaining tokens
    for (std::size_t i = 1; i < tokens.size(); ++i) {
        const auto tokenIterator = targetMap->find(tokens[i]);
        if (tokenIterator == targetMap->end()) {
            return {};
        }

        const auto& currentSet = tokenIterator->second;
        IdList nextCandidate;
        nextCandidate.reserve(candidate.size());

        for (const auto& patient_id : candidate) {
            if (currentSet.find(patient_id) != currentSet.end()) {
                nextCandidate.push_back(patient_id);
            }
        }

        candidate = std::move(nextCandidate);
        if (candidate.empty()) {
            return {};
        }
    }

    // Step 4: Sort IDs for deterministic output and return
    std::sort(candidate.begin(), candidate.end());
    return candidate;
}

[[nodiscard]] auto
InvertedIndex::findPatientTokensId(std::string_view patient_id) const -> const DocTokens* {
    if (!clinic::isValidPatientId(patient_id)) {
        return nullptr;
    }

    std::string id_str{patient_id};

    const auto result = forwardIndex_.find(id_str);
    if(result == forwardIndex_.end())
    {
        return nullptr;
    }

    return &result->second;
}
} // namespace indexing
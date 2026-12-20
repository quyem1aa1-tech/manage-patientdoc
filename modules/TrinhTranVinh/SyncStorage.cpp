#include "SyncStorage.hpp"
#include "Trie.hpp"
#include "InvertedIndex.hpp"
#include <chrono>

long long g_index_ns;
long long g_get_tokens_ns;
long long g_trie_ns;


namespace module {

    /*
    Get all tokens of a patient
    */
    auto SyncStorage::getTokens(const std::string& patient_id) -> std::vector<std::string> {
        std::vector<std::string> res;

        const auto* tokens = token_indexing.findPatientTokensId(patient_id);
        if (tokens == nullptr) {
            return res; // Return empty vector if patient not found
        }

        for (const auto& token : tokens->nameTokens) {
            res.push_back(token);
        }
        for (const auto& token : tokens->diagnosisTokens) {
            res.push_back(token);
        }
        for (const auto& token : tokens->noteTokens) {
            res.push_back(token);
        }

        return res;
    }

    /*
    Add a patient document to the storage
    */
    auto SyncStorage::addDoc(const clinic::Patient& patient) -> bool {
        using C = std::chrono::steady_clock;

        auto t0 = C::now();
        if (!token_indexing.addDoc(patient)) { return false; }
        auto t1 = C::now();

        const auto& tokens = getTokens(patient.id);
        auto t2 = C::now();

        for (const auto& token : tokens) {
            prefix_tree.insert(token);
        }
        auto t3 = C::now();

        g_index_ns      += std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
        g_get_tokens_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count();
        g_trie_ns       += std::chrono::duration_cast<std::chrono::nanoseconds>(t3 - t2).count();

        return true;
    }

    /*
    Add multiple patient documents to the storage
    */
    auto SyncStorage::addDoc(const std::vector<clinic::Patient>& patients) -> bool {
        bool success = true;
        for (const auto& p : patients) {
            success &= addDoc(p);
        }

        return success;
    }

    /*
    Update a patient document in the storage
    */
    auto SyncStorage::updateDoc(const clinic::Patient& patient) -> bool {
        const auto& old_tokens = getTokens(patient.id);
        if (!token_indexing.updateDoc(patient)) { return false; }
        const auto& new_tokens = getTokens(patient.id);

        // Insert new tokens into the prefix tree
        for (const auto& token : new_tokens) {
            prefix_tree.insert(token);
        }

        // Prune globally dead tokens from the prefix tree
        for (const auto& token : old_tokens) {
            bool is_dead =
                token_indexing.search(indexing::SearchField::Name, token).empty() &&
                token_indexing.search(indexing::SearchField::Diagosis, token).empty() &&
                token_indexing.search(indexing::SearchField::Note, token).empty();

            if (is_dead) {
                prefix_tree.remove(token);
            }
        }

        return true;
    }

    /*
    Update multiple patient documents in the storage
    */
    auto SyncStorage::updateDoc(const std::vector<clinic::Patient>& patients) -> bool {
        bool success = true;
        for (const auto& p : patients) {
            success &= updateDoc(p);
        }

        return success;
    }

    /*
    Delete a patient document from the storage
    */
    auto SyncStorage::deleteDoc(const std::string& patient_id) -> bool {
        const auto& old_tokens = getTokens(patient_id);
        if (!token_indexing.deleteDoc(patient_id)) { return false; }

        // Prune globally dead tokens from the prefix tree
        for (const auto& token : old_tokens) {
            bool is_dead =
                token_indexing.search(indexing::SearchField::Name, token).empty() &&
                token_indexing.search(indexing::SearchField::Diagosis, token).empty() &&
                token_indexing.search(indexing::SearchField::Note, token).empty();

            if (is_dead) {
                prefix_tree.remove(token);
            }
        }

        return true;
    }

    /*
    Delete multiple patient documents from the storage
    */
    auto SyncStorage::deleteDoc(const std::vector<std::string>& patient_ids) -> bool {
        bool success = true;
        for (const auto& id : patient_ids) {
            success &= deleteDoc(id);
        }

        return success;
    }
}





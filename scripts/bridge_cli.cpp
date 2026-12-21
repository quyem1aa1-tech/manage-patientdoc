#include <IdUnion.hpp>
#include <IndexInspector.hpp>
#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
#include <PatientSearch.hpp>
#include <SnippetExtractor.hpp>
#include <SyncStorage.hpp>
#include <TextProcessor.hpp>
#include <TokenSearchEngine.hpp>
#include <TopKRanker.hpp>
#include <Trie.hpp>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

using Clock = std::chrono::steady_clock;
using Ms = std::chrono::duration<double, std::milli>;

struct EngineContext {
    module::SyncStorage storage;
    std::unordered_map<std::string, clinic::Patient> patients;
    double last_crud_ms = 0.0;
};

auto copyToHeapCStr(const std::string& s) -> char* {
    char* buf = static_cast<char*>(std::malloc(s.size() + 1));
    if (buf == nullptr) {
        return nullptr;
    }
    std::memcpy(buf, s.data(), s.size());
    buf[s.size()] = '\0';
    return buf;
}

auto normalizeRawQueryForSearch(std::string_view raw) -> std::string {
    if (raw.find(',') != std::string_view::npos) {
        return std::string{raw};
    }

    std::string out;
    out.reserve(raw.size());
    bool prev_comma = true;

    for (unsigned char ch : raw) {
        if (std::isspace(ch) != 0) {
            if (!prev_comma) {
                out.push_back(',');
                prev_comma = true;
            }
        } else {
            out.push_back(static_cast<char>(ch));
            prev_comma = false;
        }
    }

    if (!out.empty() && out.back() == ',') {
        out.pop_back();
    }
    return out;
}

auto fieldMaskToLabel(std::uint8_t mask) -> std::string {
    std::string parts;
    auto appendPart = [&parts](const char* name) {
        if (!parts.empty()) {
            parts.push_back('|');
        }
        parts += name;
    };

    if ((mask & Autocorrect::FIELD_NAME) != 0) {
        appendPart("NAME");
    }
    if ((mask & Autocorrect::FIELD_DIAG) != 0) {
        appendPart("DIAG");
    }
    if ((mask & Autocorrect::FIELD_NOTES) != 0) {
        appendPart("NOTES");
    }
    if (parts.empty()) {
        return "NONE";
    }
    return parts;
}

} // namespace

extern "C" {

auto bridge_create_engine() -> void* {
    return new EngineContext{};
}

void bridge_destroy_engine(void* handle) {
    delete static_cast<EngineContext*>(handle);
}

void bridge_free_string(char* ptr) {
    std::free(ptr);
}

auto bridge_doc_count(void* handle) -> std::size_t {
    auto* ctx = static_cast<EngineContext*>(handle);
    return (ctx != nullptr) ? ctx->patients.size() : 0;
}

auto bridge_vocab_token_count(void* handle) -> std::size_t {
    auto* ctx = static_cast<EngineContext*>(handle);
    if (ctx == nullptr) {
        return 0;
    }
    auto tokens = indexing::IndexInspector::getFieldTokens(
        indexing::SearchField::All, ctx->storage.getIndexing());
    std::sort(tokens.begin(), tokens.end());
    tokens.erase(std::unique(tokens.begin(), tokens.end()), tokens.end());
    return tokens.size();
}

auto bridge_last_crud_ms(void* handle) -> double {
    auto* ctx = static_cast<EngineContext*>(handle);
    return (ctx != nullptr) ? ctx->last_crud_ms : 0.0;
}

auto bridge_add_doc(void* handle,
                    const char* id,
                    const char* name,
                    int age,
                    const char* diagnosis,
                    const char* note,
                    char** out_msg) -> int {
    auto* ctx = static_cast<EngineContext*>(handle);
    const auto t0 = Clock::now();

    if (ctx == nullptr || id == nullptr || name == nullptr || diagnosis == nullptr || note == nullptr) {
        if (ctx != nullptr) ctx->last_crud_ms = Ms(Clock::now() - t0).count();
        if (out_msg != nullptr) *out_msg = copyToHeapCStr("Invalid null pointer");
        return 0;
    }

    clinic::PatientError err = clinic::PatientError::None;
    auto doc = clinic::createPatient(id, name, age, diagnosis, note, &err);
    if (!doc.has_value()) {
        ctx->last_crud_ms = Ms(Clock::now() - t0).count();
        std::string reason = "Create patient failed";
        if (err == clinic::PatientError::InvalidId) reason = "Invalid ID format (require IUP-XXXXXX-YYYY)";
        else if (err == clinic::PatientError::InvalidName) reason = "Invalid Name (letters and spaces only)";
        else if (err == clinic::PatientError::InvalidAge) reason = "Invalid Age (require 0..149)";
        if (out_msg != nullptr) *out_msg = copyToHeapCStr(reason);
        return 0;
    }

    const std::string id_key = doc->id;
    if (!ctx->storage.addDoc(*doc)) {
        ctx->last_crud_ms = Ms(Clock::now() - t0).count();
        if (out_msg != nullptr) *out_msg = copyToHeapCStr("Duplicate ID or index add rejected");
        return 0;
    }

    ctx->patients.insert_or_assign(id_key, std::move(*doc));
    ctx->last_crud_ms = Ms(Clock::now() - t0).count();
    if (out_msg != nullptr) *out_msg = copyToHeapCStr("Added patient successfully");
    return 1;
}

auto bridge_update_doc(void* handle,
                       const char* id,
                       const char* name,
                       int age,
                       const char* diagnosis,
                       const char* note,
                       char** out_msg) -> int {
    auto* ctx = static_cast<EngineContext*>(handle);
    const auto t0 = Clock::now();

    if (ctx == nullptr || id == nullptr || name == nullptr || diagnosis == nullptr || note == nullptr) {
        if (ctx != nullptr) ctx->last_crud_ms = Ms(Clock::now() - t0).count();
        if (out_msg != nullptr) *out_msg = copyToHeapCStr("Invalid null pointer");
        return 0;
    }

    clinic::PatientError err = clinic::PatientError::None;
    auto doc = clinic::createPatient(id, name, age, diagnosis, note, &err);
    if (!doc.has_value()) {
        ctx->last_crud_ms = Ms(Clock::now() - t0).count();
        std::string reason = "Update validation failed";
        if (err == clinic::PatientError::InvalidId) reason = "Invalid ID format (require IUP-XXXXXX-YYYY)";
        else if (err == clinic::PatientError::InvalidName) reason = "Invalid Name (letters and spaces only)";
        else if (err == clinic::PatientError::InvalidAge) reason = "Invalid Age (require 0..149)";
        if (out_msg != nullptr) *out_msg = copyToHeapCStr(reason);
        return 0;
    }

    const std::string id_key = doc->id;
    if (!ctx->storage.updateDoc(*doc)) {
        ctx->last_crud_ms = Ms(Clock::now() - t0).count();
        if (out_msg != nullptr) *out_msg = copyToHeapCStr("Patient ID not found in storage");
        return 0;
    }

    ctx->patients.insert_or_assign(id_key, std::move(*doc));
    ctx->last_crud_ms = Ms(Clock::now() - t0).count();
    if (out_msg != nullptr) *out_msg = copyToHeapCStr("Updated patient & pruned dead tokens");
    return 1;
}

auto bridge_delete_doc(void* handle,
                       const char* id,
                       char** out_msg) -> int {
    auto* ctx = static_cast<EngineContext*>(handle);
    const auto t0 = Clock::now();

    if (ctx == nullptr || id == nullptr) {
        if (ctx != nullptr) ctx->last_crud_ms = Ms(Clock::now() - t0).count();
        if (out_msg != nullptr) *out_msg = copyToHeapCStr("Invalid null pointer");
        return 0;
    }

    if (!ctx->storage.deleteDoc(id)) {
        ctx->last_crud_ms = Ms(Clock::now() - t0).count();
        if (out_msg != nullptr) *out_msg = copyToHeapCStr("Patient ID not found or invalid");
        return 0;
    }

    ctx->patients.erase(std::string{id});
    ctx->last_crud_ms = Ms(Clock::now() - t0).count();
    if (out_msg != nullptr) *out_msg = copyToHeapCStr("Deleted patient & pruned dead tokens");
    return 1;
}

auto bridge_search_topk(void* handle,
                        const char* raw_query,
                        std::size_t top_k) -> char* {
    auto* ctx = static_cast<EngineContext*>(handle);
    if (ctx == nullptr || raw_query == nullptr) {
        return copyToHeapCStr("TOKENS|\nTOTAL|0\nTIMING|0|0|0|0|0|0\n");
    }

    const std::string effective_query = normalizeRawQueryForSearch(raw_query);

    const auto t1_start = Clock::now();
    const std::vector<std::string> tokens = chungchitam::splitCommaQueries(effective_query);
    const auto prefix_suggestions = chungchitam::collectPrefixSuggestions(ctx->storage.getTrie(), tokens);
    (void)prefix_suggestions;
    const auto t1_end = Clock::now();
    const double step1_ms = Ms(t1_end - t1_start).count();

    const auto t2_start = Clock::now();
    // Truyền thêm ctx->storage.getTrie() cho luồng TermTrie prefix fallback
    const std::vector<chungchitam::RankedPatientResult> ranked =
        chungchitam::searchAndRankMultiComma(
            ctx->storage.getIndexing(), ctx->storage.getTrie(), ctx->patients, effective_query);
    const auto t2_end = Clock::now();
    const double step2_ms = Ms(t2_end - t2_start).count();

    const auto t3_start = Clock::now();
    const std::vector<Autocorrect::CandidatePosting> postings =
        chungchitam::buildCandidatePostings(ranked);
    std::unordered_map<std::string, std::string> highlighted_name;
    std::unordered_map<std::string, std::string> highlighted_age;
    std::unordered_map<std::string, std::string> highlighted_diag;
    std::unordered_map<std::string, std::string> highlighted_note;
    highlighted_name.reserve(ranked.size());
    highlighted_age.reserve(ranked.size());
    highlighted_diag.reserve(ranked.size());
    highlighted_note.reserve(ranked.size());
    for (const auto& item : ranked) {
        const auto pit = ctx->patients.find(item.patient_id);
        if (pit != ctx->patients.end()) {
            highlighted_name[item.patient_id] =
                chungchitam::highlightAnsiMulti(pit->second.name, tokens);
            highlighted_age[item.patient_id] =
                chungchitam::highlightAnsiMulti(std::to_string(pit->second.age), tokens);
            highlighted_diag[item.patient_id] =
                chungchitam::highlightAnsiMulti(pit->second.diagnosis, tokens);
            highlighted_note[item.patient_id] =
                chungchitam::highlightAnsiMulti(pit->second.note, tokens);
        }
    }
    const auto t3_end = Clock::now();
    const double step3_ms = Ms(t3_end - t3_start).count();

    const auto t4_start = Clock::now();
    const Autocorrect::TopKRanker ranker;
    const std::vector<Autocorrect::ScoredDoc> top_docs = ranker.selectTopK(postings, top_k);
    const Autocorrect::SnippetExtractor snipper;

    std::ostringstream oss;
    oss << "TOKENS|";
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        if (i > 0) oss << ",";
        oss << tokens[i];
    }
    oss << "\n";
    oss << "TOTAL|" << ranked.size() << "\n";

    for (const auto& doc : top_docs) {
        const auto pit = ctx->patients.find(doc.doc_id);
        if (pit == ctx->patients.end()) {
            continue;
        }
        const auto& p = pit->second;

        const auto it_name = highlighted_name.find(doc.doc_id);
        const std::string hi_name = (it_name != highlighted_name.end())
                                        ? it_name->second
                                        : chungchitam::highlightAnsiMulti(p.name, tokens);

        const auto it_age = highlighted_age.find(doc.doc_id);
        const std::string hi_age = (it_age != highlighted_age.end())
                                       ? it_age->second
                                       : chungchitam::highlightAnsiMulti(std::to_string(p.age), tokens);

        const auto it_diag = highlighted_diag.find(doc.doc_id);
        const std::string hi_diag = (it_diag != highlighted_diag.end())
                                        ? it_diag->second
                                        : chungchitam::highlightAnsiMulti(p.diagnosis, tokens);

        const auto it_note = highlighted_note.find(doc.doc_id);
        const std::string hi_note = (it_note != highlighted_note.end())
                                        ? it_note->second
                                        : chungchitam::highlightAnsiMulti(p.note, tokens);

        const std::string raw_snippet = snipper.buildSnippet(p, tokens, doc.matched_fields);
        const std::string hi_snippet = chungchitam::highlightAnsiMulti(raw_snippet, tokens);
        const std::string mask_str = fieldMaskToLabel(doc.matched_fields);

        oss << "ITEM|"
            << doc.doc_id << "|"
            << doc.score << "|"
            << mask_str << "|"
            << hi_age << "|"
            << hi_name << "|"
            << hi_diag << "|"
            << hi_snippet << "|"
            << hi_note << "\n";
    }

    const auto t4_end = Clock::now();
    const double step4_ms = Ms(t4_end - t4_start).count();
    const double total_search_ms = step1_ms + step2_ms + step3_ms + step4_ms;

    oss << "TIMING|"
        << ctx->last_crud_ms << "|"
        << step1_ms << "|"
        << step2_ms << "|"
        << step3_ms << "|"
        << step4_ms << "|"
        << total_search_ms << "\n";

    return copyToHeapCStr(oss.str());
}

} // extern "C"
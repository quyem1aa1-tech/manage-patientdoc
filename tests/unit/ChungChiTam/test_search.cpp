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

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

using namespace chungchitam;
using namespace clinic;
using namespace indexing;
using Clock = std::chrono::steady_clock;
//make update
//./build/debug/test_search_tam
namespace {

auto formatFieldTagsAnsi(const RankedPatientResult& item,
                         const std::vector<std::string>& tokens) -> std::string {
    if (item.field_keys.empty()) {
        return "(no field tags)";
    }
    std::string out;
    for (std::size_t i = 0; i < item.field_keys.size(); ++i) {
        if (i > 0) {
            out += " | ";
        }
        out += item.field_keys[i].field;
        out += ": ";
        out += highlightAnsiMulti(item.field_keys[i].key, tokens);
    }
    return out;
}

void runSearchScenario(std::string_view scenario_name,
                       module::SyncStorage& storage,
                       const std::unordered_map<std::string, Patient>& patients_by_id,
                       const std::vector<std::string>& sorted_vocab,
                       std::string_view raw_query,
                       std::size_t top_k = 3) {
    const auto parsed_tokens = splitCommaQueries(raw_query);

    const auto t0 = Clock::now();
    const auto ranked = searchAndRankMultiComma(
        storage.getIndexing(), patients_by_id, raw_query);
    const auto postings = buildCandidatePostings(ranked);
    const Autocorrect::TopKRanker ranker;
    const auto top_docs = ranker.selectTopK(postings, top_k);
    const auto t1 = Clock::now();

    const double elapsed_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    const Autocorrect::SnippetExtractor snippet_extractor;

    std::cout << "\n--- [" << scenario_name << "] query = \"" << raw_query << "\" ---\n";
    std::cout << "Tokens (" << parsed_tokens.size() << "): ";
    for (std::size_t i = 0; i < parsed_tokens.size(); ++i) {
        if (i > 0) {
            std::cout << ", ";
        }
        const int idx = gallopingSearchKey(sorted_vocab, parsed_tokens[i]);
        std::cout << parsed_tokens[i] << (idx >= 0 ? "[gallop-exact]" : "[sub/none]");
    }
    std::cout << " | Time: " << std::fixed << std::setprecision(4) << elapsed_ms
              << " ms | Ranked hits: " << ranked.size() << "\n";

    for (std::size_t i = 0; i < ranked.size(); ++i) {
        const auto& item = ranked[i];
        std::cout << "  #" << (i + 1)
                  << " ID=" << item.patient_id
                  << " | match_count=" << item.match_count
                  << " | exact=" << (item.exact_match ? "true" : "false")
                  << " | " << formatFieldTagsAnsi(item, parsed_tokens) << "\n";
    }

    for (std::size_t i = 0; i < top_docs.size(); ++i) {
        const auto& sc = top_docs[i];
        const auto it = patients_by_id.find(sc.doc_id);
        if (it == patients_by_id.end()) {
            continue;
        }
        std::cout << "  [TopK #" << (i + 1) << "] ID=" << sc.doc_id
                  << " | score=" << sc.score
                  << " | snippet="
                  << snippet_extractor.buildSnippet(it->second, parsed_tokens, sc.matched_fields)
                  << "\n";
    }
}

} // namespace

auto main() -> int {
    const auto split_res = splitCommaQueries("  viem , viem, gan , , tam  ");
    const std::vector<std::string> expected_split = {"gan", "tam", "viem"};
    assert(split_res == expected_split);

    const std::vector<std::string> sample_vocab = {
        "an", "cho", "chung", "gan", "kham", "tam", "viem"};
    assert(gallopingSearchKey(sample_vocab, "gan") == 3);
    assert(gallopingSearchKey(sample_vocab, "viem") == 6);
    assert(gallopingSearchKey(sample_vocab, "khong_co") == -1);

    module::SyncStorage storage;
    std::unordered_map<std::string, Patient> patients_by_id;

    constexpr int kAge1 = 20;
    constexpr int kAge2 = 25;
    constexpr int kAge3 = 30;

    auto p1 = createPatient("IUP-000001-2026", "Chung Chi Tam", kAge1,
                            "viem gan man tinh", "cho kham dinh ky");
    auto p2 = createPatient("IUP-000002-2026", "Tran Minh An", kAge2,
                            "viem gan cap", "theo doi ket qua xet nghiem");
    auto p3 = createPatient("IUP-000003-2026", "Le Tam", kAge3,
                            "da day", "cho kham lai");

    assert(p1.has_value() && p2.has_value() && p3.has_value());
    assert(storage.addDoc(*p1));
    assert(storage.addDoc(*p2));
    assert(storage.addDoc(*p3));

    patients_by_id.emplace(p1->id, std::move(*p1));
    patients_by_id.emplace(p2->id, std::move(*p2));
    patients_by_id.emplace(p3->id, std::move(*p3));

    std::vector<std::string> sorted_vocab = IndexInspector::getFieldTokens(
        SearchField::All, storage.getIndexing());
    std::sort(sorted_vocab.begin(), sorted_vocab.end());
    sorted_vocab.erase(std::unique(sorted_vocab.begin(), sorted_vocab.end()), sorted_vocab.end());

    const auto prefix_hits = collectPrefixSuggestions(storage.getTrie(), {"vi", "ta", "kh"});
    assert(!prefix_hits.empty());
    std::cout << "================ PREFIX SUGGESTIONS (TermTrie) ================\n";
    for (const auto& [prefix, words] : prefix_hits) {
        std::cout << "  Prefix '" << prefix << "' -> ";
        for (std::size_t i = 0; i < words.size(); ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << words[i];
        }
        std::cout << "\n";
    }

    runSearchScenario("Galloping exact", storage, patients_by_id, sorted_vocab, "viem");
    runSearchScenario("Substring fallback", storage, patients_by_id, sorted_vocab, "kha");
    runSearchScenario("Multi-comma query", storage, patients_by_id, sorted_vocab,
                      "viem, gan, tam, kham");
    runSearchScenario("Comma case (chung chi tam, viem gan, 20, cho kham)",
                      storage, patients_by_id, sorted_vocab,
                      "chung chi tam, viem gan, 20, cho kham");
    runSearchScenario("Missing token", storage, patients_by_id, sorted_vocab,
                      "khong_co_tu_nay");

    const std::string colored = highlightAnsiMulti("viem gan man tinh", {"viem", "gan"});
    assert(colored.find("\033[1;33mviem\033[0m") != std::string::npos);
    assert(colored.find("\033[1;33mgan\033[0m") != std::string::npos);

    std::cout << "\nAll ChungChiTam search scenarios passed!\n";
    return 0;
}

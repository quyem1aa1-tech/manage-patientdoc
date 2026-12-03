#include <PatientSearch.hpp>
#include <IdUnion.hpp>
#include <TokenSearchEngine.hpp>
#include <IndexInspector.hpp>
#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
#include <TextProcessor.hpp>

#include <algorithm>
#include <cassert>
#include <chrono>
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

namespace {

std::string joinIds(const IdList& ids) {
    if (ids.empty()) {
        return "(none)";
    }
    std::string out;
    for (std::size_t i = 0; i < ids.size(); ++i) {
        if (i > 0) {
            out += ", ";
        }
        out += ids[i];
    }
    return out;
}

std::string formatOrderedFields(const RankedPatientResult& item,
                                const std::vector<std::string>& tokens) {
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

void printUnionAllFieldsTable(const InvertedIndex& index,
                              std::string_view probe_query) {
    const std::vector<std::pair<std::string, SearchField>> field_specs = {
        {"name", SearchField::Name},
        {"diagnose", SearchField::Diagosis},
        {"age", SearchField::Age},
        {"notes", SearchField::Note},
    };

    IdList all_union_ids;
    std::vector<std::pair<std::string, IdList>> per_field_rows;
    per_field_rows.reserve(field_specs.size());

    for (const auto& [label, sf] : field_specs) {
        IdList field_ids = index.search(sf, probe_query);
        std::sort(field_ids.begin(), field_ids.end());
        field_ids.erase(std::unique(field_ids.begin(), field_ids.end()), field_ids.end());
        all_union_ids = unionSortedIds(all_union_ids, field_ids);
        per_field_rows.emplace_back(label, std::move(field_ids));
    }

    std::cout << "\n================ BANG UNION ALL FIELDS (probe = \""
              << probe_query << "\") ================\n";
    std::cout << "+------------+-------+----------------------------------------------+\n";
    std::cout << "| Field      | Count | Matched IDs                                  |\n";
    std::cout << "+------------+-------+----------------------------------------------+\n";

    for (const auto& [label, ids] : per_field_rows) {
        std::cout << "| " << std::left << std::setw(10) << label << " | "
                  << std::right << std::setw(5) << ids.size() << " | "
                  << std::left << std::setw(44) << joinIds(ids) << " |\n";
    }

    std::cout << "+------------+-------+----------------------------------------------+\n";
    std::cout << "| UNION_ALL  | " << std::right << std::setw(5) << all_union_ids.size()
              << " | " << std::left << std::setw(44) << joinIds(all_union_ids) << " |\n";
    std::cout << "+------------+-------+----------------------------------------------+\n";
}

void runSearchCase(std::string_view case_title,
                   const InvertedIndex& index,
                   const std::unordered_map<std::string, Patient>& patients_by_id,
                   std::string_view raw_query) {
    const auto tokens = splitCommaQueries(raw_query);

    const auto t0 = Clock::now();
    const auto ranked = searchAndRankMultiComma(index, patients_by_id, raw_query);
    const auto t1 = Clock::now();
    const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    std::cout << "\n--- [" << case_title << "] query = \"" << raw_query << "\" ---\n";
    std::cout << "Parsed tokens: ";
    if (tokens.empty()) {
        std::cout << "(empty)";
    } else {
        for (std::size_t i = 0; i < tokens.size(); ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << tokens[i];
        }
    }
    std::cout << " | Time: " << std::fixed << std::setprecision(4) << ms
              << " ms | Hits: " << ranked.size() << "\n";

    for (std::size_t i = 0; i < ranked.size(); ++i) {
        const auto& item = ranked[i];
        std::cout << "  #" << (i + 1)
                  << " ID=" << item.patient_id
                  << " | match_count=" << item.match_count
                  << " | exact=" << (item.exact_match ? "true" : "false")
                  << " | " << formatOrderedFields(item, tokens) << "\n";
    }
}

} // namespace

auto main() -> int {
    // 1. Kiem tra unionSortedIds co ban
    const IdList left_ids = {"IUP-000001-2026", "IUP-000003-2026"};
    const IdList right_ids = {"IUP-000002-2026", "IUP-000003-2026", "IUP-000004-2026"};
    const IdList merged_ids = unionSortedIds(left_ids, right_ids);
    const IdList expected_merged = {
        "IUP-000001-2026", "IUP-000002-2026", "IUP-000003-2026", "IUP-000004-2026"};
    assert(merged_ids == expected_merged);

    // 2. Tao du lieu mau gom ca case "chung chi tam, viem gan, 20, cho kham"
    InvertedIndex index;
    std::unordered_map<std::string, Patient> patients_by_id;

    constexpr int age_1 = 20;
    constexpr int age_2 = 25;
    constexpr int age_3 = 30;

    auto p1 = createPatient("IUP-000001-2026", "Chung Chi Tam", age_1,
                            "viem gan", "cho kham");
    auto p2 = createPatient("IUP-000002-2026", "Tran Minh An", age_2,
                            "viem gan", "theo doi");
    auto p3 = createPatient("IUP-000003-2026", "Le Tam", age_3,
                            "da day", "cho kham");

    assert(p1.has_value() && p2.has_value() && p3.has_value());
    assert(index.addDoc(*p1));
    assert(index.addDoc(*p2));
    assert(index.addDoc(*p3));

    patients_by_id.emplace(p1->id, std::move(*p1));
    patients_by_id.emplace(p2->id, std::move(*p2));
    patients_by_id.emplace(p3->id, std::move(*p3));

    // 3. Kiem tra Galloping Search tren danh sach token da sap xep
    std::vector<std::string> vocab = IndexInspector::getFieldTokens(SearchField::All, index);
    std::sort(vocab.begin(), vocab.end());
    vocab.erase(std::unique(vocab.begin(), vocab.end()), vocab.end());
    assert(gallopingSearchKey(vocab, "viem") != -1);
    assert(gallopingSearchKey(vocab, "khong_ton_tai") == -1);

    // 4. Xuat bang Union All Fields
    printUnionAllFieldsTable(index, "viem");
    printUnionAllFieldsTable(index, "tam");

    // 5. Chay nhieu truong hop search khac nhau
    runSearchCase("Exact token", index, patients_by_id, "viem");
    runSearchCase("Substring fallback", index, patients_by_id, "kha");
    runSearchCase("Multi-comma query", index, patients_by_id, "viem, gan, tam, kham");
    runSearchCase("Comma case (chung chi tam, viem gan, 20, cho kham)",
                  index, patients_by_id, "chung chi tam, viem gan, 20, cho kham");
    runSearchCase("Missing token", index, patients_by_id, "khong_co_tu_nay");

    // Kiem tra thu tu truong & xep hang co ban
    const auto ranked_multi =
        searchAndRankMultiComma(index, patients_by_id, "viem, gan, tam, kham");
    assert(!ranked_multi.empty());
    assert(ranked_multi.front().patient_id == "IUP-000001-2026");
    assert(!ranked_multi.front().field_keys.empty());
    assert(ranked_multi.front().field_keys.front().field == "name");

    std::cout << "\nAll ChungChiTam union & multi-case search tests passed!\n";
    return 0;
}
//make update && ./build/debug/patient_cli_tam
#include <IdUnion.hpp>
#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
#include <PatientSearch.hpp>
#include <TokenSearchEngine.hpp>
#include <cassert>
#include <chrono>
#include <iostream>
#include <unordered_map>
#include <vector>

using namespace chungchitam;
using namespace clinic;
using namespace indexing;
using Clock = std::chrono::steady_clock;

auto main() -> int {
    // 1. Kiem tra unionSortedIds khong trung lap & giu thu tu tang dan
    const IdList left_ids = {"IUP-000001-2026", "IUP-000003-2026", "IUP-000005-2026"};
    const IdList right_ids = {"IUP-000002-2026", "IUP-000003-2026", "IUP-000006-2026"};
    const IdList merged_ids = unionSortedIds(left_ids, right_ids);
    const IdList expected_merged = {
        "IUP-000001-2026", "IUP-000002-2026", "IUP-000003-2026",
        "IUP-000005-2026", "IUP-000006-2026"};
    assert(merged_ids == expected_merged);

    // 2. Kiem tra Galloping Search tren danh sach token da sap xep
    const std::vector<std::string> sorted_vocab = {
        "an", "cho", "chung", "gan", "kham", "tam", "viem"};
    assert(gallopingSearchKey(sorted_vocab, "gan") == 3);
    assert(gallopingSearchKey(sorted_vocab, "viem") == 6);
    assert(gallopingSearchKey(sorted_vocab, "khong_co") == -1);

    // 3. Kiem tra tach dau phay, cat khoang trang va khử trung
    const auto parsed_tokens = splitCommaQueries("  viem , viem, gan , , tam  ");
    const std::vector<std::string> expected_tokens = {"gan", "tam", "viem"};
    assert(parsed_tokens == expected_tokens);

    // 4. Tao du lieu benh nhan va nap vao InvertedIndex
    InvertedIndex index;
    std::unordered_map<std::string, Patient> patients_by_id;

    constexpr int age_p1 = 20;
    constexpr int age_p2 = 25;
    auto p1 = createPatient("IUP-000001-2026", "Chung Chi Tam", age_p1,
                            "viem gan", "cho kham");
    auto p2 = createPatient("IUP-000002-2026", "Tran Minh An", age_p2,
                            "viem gan", "theo doi");
    assert(p1.has_value() && p2.has_value());

    assert(index.addDoc(*p1));
    assert(index.addDoc(*p2));
    patients_by_id.emplace(p1->id, std::move(*p1));
    patients_by_id.emplace(p2->id, std::move(*p2));

    // 5. Tim kiem nhieu token + xep hang + do thoi gian
    const auto t0 = Clock::now();
    const auto ranked = searchAndRankMultiComma(index, patients_by_id, "viem, gan, tam");
    const auto t1 = Clock::now();

    assert(ranked.size() == 2);
    assert(ranked[0].patient_id == "IUP-000001-2026");
    assert(ranked[0].match_count > ranked[1].match_count);

    // Kiem tra thu tu truong: name -> diagnose -> age -> notes
    assert(!ranked[0].field_keys.empty());
    assert(ranked[0].field_keys.front().field == "name");
    assert(ranked[0].field_keys.back().field == "notes");

    // Kiem tra to mau ANSI
    const std::string colored = highlightAnsiMulti("viem gan", {"gan"});
    assert(colored.find("\033[1;33mgan\033[0m") != std::string::npos);

    const double elapsed_ms =
        std::chrono::duration<double, std::milli>(t1 - t0).count();
    std::cout << "All ChungChiTam unit tests passed in " << elapsed_ms << " ms!\n";
    return 0;
}
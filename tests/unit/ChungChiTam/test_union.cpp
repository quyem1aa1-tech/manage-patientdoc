#include <IdUnion.hpp>
#include <IndexInspector.hpp>
#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
#include <PatientSearch.hpp>
#include <SyncStorage.hpp>
#include <TextProcessor.hpp>
#include <TokenSearchEngine.hpp>

#include <algorithm>
#include <cassert>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

using namespace chungchitam;
using namespace clinic;
using namespace indexing;
using Clock = std::chrono::steady_clock;
//make update
//./build/debug/test_union_tam
namespace {

void clearInputStream() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

auto promptLine(std::string_view label) -> std::string {
    std::cout << label;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

auto joinIds(const IdList& ids) -> std::string {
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

void printValidationError(PatientError err) {
    switch (err) {
        case PatientError::InvalidId:
            std::cout << "  [Bo qua] ID khong hop le (yeu cau 15 ky tu dang IUP-XXXXXX-YYYY).\n";
            break;
        case PatientError::InvalidName:
            std::cout << "  [Bo qua] Ten khong hop le (chi gom chu cai va khoang trang, co it nhat 1 chu cai).\n";
            break;
        case PatientError::InvalidAge:
            std::cout << "  [Bo qua] Tuoi khong hop le (yeu cau trong khoang [0, 150)).\n";
            break;
        case PatientError::None:
            std::cout << "  [Bo qua] Khong xac dinh loi.\n";
            break;
    }
}

auto insertValidated(module::SyncStorage& storage,
                     std::unordered_map<std::string, Patient>& patients_by_id,
                     std::string_view id,
                     std::string_view name,
                     int age,
                     std::string_view diagnosis,
                     std::string_view note) -> bool {
    PatientError err = PatientError::None;
    auto created = createPatient(id, name, age, diagnosis, note, &err);
    if (!created.has_value()) {
        printValidationError(err);
        return false;
    }

    if (!storage.addDoc(*created)) {
        std::cout << "  [Bo qua] Khong them duoc (co the trung ID " << created->id << ").\n";
        return false;
    }

    const std::string stored_id = created->id;
    patients_by_id.insert_or_assign(stored_id, std::move(*created));
    std::cout << "  [OK] Da nap ho so " << stored_id << "\n";
    return true;
}

void loadPresetPatients(module::SyncStorage& storage,
                        std::unordered_map<std::string, Patient>& patients_by_id) {
    constexpr int kAge1 = 20;
    constexpr int kAge2 = 25;
    constexpr int kAge3 = 30;

    insertValidated(storage, patients_by_id, "IUP-000001-2026",
                    "Chung Chi Tam", kAge1, "viem gan", "cho kham");
    insertValidated(storage, patients_by_id, "IUP-000002-2026",
                    "Tran Minh An", kAge2, "viem gan", "theo doi");
    insertValidated(storage, patients_by_id, "IUP-000003-2026",
                    "Le Tam", kAge3, "da day", "cho kham");
}

void loadKeyboardPatients(module::SyncStorage& storage,
                          std::unordered_map<std::string, Patient>& patients_by_id) {
    int count = 0;
    std::cout << "Nhap so luong benh nhan: ";
    if (!(std::cin >> count) || count <= 0) {
        clearInputStream();
        std::cout << "[Loi] So luong phai lon hon 0.\n";
        return;
    }
    clearInputStream();

    for (int i = 0; i < count; ++i) {
        std::cout << "\n-- Benh nhan #" << (i + 1) << " --\n";
        const std::string id = promptLine("ID (vd IUP-000001-2026): ");
        const std::string name = promptLine("Ho ten (name): ");

        int age = -1;
        std::cout << "Tuoi (age): ";
        if (!(std::cin >> age)) {
            clearInputStream();
            std::cout << "  [Bo qua] Tuoi phai la so nguyen.\n";
            continue;
        }
        clearInputStream();

        const std::string diagnosis = promptLine("Chan doan (diagnosis): ");
        const std::string note = promptLine("Ghi chu (note): ");

        insertValidated(storage, patients_by_id, id, name, age, diagnosis, note);
    }
}

void printUnionTableForProbe(const InvertedIndex& index,
                             std::string_view probe_query) {
    const std::vector<std::pair<std::string, SearchField>> field_specs = {
        {"name", SearchField::Name},
        {"diagnose", SearchField::Diagosis},
        {"age", SearchField::Age},
        {"notes", SearchField::Note},
    };

    const auto t0 = Clock::now();
    IdList union_all_ids;
    std::vector<std::pair<std::string, IdList>> rows;
    rows.reserve(field_specs.size());

    for (const auto& [label, sf] : field_specs) {
        IdList field_ids = index.search(sf, probe_query);
        std::sort(field_ids.begin(), field_ids.end());
        field_ids.erase(std::unique(field_ids.begin(), field_ids.end()), field_ids.end());
        union_all_ids = unionSortedIds(union_all_ids, field_ids);
        rows.emplace_back(label, std::move(field_ids));
    }
    const auto t1 = Clock::now();
    const double elapsed_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    std::cout << "\n================ UNION ALL FIELDS (query = \""
              << probe_query << "\") ================\n";
    std::cout << "+------------+-------+----------------------------------------------+\n";
    std::cout << "| Field      | Count | Matched IDs                                  |\n";
    std::cout << "+------------+-------+----------------------------------------------+\n";

    for (const auto& [label, ids] : rows) {
        std::cout << "| " << std::left << std::setw(10) << label << " | "
                  << std::right << std::setw(5) << ids.size() << " | "
                  << std::left << std::setw(44) << joinIds(ids) << " |\n";
    }

    std::cout << "+------------+-------+----------------------------------------------+\n";
    std::cout << "| UNION_ALL  | " << std::right << std::setw(5) << union_all_ids.size()
              << " | " << std::left << std::setw(44) << joinIds(union_all_ids) << " |\n";
    std::cout << "+------------+-------+----------------------------------------------+\n";
    std::cout << "Thoi gian hop 2 con tro: " << std::fixed << std::setprecision(4)
              << elapsed_ms << " ms\n";
}

void verifyFieldPriorityOrder(const std::unordered_map<std::string, Patient>& patients_by_id) {
    std::cout << "\n================ KIEM TRA THU TU TRUONG (name -> diagnose -> age -> notes) ================\n";
    for (const auto& [pid, patient] : patients_by_id) {
        const auto tags = buildPatientFieldTags(patient);
        int prev_rank = -1;
        std::cout << "ID " << pid << ": ";
        for (std::size_t i = 0; i < tags.size(); ++i) {
            const int cur_rank = fieldPriorityRank(tags[i].field);
            assert(cur_rank >= prev_rank);
            prev_rank = cur_rank;
            if (i > 0) {
                std::cout << ", ";
            }
            std::cout << tags[i].field << "=" << tags[i].key;
        }
        std::cout << "\n";
    }
}

} // namespace

auto main() -> int {
    const IdList left_ids = {"IUP-000001-2026", "IUP-000003-2026", "IUP-000005-2026"};
    const IdList right_ids = {"IUP-000002-2026", "IUP-000003-2026", "IUP-000006-2026"};
    const IdList merged_ids = unionSortedIds(left_ids, right_ids);
    const IdList expected_merged = {
        "IUP-000001-2026", "IUP-000002-2026", "IUP-000003-2026",
        "IUP-000005-2026", "IUP-000006-2026"};
    assert(merged_ids == expected_merged);

    std::cout << "Chon che do du lieu test Union:\n";
    std::cout << "  [1] Du lieu co san\n";
    std::cout << "  [2] Nhap du lieu benh nhan tu ban phim\n";
    std::cout << "Nhap (1 hoac 2): ";

    int mode = 1;
    if (!(std::cin >> mode)) {
        clearInputStream();
        mode = 1;
    }
    clearInputStream();

    module::SyncStorage storage;
    std::unordered_map<std::string, Patient> patients_by_id;

    if (mode == 2) {
        loadKeyboardPatients(storage, patients_by_id);
    } else {
        loadPresetPatients(storage, patients_by_id);
    }

    if (patients_by_id.empty()) {
        std::cout << "[Thong bao] Khong co ho so hop le nao de kiem tra Union.\n";
        return 0;
    }

    printUnionTableForProbe(storage.getIndexing(), "viem");
    printUnionTableForProbe(storage.getIndexing(), "tam");

    const std::vector<SearchField> all_fields = {
        SearchField::Name,
        SearchField::Diagosis,
        SearchField::Age,
        SearchField::Note,
    };
    const IdList across_tam = unionAcrossFields(storage.getIndexing(), all_fields, "tam");
    std::cout << "\nunionAcrossFields('tam') -> " << joinIds(across_tam) << "\n";

    verifyFieldPriorityOrder(patients_by_id);

    std::cout << "\nTest Union (mode=" << (mode == 2 ? "keyboard" : "preset") << ") hoan tat!\n";
    return 0;
}

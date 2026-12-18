#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
#include <iostream>

using namespace indexing;
using namespace clinic;
using namespace std;

// make update && ./build/debug/test_search

namespace {
auto addPatient(InvertedIndex& index) -> void {
    constexpr int FIRST_AGE = 25;
    constexpr int SECOND_AGE = 25;
    constexpr int THIRD_AGE = 40;

    auto firstPatient = createPatient("IUP-000001-2026", "Nguyen Van Minh", FIRST_AGE,
                                      "Seasonal Flu", "Patient Minh needs rest");
    auto secondPatient = createPatient("IUP-000002-2026", "Tran Thi Lan", SECOND_AGE,
                                       "Acute Bronchitis", "Follow up in 5 days");
    auto thirdPatient =
        createPatient("IUP-000003-2026", "Le Hoang Minh", THIRD_AGE, "Broken Arm", "Cast applied");

    if (firstPatient && secondPatient && thirdPatient) {
        index.addDoc(*firstPatient);
        index.addDoc(*secondPatient);
        index.addDoc(*thirdPatient);
    }
}
} // namespace

auto main() -> int {
    InvertedIndex index;
    addPatient(index);

    auto listNameIds = index.search(SearchField::Name, "MINH");
    auto secondList = index.search(SearchField::Name, "nguyen minh");
    auto allFieldList = index.search(SearchField::All, "Minh 25 flu");
    auto allListID = index.getAllIds();

    for (const auto& name_id : listNameIds) {
        cout << name_id << " ";
    }
    cout << '\n';

    for (const auto& name_id : secondList) {
        cout << name_id << " ";
    }
    cout << '\n';

    for (const auto& patient_id : allFieldList) {
        cout << patient_id << " ";
    }
    cout << '\n';

    for (const auto& patient_id : allListID) {
        cout << patient_id << " ";
    }
    cout << '\n';

    return 0;
}
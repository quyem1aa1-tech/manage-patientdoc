#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
#include <iostream>

using namespace indexing;
using namespace clinic;
using namespace std;

// make update && ./build/debug/test_search

auto addPatient(InvertedIndex& index) -> void {
    constexpr int USER_AGE = 25;
    auto firstPatient = createPatient("IUP-000001-2026", "Nguyen Van Minh", USER_AGE,
                                      "Seasonal Flu", "Patient Minh needs rest");
    auto secondPatient = createPatient("IUP-000002-2026", "Tran Thi Lan", USER_AGE,
                                       "Acute Bronchitis", "Follow up in 5 days");
    auto thirdPatient =
        createPatient("IUP-000003-2026", "Le Hoang Minh", USER_AGE, "Broken Arm", "Cast applied");

    index.addDoc(*firstPatient);
    index.addDoc(*secondPatient);
    index.addDoc(*thirdPatient);
}

auto main() -> int {
    InvertedIndex index;

    addPatient(index);

    auto listnameIds = index.search(SearchField::Name, "MINH");
    auto secondlist = index.search(SearchField::Name, "nguyen minh");

    for (const auto& name_id : listnameIds) {
        cout << name_id << " ";
    }
    cout << '\n';

    for (const auto& name_id : secondlist) {
        cout << name_id << " ";
    }
    cout << '\n';

    return 0;
}
#include <IndexInspector.hpp>
#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
#include <iostream>

using namespace indexing;
using namespace clinic;
using namespace std;

// make update && ./build/debug/test_token_vinh

auto main() -> int {
    constexpr int Age_Patient = 30;
    constexpr int Second_Age_Patient = 25;

    auto firstpatient = createPatient("IUP-000001-2026", "Truong The Vinh", Age_Patient, "Drink more water", "Nothing here");

    auto secondpatient =
        createPatient("IUP-000002-2026", "Trinh Tran Vinh", Second_Age_Patient, "High Heat", "Nothing");

    InvertedIndex index;
    index.addDoc(*firstpatient);
    index.addDoc(*secondpatient);

    auto listNameTokens = IndexInspector::getFieldTokens(SearchField::Name, index);

    for (const auto& token : listNameTokens) {
        cout << token << " ";
    }
    cout << '\n';

    auto listAgeTokens = IndexInspector::getFieldTokens(SearchField::Age, index);
    for (const auto& token : listAgeTokens) {
        cout << token << " ";
    }
    cout << '\n';

    auto listDiagTokens = IndexInspector::getFieldTokens(SearchField::Diagosis, index);
    for (const auto& token : listDiagTokens) {
        cout << token << " ";
    }
    cout << '\n';

    auto listNoteTokens = IndexInspector::getFieldTokens(SearchField::Note, index);
     for (const auto& token : listNoteTokens) {
        cout << token << " ";
    }
    cout << '\n';

    auto listAllTokens = IndexInspector::getFieldTokens(SearchField::All, index);
    for (const auto& token : listAllTokens) {
        cout << token << " ";
    }
    cout << '\n';

}

// make update && ./build/debug/test_token_vinh
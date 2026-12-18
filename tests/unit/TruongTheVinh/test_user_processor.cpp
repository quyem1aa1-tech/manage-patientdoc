#include <IndexInspector.hpp>
#include <PatientDoc.hpp>
#include <iostream>

using namespace std;
using namespace clinic;
using namespace indexing;

// make update && ./build/debug/user_test_vinh

auto logPatientError(PatientError error) -> void {
    switch (error) {
        case PatientError::InvalidId:
            cerr << "[ERROR]: INVALID ID\n";
            break;
        case PatientError::InvalidAge:
            cerr << "[ERROR]: INVALID AGE\n";
            break;
        case PatientError::InvalidName:
            cerr << "[ERROR]: INVALID NAME\n";
            break;
        case PatientError::None:
            cerr << "[ERROR]: UNDEFINED PATIENT ERROR\n";
            break;
    }
}

auto testHappyCase(InvertedIndex& index, Patient& patient) -> void {
    cout << "================ HAPPY CASE ================";
    constexpr int CHANGE_AGE = 10;

    if (index.addDoc(patient)) {
        cout << "true\n";
    }

    cout << patient.name << '\n';
    patient.name = "Vinh";
    cout << patient.name << '\n';

    if (index.updateDoc(patient)) {
        cout << "true\n";
    }

    patient.age = CHANGE_AGE;
    if (index.updateDoc(patient)) {
        cout << "true\n";
    }
}

auto testUnhappyCase(InvertedIndex& index, Patient& patient) -> void {
    cout << "\n\n================ UNHAPPY CASE ================\n\n";
    constexpr int INPUT_AGE = 25;
    constexpr int OVER_AGE = 150;

    auto secondpatient = createPatient("IUP-000002-2026", "Truong The Huy", INPUT_AGE, "", "");

    // DIDN'T ADD SECOND PATIENT INTO INDEX
    if (!index.updateDoc(*secondpatient)) {
        cout << "false\n";
    }

    // INVALID AGE
    patient.age = OVER_AGE;
    if (!index.updateDoc(patient)) {
        cout << "false\n";
    }

    // INVALID NAME
    patient.age = INPUT_AGE;
    patient.name = "???";
    if (!index.updateDoc(patient)) {
        cout << "false\n";
    }

    patient.name = "Vinh";

    // DELETE ID AFTER THAT UPDATE ID
    index.deleteDoc(patient.id);
    if (!index.updateDoc(patient)) {
        cout << "false\n";
    }
}

auto testDataPreservation(InvertedIndex& index, Patient& patient) -> void {
    cout << "\n\n================ DATA PRESERVATION ================\n\n";
    constexpr int INPUT_AGE = 25;
    constexpr int OVER_AGE = 150;

    patient.age = OVER_AGE;
    patient.name = "???";
    if (!index.addDoc(patient)) {
        cout << "false\n";
    }

    patient.age = INPUT_AGE;
    patient.name = "Vinh";
    if (index.addDoc(patient)) {
        cout << "true\n";
    }

    if (index.updateDoc(patient)) {
        cout << "true\n";
    }

    if (index.deleteDoc(patient.id)) {
        cout << "true\n";
    }
}

auto check() -> void {
    InvertedIndex index;
    PatientError error = PatientError::None;
    constexpr int INPUT_AGE = 25;

    auto firstpatient =
        createPatient("IUP-000001-2026", "Truong The Vinh", INPUT_AGE, "", "", &error);

    if (!firstpatient.has_value()) {
        logPatientError(error);
        return;
    }

    testHappyCase(index, *firstpatient);
    testUnhappyCase(index, *firstpatient);
    testDataPreservation(index, *firstpatient);
}

auto main() -> int {
    check();
    return 0;
}
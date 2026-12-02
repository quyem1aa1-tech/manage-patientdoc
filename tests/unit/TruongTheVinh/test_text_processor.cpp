#include <PatientDoc.hpp>
#include <TextProcessor.hpp>
#include <cassert>
#include <iostream>
// find . -maxdepth 5 -type f -executable ! -path "*CMakeFiles*" ! -path "*.git*"
// cmake --build build/debug && ./build/debug/test_vinh

const int AGE_PATIENT = 25;

auto main() -> int {

    auto first = clinic::createPatient("IUP-000001-2026", "Nguyen Van A", AGE_PATIENT, "note",
                                       "25 mg water");

    if (!first.has_value()) {
        std::cout << "[ERROR]: Creating Patient Information Failedly (Please check again Patient ID, Name, Age)" << '\n';
    }
    auto result = indexing::processPatient(*first);

    if (result.diagnostic.empty()) {
        std::cout << "EMPTY DIAGNOSTIC: TRUE" << '\n';
    }

    if (result.note.empty()) {
        std::cout << "EMPTY NOTE: TRUE" << '\n';
    }

    if (result.age.empty()) {
        std::cout << "EMPTY AGE: TRUE" << '\n';
    }

    std::cout << "Age (" << result.age.size() << "): ";
    for (const auto& word : result.age) {
        std::cout << '[' << word << "] ";
    }
    std::cout << '\n';
}
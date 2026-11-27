#include <PatientDoc.hpp>
#include <TextProcessor.hpp>
#include <cassert>
#include <iostream>
#include <string>

// find . -maxdepth 5 -type f -executable ! -path "*CMakeFiles*" ! -path "*.git*"
// cmake --build build/debug && ./build/debug/test_vinh

const int AGE_PATIENT = 25;

auto main() -> int {

    clinic::Patient first{"P01", "Nguyen Van A", AGE_PATIENT, "", "25 mg water"};

    auto result = indexing::processPatient(first);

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
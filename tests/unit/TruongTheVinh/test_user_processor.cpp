#include <InvertedIndex.hpp>
#include <iostream>

// cmake --build build/debug && ./build/debug/user_test_vinh
auto main() -> int {
    if (indexing::InvertedIndex::isValidPatientId("IUP-123456-2026")) {
        std::cout << "YES" << '\n';
    }
}
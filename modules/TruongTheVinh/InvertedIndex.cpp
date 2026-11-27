#include <InvertedIndex.hpp>
#include <TextProcessor.hpp>
#include <cctype>
#include <iostream>

namespace indexing {


[[nodiscard]] auto InvertedIndex::isValidPatientId(std::string_view in_id) noexcept -> bool {

    constexpr std::string_view PREFIX = "IUP-";
    constexpr std::size_t SECOND_DASH_POS = 10;
    constexpr std::size_t LEN_ID = 15;

    if (in_id.size() != LEN_ID) {
        std::cerr << "Error: Invalid ID length (expected " << LEN_ID << " characters) .\n";
        return false;
    }

    if (in_id.substr(0, PREFIX.size()) != PREFIX || in_id[SECOND_DASH_POS] != '-') {
        std::cerr << "Error: Invalid ID format (expected IUP-XXXXXX-XXXX) .\n";
        return false;
    }

    for (std::size_t i = 4; i < LEN_ID; ++i) {
        if (i == SECOND_DASH_POS) {
            continue;
        }

        if (std::isdigit(static_cast<unsigned char>(in_id[i])) == 0) {
            std::cerr << "Error: ID must contain only digits at index: " << i << " .\n";
            return false; 
        }
    }

    return !in_id.empty();
}
} // namespace indexing
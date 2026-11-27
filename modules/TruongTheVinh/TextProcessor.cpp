#include <PatientDoc.hpp>
#include <TextProcessor.hpp>
#include <algorithm>
#include <cctype>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

constexpr int MAXAGE = 100;
constexpr int MINAGE = 0;

namespace indexing {

// Normalize uppercase letters to lowercase letters
[[nodiscard]] auto normalize(std::string_view rawText) -> std::string {
    std::string result{rawText};

    std::ranges::transform(result, result.begin(), [](unsigned char word) {
        if (std::isalnum(word) != 0) {
            return static_cast<char>(std::tolower(word));
        }
        return ' ';
    });

    return result;
}

//  Avoid duplicates
void uniqueTokens(std::vector<std::string>& tokens) {
    std::ranges::sort(tokens);

    auto duplicateRange = std::ranges::unique(tokens);

    tokens.erase(duplicateRange.begin(), duplicateRange.end());
}

// Splits a string into individual words.
[[nodiscard]] auto tokenize(std::string_view rawText) -> std::vector<std::string> {
    auto result = normalize(rawText);

    std::istringstream iss(result);
    std::vector<std::string> tokens;
    std::string word;

    while (iss >> word) {
        tokens.push_back(std::move(word));
    }

    uniqueTokens(tokens);

    return tokens;
}

// Check the patient age
[[nodiscard]] auto tokenizeAge(int age) -> std::vector<std::string> {
    if (age < MINAGE || age > MAXAGE) {
        return {};
    }

    return {std::to_string(age)};
}


// Return 4 token blocks
[[nodiscard]] auto processPatient(const clinic::Patient& patient) -> indexing::TokenizedPatient {
    return indexing::TokenizedPatient{
        .name = tokenize(patient.name),
        .diagnostic = tokenize(patient.diagnosis),
        .age = tokenizeAge(patient.age),
        .note = tokenize(patient.note),
    };
}

} // namespace indexing
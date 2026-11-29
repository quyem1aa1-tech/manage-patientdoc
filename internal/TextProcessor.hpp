#pragma once

#include <PatientDoc.hpp>
#include <string>
#include <vector>

namespace indexing {

struct TokenizedPatient {
    std::vector<std::string> name;
    std::vector<std::string> diagnostic;
    std::vector<std::string> age;
    std::vector<std::string> note;
};

[[nodiscard]] auto processPatient(const clinic::Patient& patient) -> TokenizedPatient;
[[nodiscard]] auto tokenize(std::string_view rawText) -> std::vector<std::string>;
[[nodiscard]] auto tokenize(int age) -> std::vector<std::string>;
[[nodiscard]] auto normalize(std::string_view rawText) -> std::string;
void uniqueTokens(std::vector<std::string>& tokens);

} // namespace indexing

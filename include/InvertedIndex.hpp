#pragma once

#include <string>
#include <unordered_map>
#include <unordered_set>

namespace indexing {
class InvertedIndex {
private:
    std::unordered_map<std::string, std::unordered_set<std::string>> nameIndex_;
    std::unordered_map<std::string, std::unordered_set<std::string>> diagnosisIndex_;
    std::unordered_map<std::string, std::unordered_set<std::string>> ageIndeSx_;
    std::unordered_map<std::string, std::unordered_set<std::string>> noteIndex_;

public:


};
} // namespace indexing
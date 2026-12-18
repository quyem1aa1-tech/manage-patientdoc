#pragma once

#include <InvertedIndex.hpp>
#include <string>
#include <vector>

namespace indexing {
using TokenList = std::vector<std::string>;
using IdSet = std::unordered_set<std::string>;
using FieldIndex = std::unordered_map<std::string, IdSet>;

struct IndexInspector {
    [[nodiscard]] static auto getFieldTokens(SearchField in_field,
                                           const InvertedIndex& index) -> TokenList;
};

} // namespace indexing
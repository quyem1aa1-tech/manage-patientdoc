#include <IndexInspector.hpp>
#include <string>
#include <vector>

namespace indexing {

namespace {
void appendTokens(const FieldIndex& field_index, TokenList& out_tokens) {
    out_tokens.reserve(out_tokens.size() + field_index.size());

    for (const auto& [token, id_set] : field_index) {
        (void)id_set;
        out_tokens.push_back(token);
    }
}
} // namespace

auto IndexInspector::getFieldTokens(SearchField in_field, const InvertedIndex& index) -> TokenList {
    TokenList tokens;

    switch (in_field) {
        case indexing::SearchField::Name:
            appendTokens(index.nameIndex_, tokens);
            break;
        case indexing::SearchField::Age:
            appendTokens(index.ageIndex_, tokens);
            break;
        case indexing::SearchField::Diagosis:
            appendTokens(index.diagnosisIndex_, tokens);
            break;
        case indexing::SearchField::Note:
            appendTokens(index.noteIndex_, tokens);
            break;
        case indexing::SearchField::All: {
            tokens.reserve(index.nameIndex_.size() + index.ageIndex_.size() +
                           index.diagnosisIndex_.size() + index.noteIndex_.size());
            
            appendTokens(index.nameIndex_, tokens);
            appendTokens(index.ageIndex_, tokens);
            appendTokens(index.diagnosisIndex_, tokens);
            appendTokens(index.noteIndex_, tokens);

            

            break;
        }
        default:
            break;
    }
    

    return tokens;
}
} // namespace indexing
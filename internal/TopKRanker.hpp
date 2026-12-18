#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace Autocorrect {

enum FieldMask : uint8_t {  
    FIELD_NONE  = 0,
    FIELD_NAME  = 1 << 0,
    FIELD_DIAG  = 1 << 1,
    FIELD_NOTES = 1 << 2
};

// Passed from query (Person 3)
struct CandidatePosting {
    std::string doc_id;
    uint16_t name_tf  = 0;  // Query term frequency in full_name
    uint16_t diag_tf  = 0;  // Query term frequency in diagnosis
    uint16_t note_tf = 0;  // Query term frequency in clinical_notes

    [[nodiscard]] uint8_t fieldMask() const {
        uint8_t mask = FIELD_NONE;
        if (name_tf  > 0) mask |= FIELD_NAME;
        if (diag_tf  > 0) mask |= FIELD_DIAG;
        if (note_tf > 0) mask |= FIELD_NOTES;
        return mask;
    }
};

// Returned to query (Person 3)
struct ScoredDoc {
    std::string doc_id;
    double score = 0.0;
    uint8_t matched_fields = FIELD_NONE;
};

class TopKRanker {
    private:
        double w_name;
        double w_diag;
        double w_note;

        /*
        Return better score, tie break with smaller ID
        */
        static bool isBetter(const ScoredDoc& a, const ScoredDoc& b);

        /*
        MinHeapComparator for priority queue
        */
        struct MinHeapComparator {
            bool operator()(const ScoredDoc& a, const ScoredDoc& b) const {
                return isBetter(a, b);
            }
        };

    public:
        /*
        Setup weights for each field (name, diagnosis, notes) in the scoring formula
        */
        TopKRanker(double w_name_ = 3.0, double w_diag_ = 2.0, double w_note_ = 1.0)
            : w_name(w_name_), w_diag(w_diag_), w_note(w_note_) {}
        
        /*
        Return a score using a formula
        */
        [[nodiscard]] double computeScore(const CandidatePosting& cand) const;
        
        /*
        Select the top-k documents, required CandidatePosting list; return a sorted list of ScoredDoc
        */
        std::vector<ScoredDoc> selectTopK(const std::vector<CandidatePosting>& candidates, size_t k_cands) const;
    
};

}
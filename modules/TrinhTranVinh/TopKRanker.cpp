
#include <algorithm>
#include <queue>
#include <vector>
#include "TopKRanker.hpp"

namespace Autocorrect {
    /*
    Return better score, tie break with smaller ID
    */
    bool TopKRanker::isBetter(const ScoredDoc& first_doc, const ScoredDoc& second_doc) {
        if (first_doc.score != second_doc.score) {
            return first_doc.score > second_doc.score;
        }
        return first_doc.doc_id < second_doc.doc_id;
    }

    /*
    Return a score using a formula (w_diag * diag_tf + w_name * name_tf + w_notes * notes_tf)
    */
    double TopKRanker::computeScore(const CandidatePosting& cand) const {
        return w_diag  * static_cast<double>(cand.diag_tf) +
               w_name  * static_cast<double>(cand.name_tf) +
               w_note * static_cast<double>(cand.note_tf);
    }

    /*
    Select top-k candidates based on their scores
    1. Use a min-heap to maintain the top-k candidates
    2. Compare the current candidate > the top of the heap (the smallest score)
    3. Return the vector of top-k candidates
    */
    std::vector<ScoredDoc> TopKRanker::selectTopK(const std::vector<CandidatePosting>& candidates, size_t k_cands) const {
        if (k_cands == 0 || candidates.empty()) return {};

        std::priority_queue<ScoredDoc, std::vector<ScoredDoc>, MinHeapComparator> min_heap;

        // Form min-heap of k best candidates
        for (const auto& cand : candidates) {
            double score = computeScore(cand);
            if (score <= 0.0) continue;

            ScoredDoc current{cand.doc_id, score, cand.fieldMask()};

            if (min_heap.size() < k_cands) {
                min_heap.push(current);
            } else if (isBetter(current, min_heap.top())) {
                min_heap.pop();
                min_heap.push(current);
            }
        }

        // Heap pops from worst to best -> reverse to get best to worst
        std::vector<ScoredDoc> top_k_cands;
        top_k_cands.reserve(min_heap.size());

        while (!min_heap.empty()) {
            top_k_cands.push_back(min_heap.top());
            min_heap.pop();
        }

        std::reverse(top_k_cands.begin(), top_k_cands.end());
        
        return top_k_cands;
    }
}
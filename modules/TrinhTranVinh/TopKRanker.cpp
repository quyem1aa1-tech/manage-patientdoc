
#include <algorithm>
#include <queue>
#include <vector>
#include "TopKRanker.hpp"

namespace Autocorrect {
    /*
    Return better score, tie break with smaller ID
    */
    bool TopKRanker::isBetter(const ScoredDoc& a, const ScoredDoc& b) {
        if (a.score != b.score) {
            return a.score > b.score;
        }
        return a.doc_id < b.doc_id;
    }

    /*
    Return a score using a formula (w_diag * diag_tf + w_name * name_tf + w_notes * notes_tf)
    */
    double TopKRanker::computeScore(const CandidatePosting& cand) const {
        return w_diag  * static_cast<double>(cand.diag_tf) +
               w_name  * static_cast<double>(cand.name_tf) +
               w_notes * static_cast<double>(cand.notes_tf);
    }

    /*
    Select top-k candidates based on their scores
    1. Use a min-heap to maintain the top-k candidates
    2. Compare the current candidate > the top of the heap (the smallest score)
    3. Return the vector of top-k candidates
    */
    std::vector<ScoredDoc> TopKRanker::selectTopK(const std::vector<CandidatePosting>& candidates, size_t k) const {
        if (k == 0 || candidates.empty()) return {};

        std::priority_queue<ScoredDoc, std::vector<ScoredDoc>, MinHeapComparator> min_heap;

        // Form min-heap of k best candidates
        for (const auto& cand : candidates) {
            double score = computeScore(cand);
            if (score <= 0.0) continue;

            ScoredDoc current{cand.doc_id, score, cand.fieldMask()};

            if (min_heap.size() < k) {
                min_heap.push(current);
            } else if (isBetter(current, min_heap.top())) {
                min_heap.pop();
                min_heap.push(current);
            }
        }

        // Heap pops from worst to best -> reverse to get best to worst
        std::vector<ScoredDoc> top_k;
        top_k.reserve(min_heap.size());

        while (!min_heap.empty()) {
            top_k.push_back(min_heap.top());
            min_heap.pop();
        }

        std::reverse(top_k.begin(), top_k.end());
        
        return top_k;
    }
}
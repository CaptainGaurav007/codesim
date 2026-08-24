#pragma once
#include <vector>
#include <unordered_set>
#include <algorithm>
#include "Types.h"

namespace codesim {

class SimilarityEngine {
public:
    static SimilarityResult compare(const FileFingerprints& a, const FileFingerprints& b) {
        std::unordered_set<uint64_t> setA, setB;
        for (auto& fp : a.fingerprints) setA.insert(fp.hash);
        for (auto& fp : b.fingerprints) setB.insert(fp.hash);

        size_t intersection = 0;
        const auto& smaller = setA.size() <= setB.size() ? setA : setB;
        const auto& larger  = setA.size() <= setB.size() ? setB : setA;
        for (auto h : smaller) if (larger.count(h)) intersection++;

        size_t unionSize = setA.size() + setB.size() - intersection;
        double jaccard = unionSize == 0 ? 0.0 : static_cast<double>(intersection) / unionSize;

        return SimilarityResult{a.filename, b.filename, jaccard, intersection, unionSize};
    }

    static std::vector<SimilarityResult> compareAll(const std::vector<FileFingerprints>& files) {
        std::vector<SimilarityResult> results;
        results.reserve(files.size() * (files.size() - 1) / 2);
        for (size_t i = 0; i < files.size(); ++i) {
            for (size_t j = i + 1; j < files.size(); ++j) {
                results.push_back(compare(files[i], files[j]));
            }
        }
        std::sort(results.begin(), results.end(),
                  [](const SimilarityResult& a, const SimilarityResult& b) {
                      return a.jaccardSimilarity > b.jaccardSimilarity;
                  });
        return results;
    }
};

} // namespace codesim

#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace codesim {

// A single winnowed fingerprint: a hash value and where in the token
// stream it came from (position kept for potential future "show me the
// matching region" features, not used in similarity scoring itself).
struct Fingerprint {
    uint64_t hash;
    size_t tokenPosition;

    bool operator==(const Fingerprint& other) const { return hash == other.hash; }
};

struct FileFingerprints {
    std::string filename;
    std::vector<Fingerprint> fingerprints;
    size_t tokenCount = 0; // total tokens after normalization, for reporting
};

struct SimilarityResult {
    std::string fileA;
    std::string fileB;
    double jaccardSimilarity; // 0.0 to 1.0
    size_t sharedFingerprints;
    size_t totalUniqueFingerprints;
};

} // namespace codesim

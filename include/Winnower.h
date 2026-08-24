#pragma once
#include <vector>
#include <string>
#include <deque>
#include <cstdint>
#include "Tokenizer.h"
#include "Types.h"

namespace codesim {

// Implements the Winnowing algorithm (Schleimer, Wilkerson, Aiken, 2003
// -- "Winnowing: Local Algorithms for Document Fingerprinting"), the
// actual technique behind MOSS (Measure of Software Similarity), the
// tool most university plagiarism detection is built on.
//
// The problem winnowing solves: hashing every k-gram (sliding window of
// k tokens) and comparing full hash sets is correct but expensive and
// noisy -- short, common k-grams like "if ( ID )" produce identical
// hashes across almost any two programs in the same language, which
// would swamp real similarity signal with false positives. Winnowing
// selects only a SUBSET of the k-gram hashes -- the minimum hash within
// each sliding window of w consecutive k-grams -- which provably
// guarantees that any shared substring of length >= w + k - 1 between
// two documents will have at least one matching fingerprint selected,
// while discarding most of the noise from short, common sequences.
//
// Two tunable parameters:
//   k (k-gram size): how many tokens form one hashed unit. Smaller k
//   catches shorter copied fragments but increases noise; larger k
//   requires longer verbatim-structure copying to trigger a match.
//   w (window size): how many consecutive k-gram hashes are considered
//   when picking the local minimum. Larger w means fewer fingerprints
//   are kept (less storage, faster comparison) at the cost of a slightly
//   weaker guarantee on the shortest detectable match length.
class Winnower {
public:
    Winnower(size_t kGramSize = 5, size_t windowSize = 4)
        : k_(kGramSize), w_(windowSize) {}

    FileFingerprints fingerprint(const std::string& filename, const std::string& source) const {
        auto tokens = Tokenizer::tokenize(source);
        FileFingerprints result;
        result.filename = filename;
        result.tokenCount = tokens.size();

        if (tokens.size() < k_) return result;

        std::vector<uint64_t> kGramHashes;
        kGramHashes.reserve(tokens.size() - k_ + 1);
        for (size_t i = 0; i + k_ <= tokens.size(); ++i) {
            kGramHashes.push_back(hashKGram(tokens, i, k_));
        }

        result.fingerprints = winnow(kGramHashes);
        return result;
    }

private:
    size_t k_;
    size_t w_;

    uint64_t hashKGram(const std::vector<Tokenizer::Token>& tokens, size_t start, size_t len) const {
        uint64_t h = 1469598103934665603ULL; // FNV offset basis
        for (size_t i = start; i < start + len; ++i) {
            for (char c : tokens[i].normalized) {
                h ^= static_cast<uint64_t>(static_cast<unsigned char>(c));
                h *= 1099511628211ULL; // FNV prime
            }
            h ^= static_cast<uint64_t>(tokens[i].type);
            h *= 1099511628211ULL;
        }
        return h;
    }

    std::vector<Fingerprint> winnow(const std::vector<uint64_t>& hashes) const {
        std::vector<Fingerprint> selected;
        if (hashes.empty()) return selected;
        if (hashes.size() < w_) {
            size_t minIdx = 0;
            for (size_t i = 1; i < hashes.size(); ++i)
                if (hashes[i] <= hashes[minIdx]) minIdx = i;
            selected.push_back({hashes[minIdx], minIdx});
            return selected;
        }

        std::deque<size_t> window;
        int64_t lastSelected = -1;

        for (size_t i = 0; i < hashes.size(); ++i) {
            while (!window.empty() && hashes[window.back()] > hashes[i]) window.pop_back();
            window.push_back(i);

            while (!window.empty() && window.front() + w_ <= i) window.pop_front();

            if (i + 1 >= w_) {
                size_t minIdx = window.front();
                if (static_cast<int64_t>(minIdx) != lastSelected) {
                    selected.push_back({hashes[minIdx], minIdx});
                    lastSelected = static_cast<int64_t>(minIdx);
                }
            }
        }
        return selected;
    }
};

} // namespace codesim

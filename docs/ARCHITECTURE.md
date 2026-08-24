# Architecture

## Pipeline overview

```
source file --> Tokenizer --> normalized token stream
                                       |
                                       v
                              k-gram hashing (Winnower)
                                       |
                                       v
                              winnowing (local-minima selection)
                                       |
                                       v
                              fingerprint set (per file)
                                       |
                                       v
                    Jaccard similarity (SimilarityEngine, all pairs)
                                       |
                                       v
                          ranked list of similar file pairs
```

## Tokenizer: what gets normalized and why

Every identifier (variable name, function name, anything that isn't a recognized keyword) collapses to a single `ID` token. String literal *contents* collapse to a single `STR` token (the fact that a string exists there matters for structure; its message doesn't). Numeric literals collapse to `NUM`. Comments are stripped entirely. Keywords (if, for, return, class, ...) and multi-character operators (==, &&, ->, ...) are preserved verbatim, since they carry the actual *structure* of the program -- two programs with the same control flow and the same operators, differing only in what things are named, should tokenize identically.

This is directly verified by `tokenizer_normalizes_identifiers_to_same_token` and, more importantly, by the end-to-end `winnower_renamed_variables_produce_identical_fingerprints` test, which runs a full factorial-function pair (original vs. fully-renamed-with-comments-added) through the entire pipeline and asserts 100% similarity -- not just that the tokenizer's output looks right in isolation, but that the whole pipeline delivers on the actual claim.

## Winnowing: the algorithm, precisely

Given a token stream of length n:

1. **k-gram hashing**: for every position i from 0 to n-k, hash the k consecutive tokens starting at i. This produces n-k+1 hash values (using an FNV-1a-style rolling combiner -- not cryptographic, doesn't need to be, just needs low collision probability over normalized token sequences).
2. **Winnowing**: slide a window of w consecutive k-gram hashes across the sequence. In each window, select the *minimum* hash value; if there's a tie, select the *rightmost* occurrence (the standard tie-breaking rule from the original paper -- implemented here via popping the monotonic deque on `>=` rather than `>`, which biases selection toward the most recent equal-valued candidate). A fingerprint is only added to the output once even if it remains the window minimum across several consecutive windows (`lastSelected` tracking in `Winnower::winnow`), avoiding redundant duplicate fingerprints for a long unchanging minimum run.

**The provable guarantee** (from the original paper, not just an empirical claim): if two documents share a common substring of at least w + k - 1 tokens, at least one of the k-grams within that shared substring is guaranteed to be selected as a fingerprint in both documents -- because within any window of w consecutive k-grams entirely inside the shared region, both documents compute the exact same hash values (identical tokens hash identically), so they select the exact same local minimum. This is why winnowing isn't a heuristic approximation of exact matching -- it's a formally bounded technique with a stated minimum-detectable-match-length guarantee.

**Implementation detail worth being able to explain**: the sliding-window-minimum is computed with a monotonic deque, giving O(n) amortized total work across the whole scan rather than the naive O(n*w) approach of rescanning every window from scratch. Each hash index enters and leaves the deque at most once, which is the standard argument for the amortized bound on this well-known technique (same idea as the sliding-window-maximum problem).

## Similarity scoring: Jaccard over fingerprint sets

Given two files' fingerprint sets A and B, similarity is |A intersect B| / |A union B|. Implemented by hashing into std::unordered_set and iterating the smaller set against the larger for the intersection count (a standard micro-optimization: intersection cost is bounded by the smaller set's size, not by iterating both).

Using **sets**, not multisets, is a deliberate choice: if a structural pattern like `for ( ID = NUM ; ID <= ID ; ID ++ )` happens to recur multiple times in one file (e.g., several similar loops), that shouldn't inflate the similarity score just because it appears more often -- what matters for detecting whether two files share structure is whether the pattern is *present* in both, not the raw count.

## Complexity and the O(n^2) decision

`SimilarityEngine::compareAll` computes all C(n, 2) pairwise comparisons for n input files. This is quadratic in file count, but the per-pair cost (set intersection over typically tens-to-low-hundreds of fingerprints) is small, and n itself is bounded by realistic use -- a class of dozens to a few hundred submissions per assignment. Measured: 13ms for 50 files (1,225 pairwise comparisons) -- see docs/BENCHMARKS.md.

At genuinely large scale (comparing against millions of documents -- the scale a web-wide plagiarism/duplicate-detection service would operate at), all-pairs comparison stops being viable, and real systems switch to **locality-sensitive hashing (LSH)**: bucket documents by a hash designed so that similar documents are likely to land in the same bucket, then only compare within-bucket candidates instead of every pair. This project doesn't implement LSH -- documented here explicitly as a known, deliberate scope boundary tied to the problem size this project actually targets, not an oversight or a gap the author is unaware of.

## Why not a real AST/parser-based approach

Tools like JPlag parse source code into a real abstract syntax tree per supported language and compare structural subtrees, which is strictly more precise than token-stream winnowing (it can, for example, correctly treat `a + b` and `b + a` as structurally related in ways a pure token stream can't always capture, depending on normalization choices). Building per-language parsers is a substantially larger project -- this implementation trades some precision for being genuinely language-agnostic-ish and dependency-free, which is an explicit, stated tradeoff (see README's Known Limitations), not a claim of parity with a production academic tool.

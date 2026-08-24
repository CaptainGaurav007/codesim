# codesim

A code similarity / plagiarism detection engine implementing the **Winnowing algorithm** (Schleimer, Wilkerson, Aiken, 2003) -- the same document-fingerprinting technique behind MOSS (Measure of Software Similarity), the tool most university plagiarism detection is actually built on.

## Why this exists

Naive plagiarism detection -- diffing raw text, or hashing whole files -- is trivially defeated by renaming variables, reformatting whitespace, or adding comments. This project implements the real, published technique that survives those trivial transformations: tokenize source code into a normalized stream (strip identifier names, preserve structure), hash sliding windows of tokens, then select a representative subset of those hashes (winnowing) so that any sufficiently long shared substring between two files is guaranteed to produce at least one matching fingerprint -- without the cost or noise of comparing every possible hash.

## What it does

- **Language-agnostic-ish tokenizer**: normalizes identifiers to a single `ID` token, strips comments and string contents, preserves keywords/operators/structure -- verified to produce byte-identical token streams for code that differs only by variable naming
- **Winnowing fingerprint algorithm**: k-gram hashing + sliding-window local-minimum selection, implemented with an O(n) amortized monotonic-deque sliding-window-minimum (not the naive O(n*w) rescan)
- **Jaccard similarity** over fingerprint sets, with all-pairs corpus comparison and ranked output
- **17 unit tests**, including a direct test of the core claim (renamed-variable files produce identical fingerprints) and an empirical parameter-sensitivity study (see Benchmarks)

## Quick start

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j4
ctest --output-on-failure

./codesim --dir ../data/test_corpus --threshold 0.3
```

Example output:
```
Fingerprinted 4 files (k=5, w=4):
  partial_copy.cpp: 130 tokens -> 47 fingerprints
  unrelated.cpp: 147 tokens -> 60 fingerprints
  plagiarized_renamed.cpp: 78 tokens -> 26 fingerprints
  original.cpp: 78 tokens -> 26 fingerprints

=== Pairs at or above threshold (0.3) ===
  plagiarized_renamed.cpp <-> original.cpp  similarity=1.0000  (24/24 shared)
  partial_copy.cpp <-> plagiarized_renamed.cpp  similarity=0.4000  (20/50 shared)
  partial_copy.cpp <-> original.cpp  similarity=0.4000  (20/50 shared)
```

original.cpp and plagiarized_renamed.cpp are identical logic with every variable renamed, comments added, and whitespace changed -- correctly detected at 100% similarity. partial_copy.cpp only copied one function into an otherwise-original program -- correctly detected at a proportionally lower 40%, not 100% and not 0%. This is real signal, not a hand-picked demo (see docs/BENCHMARKS.md for a 50-file classroom-scale test).

## Design decisions worth defending in an interview

**Why winnowing instead of comparing every k-gram hash.** Hashing and comparing *every* k-gram between two files is correct but expensive, and worse, noisy: short, common token sequences (`if ( ID )`, `for ( ID = NUM ;`) appear in almost any two programs in the same language and would swamp genuine similarity signal with false positives. Winnowing selects only the local-minimum hash within each sliding window of w consecutive k-grams, which the original paper proves guarantees detection of any shared substring of length >= w + k - 1, while discarding most short-sequence noise. This isn't a shortcut -- it's the actual, published, provably-correct algorithm real plagiarism detectors use.

**Why tokenize-and-normalize instead of raw text hashing.** The single most important design decision in the project. Renaming every variable in a program doesn't change its logic, and a real plagiarism detector has to see through that. The tokenizer normalizes every identifier to a single `ID` token (verified directly: `winnower_renamed_variables_produce_identical_fingerprints` in the test suite), while keywords, operators, and structural punctuation are preserved -- so the fingerprint reflects the program's *shape*, not its cosmetic surface.

**Why Jaccard similarity over sets, not multisets.** A repeated structural pattern appearing twice in one file shouldn't count double when measuring overall similarity -- what matters is whether the pattern was *present*, not how many times. Using set intersection/union over the distinct fingerprint hashes (rather than raw counts) reflects that.

**O(n^2) all-pairs comparison, deliberately.** At the actual scale plagiarism detection runs at -- a class of dozens to a few hundred submissions per assignment -- O(n^2) pairwise comparison is fast (13ms for 50 files, see Benchmarks) and simpler to reason about than approximate nearest-neighbor techniques. Documented explicitly as a scope decision: web-scale tools (comparing millions of documents) use locality-sensitive hashing (LSH) to avoid all-pairs comparison entirely, which is a real, known alternative not implemented here because it solves a scale problem this project doesn't have.

## Known limitations (stated rather than left for someone else to find)

- **Language-agnostic-ish tokenizer, not a real per-language parser.** JPlag (a real academic plagiarism tool) uses actual language-specific parsers/ASTs for higher precision -- this project's tokenizer handles C-like and Python-like syntax reasonably but isn't a substitute for real parsing, and could misclassify tokens in languages with unusual syntax it wasn't tested against.
- **No cross-language detection.** A Python solution and its C++ port of the identical algorithm won't be detected as similar -- the tokenizer doesn't attempt any language normalization.
- **No detection of semantically-equivalent-but-structurally-different rewrites** (e.g., a for loop rewritten as a while loop with the same logic) -- this requires AST-level or semantic analysis, a meaningfully larger scope than token-stream winnowing.
- **k and w are not auto-tuned.** Real tools use empirically-validated defaults per language/assignment type; this project's defaults (k=5, w=4) were chosen based on the parameter-sensitivity study in docs/BENCHMARKS.md, not a rigorous corpus-wide optimization.

## Project layout

```
include/            Header-only core: Types, Tokenizer, Winnower, SimilarityEngine
src/main.cpp          CLI driver
tests/                17 unit tests, dependency-free harness
data/test_corpus/     Small hand-crafted test cases (exact copy, renamed, partial, unrelated)
data/large_corpus/    50-file synthetic classroom-scale test set
docs/ARCHITECTURE.md  Algorithm deep-dive
docs/BENCHMARKS.md    Real k/w parameter sensitivity study + performance numbers
```

## Tech stack

C++17, CMake. No external dependencies.

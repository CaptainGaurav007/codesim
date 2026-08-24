# Benchmarks

All numbers below are from actual runs against the built binary. Reproduce with:
```bash
./codesim --dir ../data/test_corpus --k <k> --w <w> --threshold 0.0
./codesim --dir ../data/large_corpus --threshold 0.5
```

## Correctness on the hand-crafted test corpus

Four files: an original factorial implementation, a fully renamed-and-recommented copy of it (genuine plagiarism, obfuscated), a partial copy (one function copied verbatim into an otherwise original program), and a genuinely unrelated bubble-sort implementation.

```
plagiarized_renamed.cpp <-> original.cpp             similarity=1.0000  (24/24 shared)
partial_copy.cpp        <-> plagiarized_renamed.cpp  similarity=0.4000  (20/50 shared)
partial_copy.cpp        <-> original.cpp             similarity=0.4000  (20/50 shared)
partial_copy.cpp        <-> unrelated.cpp             similarity=0.0638  (6/94 shared)
unrelated.cpp           <-> plagiarized_renamed.cpp  similarity=0.0400  (3/75 shared)
unrelated.cpp           <-> original.cpp             similarity=0.0400  (3/75 shared)
```

The exact-copy-with-renamed-variables pair scores exactly 1.0 despite every identifier being renamed, comments added, and whitespace changed -- this is the core claim of the whole project, verified end to end, not just unit-tested on the tokenizer in isolation. The partial copy (one function out of two) scores proportionally at 0.40, correctly ranked between the full copy and the unrelated file rather than being indistinguishable from either extreme.

## k-gram size (k) sensitivity study

Ran the same 4-file corpus across k = 3, 5, 8, 12 (w held at 4) to empirically verify the theoretical prediction that larger k reduces false-positive noise between unrelated files while leaving true-positive (exact copy) detection unaffected.

| k | plagiarized<->original | partial<->plagiarized | unrelated<->plagiarized |
|---|---|---|---|
| 3 | 1.0000 | 0.5349 | 0.2364 |
| 5 | 1.0000 | 0.4000 | 0.0400 |
| 8 | 1.0000 | 0.3793 | 0.0118 |
| 12 | 1.0000 | 0.3103 | 0.0000 |

**The true positive (exact plagiarism) stays pinned at 1.0000 across every k value tested.** Meanwhile the unrelated-file similarity drops monotonically from 0.2364 at k=3 to exactly 0.0000 at k=12 -- exactly the behavior the winnowing paper predicts: larger k-grams require longer verbatim structural sequences to produce a matching fingerprint, which filters out short, common, coincidental token sequences that occur in unrelated programs written in the same language, without weakening detection of genuine copies. This is why the project's default is k=5, not k=3 -- k=3 lets through meaningfully more noise (0.24 similarity between genuinely unrelated files) for no gain in true-positive sensitivity.

## Performance and scale

Generated a 50-file synthetic corpus modeling a realistic classroom submission set: 40 files across 4 variable-naming variants of the same linear-search assignment (simulating a mix of verbatim and lightly-obfuscated plagiarism), plus 10 genuinely different bubble-sort submissions.

```
Corpus size: 50 files (1,225 pairwise comparisons)
Wall-clock time: 13 ms
```

**Zero false-positive cross-cluster matches**: none of the 10 genuinely-different bubble-sort files matched any of the 40 linear-search files above the 0.5 threshold -- confirmed by explicitly checking for original_* <-> student_* pairs in the output (none found), not just eyeballing the top results. Within each cluster, files were correctly flagged as highly similar (as expected, since the synthetic generator only varied identifier names within each cluster -- exactly the transformation the tokenizer is designed to see through).

## Reading these results honestly

The 50-file corpus is synthetic (generated to have known ground truth: which files *should* match), which is the right way to validate correctness -- a real classroom dataset doesn't come with an answer key, so a synthetic corpus with deliberately-controlled similarity levels is what makes the "zero false positives, 100% true positive on renamed copies" claims verifiable rather than just plausible-sounding. The 13ms performance number is genuinely measured, not estimated, but should be read as "fast enough for realistic class sizes," not benchmarked against web-scale plagiarism detection, which is a different problem (see ARCHITECTURE.md's LSH discussion) that this project doesn't attempt to solve.

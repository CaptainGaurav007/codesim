#include "TestHarness.h"
#include "Tokenizer.h"
#include "Winnower.h"
#include "SimilarityEngine.h"

using namespace codesim;

// --- Tokenizer tests ---

TEST_CASE(tokenizer_normalizes_identifiers_to_same_token) {
    auto tokens1 = Tokenizer::tokenize("int myVariable = 5;");
    auto tokens2 = Tokenizer::tokenize("int totallyDifferentName = 5;");
    ASSERT_EQ(tokens1.size(), tokens2.size());
    for (size_t i = 0; i < tokens1.size(); ++i) {
        ASSERT_EQ(tokens1[i].normalized, tokens2[i].normalized);
    }
}

TEST_CASE(tokenizer_strips_line_comments) {
    auto withComment = Tokenizer::tokenize("int x = 5; // this is a comment\nint y = 6;");
    auto withoutComment = Tokenizer::tokenize("int x = 5; \nint y = 6;");
    ASSERT_EQ(withComment.size(), withoutComment.size());
}

TEST_CASE(tokenizer_strips_block_comments) {
    auto withComment = Tokenizer::tokenize("int x = 5; /* multi\nline\ncomment */ int y = 6;");
    auto withoutComment = Tokenizer::tokenize("int x = 5;  int y = 6;");
    ASSERT_EQ(withComment.size(), withoutComment.size());
}

TEST_CASE(tokenizer_normalizes_string_contents) {
    auto tokens1 = Tokenizer::tokenize("cout << \"hello world\";");
    auto tokens2 = Tokenizer::tokenize("cout << \"totally different message\";");
    ASSERT_EQ(tokens1.size(), tokens2.size());
    for (size_t i = 0; i < tokens1.size(); ++i)
        ASSERT_EQ(tokens1[i].normalized, tokens2[i].normalized);
}

TEST_CASE(tokenizer_recognizes_keywords_distinctly_from_identifiers) {
    auto tokens = Tokenizer::tokenize("if (x) return y;");
    bool foundIf = false, foundReturn = false;
    int idCount = 0;
    for (auto& t : tokens) {
        if (t.type == Tokenizer::TokenType::KEYWORD && t.normalized == "if") foundIf = true;
        if (t.type == Tokenizer::TokenType::KEYWORD && t.normalized == "return") foundReturn = true;
        if (t.type == Tokenizer::TokenType::IDENTIFIER) idCount++;
    }
    ASSERT_TRUE(foundIf);
    ASSERT_TRUE(foundReturn);
    ASSERT_EQ(idCount, 2);
}

TEST_CASE(tokenizer_handles_multichar_operators) {
    auto tokens = Tokenizer::tokenize("if (a == b && c != d) x++;");
    bool foundEq = false, foundAnd = false, foundNeq = false, foundIncr = false;
    for (auto& t : tokens) {
        if (t.normalized == "==") foundEq = true;
        if (t.normalized == "&&") foundAnd = true;
        if (t.normalized == "!=") foundNeq = true;
        if (t.normalized == "++") foundIncr = true;
    }
    ASSERT_TRUE(foundEq);
    ASSERT_TRUE(foundAnd);
    ASSERT_TRUE(foundNeq);
    ASSERT_TRUE(foundIncr);
}

TEST_CASE(tokenizer_empty_input_produces_no_tokens) {
    auto tokens = Tokenizer::tokenize("");
    ASSERT_EQ(tokens.size(), 0u);
}

TEST_CASE(tokenizer_whitespace_only_produces_no_tokens) {
    auto tokens = Tokenizer::tokenize("   \n\t  \n  ");
    ASSERT_EQ(tokens.size(), 0u);
}

// --- Winnower tests ---

TEST_CASE(winnower_identical_files_produce_identical_fingerprints) {
    std::string src = "int add(int a, int b) { return a + b; }";
    Winnower w(3, 2);
    auto fp1 = w.fingerprint("a.cpp", src);
    auto fp2 = w.fingerprint("b.cpp", src);
    ASSERT_EQ(fp1.fingerprints.size(), fp2.fingerprints.size());
    for (size_t i = 0; i < fp1.fingerprints.size(); ++i)
        ASSERT_EQ(fp1.fingerprints[i].hash, fp2.fingerprints[i].hash);
}

TEST_CASE(winnower_renamed_variables_produce_identical_fingerprints) {
    std::string original = "int factorial(int n) { int result = 1; for (int i = 2; i <= n; i++) { result = result * i; } return result; }";
    std::string renamed  = "int factorial(int number) { int product = 1; for (int counter = 2; counter <= number; counter++) { product = product * counter; } return product; }";

    Winnower w(5, 4);
    auto fpOrig = w.fingerprint("orig.cpp", original);
    auto fpRenamed = w.fingerprint("renamed.cpp", renamed);

    auto result = SimilarityEngine::compare(fpOrig, fpRenamed);
    ASSERT_NEAR(result.jaccardSimilarity, 1.0, 0.001);
}

TEST_CASE(winnower_completely_different_code_has_low_similarity) {
    std::string a = "int add(int x, int y) { return x + y; }";
    std::string b = "std::vector<int> reverse(std::vector<int> v) { std::reverse(v.begin(), v.end()); return v; }";

    Winnower w(5, 4);
    auto fpA = w.fingerprint("a.cpp", a);
    auto fpB = w.fingerprint("b.cpp", b);
    auto result = SimilarityEngine::compare(fpA, fpB);
    ASSERT_TRUE(result.jaccardSimilarity < 0.3);
}

TEST_CASE(winnower_too_short_file_does_not_crash) {
    Winnower w(5, 4);
    auto fp = w.fingerprint("tiny.cpp", "int x;");
    ASSERT_TRUE(fp.fingerprints.empty());
}

TEST_CASE(winnower_empty_file_does_not_crash) {
    Winnower w(5, 4);
    auto fp = w.fingerprint("empty.cpp", "");
    ASSERT_TRUE(fp.fingerprints.empty());
    ASSERT_EQ(fp.tokenCount, 0u);
}

TEST_CASE(winnower_fingerprint_count_shrinks_relative_to_kgram_count) {
    std::string src = "int a = 1; int b = 2; int c = 3; int d = 4; int e = 5; int f = 6; int g = 7;";
    Winnower w(3, 4);
    auto fp = w.fingerprint("x.cpp", src);
    auto tokens = Tokenizer::tokenize(src);
    size_t kGramCount = tokens.size() >= 3 ? tokens.size() - 3 + 1 : 0;
    ASSERT_TRUE(fp.fingerprints.size() <= kGramCount);
    ASSERT_TRUE(fp.fingerprints.size() > 0);
}

// --- SimilarityEngine tests ---

TEST_CASE(similarity_engine_self_comparison_is_1) {
    std::string src = "int main() { return 0; }";
    Winnower w(3, 2);
    auto fp = w.fingerprint("a.cpp", src);
    auto result = SimilarityEngine::compare(fp, fp);
    ASSERT_NEAR(result.jaccardSimilarity, 1.0, 0.0001);
}

TEST_CASE(similarity_engine_compareAll_sorts_descending) {
    Winnower w(3, 2);
    std::vector<FileFingerprints> files;
    files.push_back(w.fingerprint("a.cpp", "int add(int x, int y) { return x + y; }"));
    files.push_back(w.fingerprint("b.cpp", "int add(int p, int q) { return p + q; }"));
    files.push_back(w.fingerprint("c.cpp", "std::string reverse(std::string s) { return std::string(s.rbegin(), s.rend()); }"));

    auto results = SimilarityEngine::compareAll(files);
    ASSERT_EQ(results.size(), 3u);
    for (size_t i = 1; i < results.size(); ++i)
        ASSERT_TRUE(results[i-1].jaccardSimilarity >= results[i].jaccardSimilarity);
}

TEST_CASE(similarity_engine_empty_fingerprints_do_not_crash) {
    FileFingerprints empty1, empty2;
    empty1.filename = "a.cpp";
    empty2.filename = "b.cpp";
    auto result = SimilarityEngine::compare(empty1, empty2);
    ASSERT_EQ(result.jaccardSimilarity, 0.0);
}

int main() {
    return testharness::runAll() == 0 ? 0 : 1;
}

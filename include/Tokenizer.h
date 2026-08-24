#pragma once
#include <string>
#include <vector>
#include <cctype>
#include <unordered_set>
#include <algorithm>

namespace codesim {

// Tokenizes source code into a normalized stream where the actual
// identity of variable/function names is stripped out, but structural
// tokens (keywords, operators, literal types) are preserved.
//
// This is the single most important design decision in the whole
// project: naive plagiarism detection that hashes raw text is trivially
// defeated by renaming every variable. Real detectors (MOSS, JPlag) all
// tokenize into a normalized stream first for exactly this reason -- two
// files that are identical except for variable names should produce
// IDENTICAL token streams, which is what makes the fingerprinting step
// downstream actually catch the plagiarism.
//
// Deliberately language-agnostic-ish (works reasonably on C++/Java/
// Python-like syntax) rather than a full language-specific parser with a
// real AST -- a real production tool (JPlag) uses per-language parsers
// for higher precision, which is a known, documented scope tradeoff, not
// an oversight (see docs/ARCHITECTURE.md).
class Tokenizer {
public:
    enum class TokenType { KEYWORD, IDENTIFIER, NUMBER, STRING, OPERATOR, PUNCTUATION };

    struct Token {
        TokenType type;
        std::string normalized; // what actually goes into the hash stream
    };

    static std::vector<Token> tokenize(const std::string& source) {
        std::vector<Token> tokens;
        size_t i = 0;
        const size_t n = source.size();

        while (i < n) {
            char c = source[i];

            if (std::isspace(static_cast<unsigned char>(c))) { i++; continue; }

            if ((c == '/' && i + 1 < n && source[i+1] == '/')) {
                while (i < n && source[i] != '\n') i++;
                continue;
            }
            if (c == '#') {
                while (i < n && source[i] != '\n') i++;
                continue;
            }
            if (c == '/' && i + 1 < n && source[i+1] == '*') {
                i += 2;
                while (i + 1 < n && !(source[i] == '*' && source[i+1] == '/')) i++;
                i = std::min(i + 2, n);
                continue;
            }

            if (c == '"' || c == '\'') {
                char quote = c;
                i++;
                while (i < n && source[i] != quote) {
                    if (source[i] == '\\' && i + 1 < n) i++;
                    i++;
                }
                if (i < n) i++;
                tokens.push_back({TokenType::STRING, "STR"});
                continue;
            }

            if (std::isdigit(static_cast<unsigned char>(c))) {
                while (i < n && (std::isalnum(static_cast<unsigned char>(source[i])) || source[i] == '.')) i++;
                tokens.push_back({TokenType::NUMBER, "NUM"});
                continue;
            }

            if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
                size_t start = i;
                while (i < n && (std::isalnum(static_cast<unsigned char>(source[i])) || source[i] == '_')) i++;
                std::string word = source.substr(start, i - start);
                if (isKeyword(word)) {
                    tokens.push_back({TokenType::KEYWORD, word});
                } else {
                    tokens.push_back({TokenType::IDENTIFIER, "ID"});
                }
                continue;
            }

            static const std::vector<std::string> multiCharOps = {
                "==", "!=", "<=", ">=", "&&", "||", "+=", "-=", "*=", "/=",
                "->", "::", "++", "--", "<<", ">>"
            };
            bool matchedMulti = false;
            for (auto& op : multiCharOps) {
                if (source.compare(i, op.size(), op) == 0) {
                    tokens.push_back({TokenType::OPERATOR, op});
                    i += op.size();
                    matchedMulti = true;
                    break;
                }
            }
            if (matchedMulti) continue;

            tokens.push_back({TokenType::PUNCTUATION, std::string(1, c)});
            i++;
        }

        return tokens;
    }

private:
    static bool isKeyword(const std::string& word) {
        static const std::unordered_set<std::string> keywords = {
            "if", "else", "elif", "for", "while", "do", "switch", "case", "default",
            "break", "continue", "return", "goto",
            "int", "float", "double", "char", "bool", "void", "long", "short",
            "unsigned", "signed", "auto", "const", "static", "class", "struct",
            "public", "private", "protected", "virtual", "override", "friend",
            "namespace", "using", "typedef", "template", "typename",
            "new", "delete", "this", "self", "super",
            "true", "false", "null", "nullptr", "none", "None", "True", "False",
            "try", "catch", "finally", "except", "throw", "raise",
            "import", "include", "from", "as", "def", "function", "lambda",
            "and", "or", "not", "in", "is",
            "extends", "implements", "interface", "enum",
        };
        return keywords.count(word) > 0;
    }
};

} // namespace codesim

// codesim: a code similarity / plagiarism detection engine using the
// Winnowing algorithm (Schleimer, Wilkerson, Aiken 2003), the same
// technique behind MOSS.
//
// Usage:
//   codesim --dir <folder_of_source_files> [--k 5] [--w 4] [--threshold 0.3]
//
// See docs/ARCHITECTURE.md for algorithm details and design rationale.

#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <iomanip>
#include <vector>
#include <string>
#include "Winnower.h"
#include "SimilarityEngine.h"

namespace fs = std::filesystem;
using namespace codesim;

namespace {

std::string readFile(const fs::path& path) {
    std::ifstream f(path);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

void printUsage() {
    std::cout <<
        "codesim - code similarity detection via Winnowing fingerprinting\n\n"
        "Usage:\n"
        "  codesim --dir <folder> [--k <int>] [--w <int>] [--threshold <float>]\n\n"
        "  --dir        Directory of source files to compare (all files in it)\n"
        "  --k          k-gram size in tokens (default 5)\n"
        "  --w          winnowing window size (default 4)\n"
        "  --threshold  only report pairs with similarity >= this (default 0.3)\n";
}

} // namespace

int main(int argc, char** argv) {
    std::string dirPath;
    size_t k = 5, w = 4;
    double threshold = 0.3;

    std::vector<std::string> args(argv + 1, argv + argc);
    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--dir" && i + 1 < args.size()) dirPath = args[++i];
        else if (args[i] == "--k" && i + 1 < args.size()) k = std::stoul(args[++i]);
        else if (args[i] == "--w" && i + 1 < args.size()) w = std::stoul(args[++i]);
        else if (args[i] == "--threshold" && i + 1 < args.size()) threshold = std::stod(args[++i]);
        else if (args[i] == "--help" || args[i] == "-h") { printUsage(); return 0; }
    }

    if (dirPath.empty()) { printUsage(); return 1; }

    Winnower winnower(k, w);
    std::vector<FileFingerprints> allFiles;

    for (auto& entry : fs::directory_iterator(dirPath)) {
        if (!entry.is_regular_file()) continue;
        std::string content = readFile(entry.path());
        auto fp = winnower.fingerprint(entry.path().filename().string(), content);
        allFiles.push_back(fp);
    }

    if (allFiles.size() < 2) {
        std::cerr << "Need at least 2 files to compare; found " << allFiles.size() << "\n";
        return 1;
    }

    std::cout << "Fingerprinted " << allFiles.size() << " files (k=" << k << ", w=" << w << "):\n";
    for (auto& f : allFiles) {
        std::cout << "  " << f.filename << ": " << f.tokenCount << " tokens -> "
                  << f.fingerprints.size() << " fingerprints\n";
    }

    auto results = SimilarityEngine::compareAll(allFiles);

    std::cout << "\n=== Pairs at or above threshold (" << threshold << ") ===\n";
    bool any = false;
    for (auto& r : results) {
        if (r.jaccardSimilarity < threshold) break;
        any = true;
        std::cout << std::fixed << std::setprecision(4)
                   << "  " << r.fileA << " <-> " << r.fileB
                   << "  similarity=" << r.jaccardSimilarity
                   << "  (" << r.sharedFingerprints << "/" << r.totalUniqueFingerprints << " shared)\n";
    }
    if (!any) std::cout << "  (none)\n";

    return 0;
}

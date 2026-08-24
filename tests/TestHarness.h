#pragma once
#include <iostream>
#include <string>
#include <functional>
#include <vector>

namespace testharness {

struct TestCase {
    std::string name;
    std::function<void()> fn;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Registrar {
    Registrar(const std::string& name, std::function<void()> fn) {
        registry().push_back({name, std::move(fn)});
    }
};

inline int runAll() {
    int failed = 0;
    for (auto& t : registry()) {
        try {
            t.fn();
            std::cout << "[PASS] " << t.name << "\n";
        } catch (const std::exception& e) {
            std::cout << "[FAIL] " << t.name << " -- " << e.what() << "\n";
            failed++;
        }
    }
    std::cout << "\n" << (registry().size() - failed) << "/" << registry().size() << " tests passed\n";
    return failed;
}

} // namespace testharness

#define TEST_CASE(name) \
    void test_##name(); \
    static testharness::Registrar registrar_##name(#name, test_##name); \
    void test_##name()

#define ASSERT_TRUE(cond) \
    if (!(cond)) throw std::runtime_error("ASSERT_TRUE failed: " #cond)

#define ASSERT_EQ(a, b) \
    if (!((a) == (b))) throw std::runtime_error("ASSERT_EQ failed: " #a " != " #b)

#define ASSERT_NEAR(a, b, eps) \
    if (std::abs((double)(a) - (double)(b)) > (eps)) throw std::runtime_error("ASSERT_NEAR failed: " #a " !~ " #b)

// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <exception>
#include <format>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace polarpins::test {

struct TestCase {
    const char* name;
    void (*function)();
};

struct AbortTest {};

inline std::vector<TestCase>& Registry() {
    static std::vector<TestCase> cases;
    return cases;
}

inline int& FailureCount() {
    static int failures = 0;
    return failures;
}

struct Registrar {
    Registrar(const char* name, void (*function)()) { Registry().push_back({name, function}); }
};

inline std::string FormatWideForLog(std::wstring_view text) {
    std::string out;
    out.reserve(text.size() + 2);
    out += '"';
    for (const wchar_t c : text) {
        if (c >= L' ' && c <= L'~') {
            out += static_cast<char>(c);
        } else {
            out += std::format("\\u{:04X}", static_cast<unsigned>(c));
        }
    }
    out += '"';
    return out;
}

template <typename T>
std::string FormatValue(const T& value) {
    using Decayed = std::decay_t<T>;
    if constexpr (std::is_same_v<Decayed, bool>) {
        return value ? "true" : "false";
    } else if constexpr (std::is_same_v<Decayed, std::nullptr_t>) {
        return "nullptr";
    } else if constexpr (std::is_same_v<Decayed, std::string> ||
                         std::is_same_v<Decayed, std::string_view>) {
        return "\"" + std::string(value) + "\"";
    } else if constexpr (std::is_same_v<Decayed, const char*> || std::is_same_v<Decayed, char*>) {
        return value ? ("\"" + std::string(value) + "\"") : "nullptr";
    } else if constexpr (std::is_same_v<Decayed, std::wstring> ||
                         std::is_same_v<Decayed, std::wstring_view>) {
        return FormatWideForLog(value);
    } else if constexpr (std::is_same_v<Decayed, const wchar_t*> ||
                         std::is_same_v<Decayed, wchar_t*>) {
        return value ? FormatWideForLog(value) : "nullptr";
    } else if constexpr (std::is_enum_v<Decayed>) {
        return std::to_string(static_cast<std::underlying_type_t<Decayed>>(value));
    } else if constexpr (std::is_integral_v<Decayed>) {
        return std::to_string(value);
    } else if constexpr (std::is_floating_point_v<Decayed>) {
        return std::format("{:.6g}", static_cast<double>(value));
    } else if constexpr (std::is_pointer_v<Decayed>) {
        return value ? std::format("0x{:x}", reinterpret_cast<std::uintptr_t>(value)) : "nullptr";
    } else {
        return "?";
    }
}

inline void ReportFailure(const char* file, int line, const char* expression) {
    std::printf("  FAILED %s(%d): %s\n", file, line, expression);
    std::fflush(stdout);
    ++FailureCount();
}

inline void ReportFailureDetail(const char* file, int line, const char* expression,
                                std::string_view detail) {
    std::printf("  FAILED %s(%d): %s (%.*s)\n", file, line, expression,
                static_cast<int>(detail.size()), detail.data());
    std::fflush(stdout);
    ++FailureCount();
}

inline bool MatchesFilter(std::string_view name, std::string_view filter) {
    if (filter.empty()) {
        return true;
    }
    const auto lower = [](char c) {
        return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    };
    return std::ranges::search(name, filter, {}, lower, lower).begin() != name.end();
}

struct RunOptions {
    std::string filter;
    bool listOnly = false;
};

inline RunOptions ParseRunOptions(int argc, const char* const* argv) {
    RunOptions options;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--list") {
            options.listOnly = true;
        } else if (arg == "--filter" && i + 1 < argc) {
            options.filter = argv[++i];
        } else if (arg.starts_with("--filter=")) {
            options.filter = std::string(arg.substr(9));
        } else if (!arg.starts_with("--") && options.filter.empty()) {
            options.filter = std::string(arg);
        }
    }
    return options;
}

// Runs every registered test (or those matching a filter) and prints one line for each.
inline int RunAllTests(const RunOptions& options) {
    if (options.listOnly) {
        for (const TestCase& test : Registry()) {
            if (MatchesFilter(test.name, options.filter)) {
                std::printf("%s\n", test.name);
            }
        }
        return 0;
    }

    size_t ran = 0;
    for (const TestCase& test : Registry()) {
        if (!MatchesFilter(test.name, options.filter)) {
            continue;
        }
        ++ran;
        const int before = FailureCount();
        try {
            test.function();
        } catch (const AbortTest&) {
            // Already reported by REQUIRE.
        } catch (const std::exception& error) {
            std::printf("  EXCEPTION in %s: %s\n", test.name, error.what());
            ++FailureCount();
        } catch (...) {
            std::printf("  EXCEPTION in %s: unknown exception\n", test.name);
            ++FailureCount();
        }
        std::printf("%s %s\n", FailureCount() == before ? "ok    " : "FAIL  ", test.name);
        std::fflush(stdout);
    }
    if (ran == 0 && !options.filter.empty()) {
        std::printf("No tests matched filter: %s\n", options.filter.c_str());
        return 1;
    }
    std::printf("\n%zu tests, %d failed checks\n", ran, FailureCount());
    return FailureCount() == 0 ? 0 : 1;
}

inline int RunAllTests(int argc = 0, const char* const* argv = nullptr) {
    return RunAllTests(ParseRunOptions(argc, argv));
}

}  // namespace polarpins::test

#define TEST(name)                                                           \
    static void name();                                                      \
    static const ::polarpins::test::Registrar registrar_##name(#name, name); \
    static void name()

#define CHECK(condition)                                                      \
    do {                                                                      \
        if (!(condition)) {                                                   \
            ::polarpins::test::ReportFailure(__FILE__, __LINE__, #condition); \
        }                                                                     \
    } while (false)

#define REQUIRE(condition)                                                    \
    do {                                                                      \
        if (!(condition)) {                                                   \
            ::polarpins::test::ReportFailure(__FILE__, __LINE__, #condition); \
            throw ::polarpins::test::AbortTest{};                             \
        }                                                                     \
    } while (false)

#define CHECK_EQ(actual, expected)                                                        \
    do {                                                                                  \
        const auto& polarpinsActual_ = (actual);                                          \
        const auto& polarpinsExpected_ = (expected);                                      \
        if (!(polarpinsActual_ == polarpinsExpected_)) {                                  \
            ::polarpins::test::ReportFailureDetail(                                       \
                __FILE__, __LINE__, #actual " == " #expected,                             \
                "actual: " + ::polarpins::test::FormatValue(polarpinsActual_) +           \
                    ", expected: " + ::polarpins::test::FormatValue(polarpinsExpected_)); \
        }                                                                                 \
    } while (false)

// Also prints what was being checked, for checks made in a loop.
#define CHECK_FOR(condition, what)                                            \
    do {                                                                      \
        if (!(condition)) {                                                   \
            std::printf("  for %ls:\n", std::wstring(what).c_str());          \
            ::polarpins::test::ReportFailure(__FILE__, __LINE__, #condition); \
        }                                                                     \
    } while (false)

#define CHECK_NEAR(actual, expected, tolerance)                                                    \
    do {                                                                                           \
        const double polarpinsActual_ = static_cast<double>(actual);                               \
        const double polarpinsExpected_ = static_cast<double>(expected);                           \
        const double polarpinsTol_ = static_cast<double>(tolerance);                               \
        const double polarpinsDiff_ = std::abs(polarpinsActual_ - polarpinsExpected_);             \
        if (!(polarpinsDiff_ <= polarpinsTol_)) {                                                  \
            ::polarpins::test::ReportFailureDetail(                                                \
                __FILE__, __LINE__, #actual " ~= " #expected,                                      \
                std::format("actual: {:.6g}, expected: {:.6g}, diff: {:.6g}, tolerance: {:.6g}",   \
                            polarpinsActual_, polarpinsExpected_, polarpinsDiff_, polarpinsTol_)); \
        }                                                                                          \
    } while (false)

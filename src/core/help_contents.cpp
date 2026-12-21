// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/help_contents.hpp"

#include <utility>

namespace polarpins::core {
namespace {

std::wstring_view Trim(std::wstring_view text) {
    constexpr std::wstring_view kBlank = L" \t\r\n";
    const size_t first = text.find_first_not_of(kBlank);
    if (first == std::wstring_view::npos) {
        return {};
    }
    return text.substr(first, text.find_last_not_of(kBlank) - first + 1);
}

}  // namespace

std::vector<HelpTopic> ParseHelpContents(std::wstring_view html) {
    std::vector<HelpTopic> topics;
    const size_t begin = html.find(L"<!--");
    if (begin == std::wstring_view::npos) {
        return topics;
    }
    const size_t bodyStart = begin + 4;
    const size_t end = html.find(L"-->", bodyStart);
    if (end == std::wstring_view::npos) {
        return topics;
    }
    std::wstring_view body = html.substr(bodyStart, end - bodyStart);

    std::vector<std::pair<int, int>> open;  // indent and index of the enclosing topics
    while (!body.empty()) {
        const size_t lineEnd = body.find(L'\n');
        std::wstring_view line = body.substr(0, lineEnd);
        body = lineEnd == std::wstring_view::npos ? std::wstring_view{} : body.substr(lineEnd + 1);

        const size_t equals = line.find(L'=');
        if (Trim(line).empty() || equals == std::wstring_view::npos) {
            continue;
        }
        const int indent = static_cast<int>(line.find_first_not_of(L' '));
        while (!open.empty() && open.back().first >= indent) {
            open.pop_back();
        }
        HelpTopic topic;
        topic.title = Trim(line.substr(0, equals));
        topic.anchor = Trim(line.substr(equals + 1));
        topic.parent = open.empty() ? -1 : open.back().second;
        open.emplace_back(indent, static_cast<int>(topics.size()));
        topics.push_back(std::move(topic));
    }
    return topics;
}

bool IsWebLink(std::wstring_view url) {
    return url.starts_with(L"https://");
}

std::wstring_view HelpFileName(std::wstring_view path) {
    const size_t folder = path.rfind(L'/');
    return folder == std::wstring_view::npos ? path : path.substr(folder + 1);
}

}  // namespace polarpins::core

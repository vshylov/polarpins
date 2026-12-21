// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "app/language_catalog.hpp"

#include <algorithm>
#include <cwctype>
#include <functional>
#include <map>
#include <ranges>
#include <system_error>

#include "core/language_file.hpp"
#include "core/profile_backup.hpp"
#include "win/content.hpp"
#include "win/file_io.hpp"

namespace polarpins::app {
namespace {

// The names of the files in resources/languages, which content.rc builds in.
constexpr const wchar_t* kBuiltIn[] = {
    L"chinese_simplified",
    L"czech",
    L"french",
    L"german",
    L"italian",
    L"japanese",
    L"korean",
    L"polish",
    L"portuguese_brazil",
    L"portuguese_portugal",
    L"russian",
    L"spanish",
    L"ukrainian",
};

std::wstring Lowercase(std::wstring text) {
    std::ranges::transform(text, text.begin(),
                           [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    return text;
}

}  // namespace

LanguageCatalog::LanguageCatalog(std::filesystem::path folder) : folder_(std::move(folder)) {}

std::optional<core::IniDocument> LanguageCatalog::Load(const std::wstring& id) const {
    // The id comes from the options or the command line, and its file is looked for in the
    // folder. So that is to be a file there and nothing else: no path, and no device.
    const std::wstring name = id + L".ini";
    if (id.empty() || !core::IsPlainFileName(name)) {
        return std::nullopt;
    }
    std::optional<std::wstring> text = win::ReadTextFile(folder_ / name);
    if (!text) {
        if (const auto content = win::FindContent(name)) {
            text = win::DecodeText(*content);
        }
    }
    if (!text) {
        return std::nullopt;
    }
    core::IniDocument file = core::IniDocument::Parse(*text);
    if (!file.HasSection(L"Strings")) {
        return std::nullopt;
    }
    return file;
}

std::vector<std::wstring> LanguageCatalog::Ids() const {
    // By lowercase id, so that a file replaces a built-in.
    std::map<std::wstring, std::wstring, std::less<>> byKey;
    for (const wchar_t* id : kBuiltIn) {
        byKey.try_emplace(id, id);
    }
    std::error_code error;
    for (std::filesystem::directory_iterator it(folder_, error), end; !error && it != end;
         it.increment(error)) {
        const std::filesystem::path& path = it->path();
        if (Lowercase(path.extension().wstring()) == L".ini") {
            const std::wstring id = path.stem().wstring();
            byKey.insert_or_assign(Lowercase(id), id);
        }
    }
    std::vector<std::wstring> ids;
    ids.reserve(byKey.size());
    for (std::wstring& id : byKey | std::views::values) {
        ids.push_back(std::move(id));
    }
    return ids;
}

std::vector<ui::strings::LanguageChoice> LanguageCatalog::List() const {
    std::vector<ui::strings::LanguageChoice> languages;
    for (const std::wstring& id : Ids()) {
        if (const auto file = Load(id)) {
            languages.emplace_back(id, core::LanguageName(*file, id));
        }
    }
    std::ranges::sort(languages, [](const auto& a, const auto& b) { return a.name < b.name; });
    languages.emplace(languages.begin(), std::wstring{}, ui::strings::kLanguageDefault);
    return languages;
}

void LanguageCatalog::Activate(const std::wstring& id) const {
    const std::optional<core::IniDocument> file = id.empty() ? std::nullopt : Load(id);
    ui::strings::SetLanguage(file ? &*file : nullptr);
}

std::wstring LanguageCatalog::ForLocales(const std::vector<std::wstring>& preferred) const {
    std::vector<core::LanguageOffer> offers;
    for (const std::wstring& id : Ids()) {
        if (const auto file = Load(id)) {
            offers.emplace_back(id, core::LanguageLocales(*file));
        }
    }
    return core::LanguageForLocales(preferred, offers);
}

std::wstring LanguageCatalog::IdOf(const std::wstring& name) const {
    const std::wstring wanted = Lowercase(name);
    for (const std::wstring& id : Ids()) {
        if (Lowercase(id) == wanted && Load(id)) {
            return id;
        }
    }
    return {};
}

}  // namespace polarpins::app

// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/strings.hpp"

#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

#include "core/ini_document.hpp"
#include "core/language_file.hpp"

namespace polarpins::ui::strings {
namespace {

struct Entry {
    const wchar_t* key;
    const wchar_t* english;
    const wchar_t* shortcut;
};

constexpr Entry kEntries[] = {
#define POLARPINS_TEXT(name, key, english, shortcut) {key, english, shortcut},
#include "ui/strings.inc"
#undef POLARPINS_TEXT
};

// What a language is to the program: its texts, in the order of the list, and
// the font that it asks for, if any.
struct Language {
    std::vector<std::wstring> texts;
    std::wstring font;
};

std::unique_ptr<Language> BuildLanguage(const core::IniDocument* translation) {
    auto language = std::make_unique<Language>();
    language->texts.reserve(std::size(kEntries));
    for (const Entry& entry : kEntries) {
        std::wstring text = entry.english;
        if (translation) {
            if (const std::wstring* raw = translation->Find(L"Strings", entry.key)) {
                text = core::ResolveTranslation(*raw, entry.english);
            }
        }
        text += entry.shortcut;
        language->texts.push_back(std::move(text));
    }
    if (translation) {
        language->font = core::LanguageFont(*translation);
    }
    return language;
}

const Language& English() {
    static const std::unique_ptr<Language> language = BuildLanguage(nullptr);
    return *language;
}

// Another thread may be reading the previous language, so languages are never
// freed. There is one per language switch.
struct Languages {
    std::atomic<const Language*> current{nullptr};
    std::mutex lock;
    std::vector<std::unique_ptr<Language>> kept;
};

Languages& TheLanguages() {
    static Languages languages;
    return languages;
}

const Language& Current() {
    const Language* language = TheLanguages().current.load();
    return language ? *language : English();
}

BOOL CALLBACK NotifyWindow(HWND window, LPARAM) {
    DWORD process = 0;
    GetWindowThreadProcessId(window, &process);
    if (process == GetCurrentProcessId()) {
        PostMessageW(window, LanguageChangedMessage(), 0, 0);
    }
    return TRUE;
}

}  // namespace

const wchar_t* Text::c_str() const {
    if (id_ == TextId::None) {
        return L"";
    }
    return Current().texts[static_cast<size_t>(id_)].c_str();
}

void SetLanguage(const core::IniDocument* translation) {
    Languages& languages = TheLanguages();
    if (!translation) {
        languages.current.store(&English());
        return;
    }
    std::unique_ptr<Language> language = BuildLanguage(translation);
    const Language* published = language.get();
    {
        const std::scoped_lock lock(languages.lock);
        languages.kept.push_back(std::move(language));
    }
    languages.current.store(published);
}

const wchar_t* FontFamily() {
    return Current().font.c_str();
}

void NotifyLanguageChanged() {
    EnumWindows(NotifyWindow, 0);
}

UINT LanguageChangedMessage() {
    static const UINT message = RegisterWindowMessageW(L"PolarPins.LanguageChanged");
    return message;
}

}  // namespace polarpins::ui::strings

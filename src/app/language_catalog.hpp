// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "core/ini_document.hpp"
#include "ui/strings.hpp"

namespace polarpins::app {

// The languages built into the program and those in the profile's languages
// folder. A file in the folder takes the place of a built-in language of the
// same name.
class LanguageCatalog {
public:
    explicit LanguageCatalog(std::filesystem::path folder);

    // English comes first, the others are sorted by name.
    std::vector<ui::strings::LanguageChoice> List() const;

    // An unknown language gives English.
    void Activate(const std::wstring& id) const;

    // The language for someone who has chosen none: the one for the first of
    // the languages of Windows, which are in the order of the user's liking,
    // that the program has. Empty for English. Of two languages for the same
    // one of Windows, the first by its id is taken.
    std::wstring ForLocales(const std::vector<std::wstring>& preferred) const;

    // The id of the language of that name, in whatever case its letters are.
    // Empty for English, and for a name that is no language.
    std::wstring IdOf(const std::wstring& name) const;

private:
    // Of the built-in languages and of the files in the folder, in the order
    // of their names in small letters. Not all of them need be languages.
    std::vector<std::wstring> Ids() const;
    std::optional<core::IniDocument> Load(const std::wstring& id) const;

    std::filesystem::path folder_;
};

}  // namespace polarpins::app

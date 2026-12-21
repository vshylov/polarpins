// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/font_faces.hpp"

#include <windows.h>
#include <dwrite_3.h>
#include <wrl/client.h>

#include <algorithm>
#include <cwchar>
#include <functional>
#include <map>
#include <ranges>
#include <span>
#include <string>
#include <string_view>

using Microsoft::WRL::ComPtr;

namespace polarpins::win {
namespace {

// What GDI says about a name, and whether DirectWrite has described it since.
struct ListedFace {
    core::FontFace face;
    bool described = false;
};
using ListedFaces = std::map<std::wstring, ListedFace, std::less<>>;

int CALLBACK CollectFace(const LOGFONTW* font, const TEXTMETRICW*, DWORD type, LPARAM data) {
    if ((type & TRUETYPE_FONTTYPE) && font->lfCharSet != SYMBOL_CHARSET &&
        font->lfFaceName[0] != L'@') {
        ListedFace listed;
        listed.face.name = font->lfFaceName;
        listed.face.family = font->lfFaceName;
        // For a TrueType font the structure is the longer one.
        listed.face.style = reinterpret_cast<const ENUMLOGFONTEXW*>(font)->elfStyle;
        listed.face.weight = font->lfWeight;
        listed.face.askWeight = font->lfWeight;
        // A name comes once for every script that its font covers.
        reinterpret_cast<ListedFaces*>(data)->try_emplace(font->lfFaceName, std::move(listed));
    }
    return 1;
}

ListedFaces ListGdiFaces(HDC dc) {
    ListedFaces faces;
    LOGFONTW filter{};
    filter.lfCharSet = DEFAULT_CHARSET;
    EnumFontFamiliesExW(dc, &filter, CollectFace, reinterpret_cast<LPARAM>(&faces), 0);
    return faces;
}

int CALLBACK CollectKeptFace(const LOGFONTW* font, const TEXTMETRICW*, DWORD type, LPARAM data) {
    if (type & TRUETYPE_FONTTYPE) {
        auto& kept = *reinterpret_cast<std::vector<core::KeptFace>*>(data);
        const core::KeptFace face{font->lfItalic != 0, static_cast<int>(font->lfWeight)};
        // A face comes once for every script, too.
        if (std::ranges::find(kept, face) == kept.end()) {
            kept.push_back(face);
        }
    }
    return 1;
}

// The faces that GDI keeps under one name, which it does not say when it
// lists the names.
std::vector<core::KeptFace> KeptFacesOf(HDC dc, std::wstring_view name) {
    std::vector<core::KeptFace> kept;
    LOGFONTW filter{};
    filter.lfCharSet = DEFAULT_CHARSET;
    name.copy(filter.lfFaceName, LF_FACESIZE - 1);
    EnumFontFamiliesExW(dc, &filter, CollectKeptFace, reinterpret_cast<LPARAM>(&kept), 0);
    return kept;
}

// The English name, which is what the names of fonts are everywhere else in
// the program, or the first one of a font that has none.
std::wstring NameIn(IDWriteLocalizedStrings* names) {
    UINT32 index = 0;
    BOOL exists = FALSE;
    if (FAILED(names->FindLocaleName(L"en-us", &index, &exists)) || !exists) {
        index = 0;
    }
    UINT32 length = 0;
    names->GetStringLength(index, &length);
    std::wstring name(static_cast<size_t>(length) + 1, L'\0');
    names->GetString(index, name.data(), length + 1);
    name.resize(length);
    return name;
}

// What DirectWrite keeps about one font of the set, or nothing.
std::wstring PropertyOf(IDWriteFontSet* fonts, UINT32 font, DWRITE_FONT_PROPERTY_ID property) {
    BOOL exists = FALSE;
    ComPtr<IDWriteLocalizedStrings> values;
    if (FAILED(fonts->GetPropertyValues(font, property, &exists, &values)) || !exists || !values ||
        values->GetCount() == 0) {
        return {};
    }
    return NameIn(values.Get());
}

int NumberOf(IDWriteFontSet* fonts, UINT32 font, DWRITE_FONT_PROPERTY_ID property) {
    return static_cast<int>(std::wcstol(PropertyOf(fonts, font, property).c_str(), nullptr, 10));
}

// Adds the faces that GDI has listed, as DirectWrite describes them.
//
// The set of fonts answers from what the system keeps about every font. The
// collection of fonts, asked for a font, opens its file first, unless the font
// came with Windows, and forgets it again when there are many: with thousands
// of fonts installed, that took most of a second every time the properties
// opened. See "The list of fonts with thousands of them" in docs/tried.md.
void DescribeFaces(ListedFaces& listed, std::vector<core::FontFace>& faces) {
    ComPtr<IDWriteFactory3> factory;
    ComPtr<IDWriteFontSet> fonts;
    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory3),
                                   reinterpret_cast<IUnknown**>(factory.GetAddressOf()))) ||
        FAILED(factory->GetSystemFontSet(&fonts))) {
        return;
    }
    const UINT32 count = fonts->GetFontCount();
    for (UINT32 font = 0; font < count; ++font) {
        // The name that selects the face, cut where GDI cuts its names.
        std::wstring name =
            PropertyOf(fonts.Get(), font, DWRITE_FONT_PROPERTY_ID_WIN32_FAMILY_NAME);
        if (name.size() >= LF_FACESIZE) {
            name.resize(LF_FACESIZE - 1);
        }
        // The set also has fonts that Windows could fetch and has not. GDI
        // lists none of them.
        const auto known = listed.find(name);
        if (known == listed.end()) {
            continue;
        }
        core::FontFace face;
        face.name = std::move(name);
        face.family = PropertyOf(fonts.Get(), font, DWRITE_FONT_PROPERTY_ID_FAMILY_NAME);
        face.style = PropertyOf(fonts.Get(), font, DWRITE_FONT_PROPERTY_ID_FACE_NAME);
        face.weight = NumberOf(fonts.Get(), font, DWRITE_FONT_PROPERTY_ID_WEIGHT);
        face.stretch = NumberOf(fonts.Get(), font, DWRITE_FONT_PROPERTY_ID_STRETCH);
        face.italic =
            NumberOf(fonts.Get(), font, DWRITE_FONT_PROPERTY_ID_STYLE) != DWRITE_FONT_STYLE_NORMAL;
        if (face.family.empty() || face.style.empty() || face.weight < 1 || face.stretch < 1) {
            continue;  // too little is kept about it: it stays as GDI lists it
        }
        known->second.described = true;
        faces.push_back(std::move(face));
    }
}

// DirectWrite goes by what a font calls its faces, and GDI, which is asked
// for the face by a name and a weight, by the weight in the file. So each
// face gets the weight that GDI keeps it with.
void TakeWeightsOfGdi(HDC dc, std::vector<core::FontFace>& faces) {
    // The faces of a name stand together, and a face that the set has twice,
    // as it has those of Sitka, stays once.
    std::ranges::sort(faces);
    const auto repeated = std::ranges::unique(faces);
    faces.erase(repeated.begin(), repeated.end());
    for (auto first = faces.begin(); first != faces.end();) {
        const auto next = std::find_if(first, faces.end(), [first](const core::FontFace& face) {
            return face.name != first->name;
        });
        core::MatchAskWeights(std::span(first, next), KeptFacesOf(dc, first->name));
        first = next;
    }
}

}  // namespace

std::vector<core::FontFace> ListFontFaces() {
    const HDC dc = GetDC(nullptr);
    ListedFaces listed = ListGdiFaces(dc);
    std::vector<core::FontFace> faces;
    DescribeFaces(listed, faces);
    TakeWeightsOfGdi(dc, faces);
    ReleaseDC(nullptr, dc);
    for (ListedFace& entry : listed | std::views::values) {
        if (!entry.described) {
            faces.push_back(std::move(entry.face));
        }
    }
    return faces;
}

}  // namespace polarpins::win

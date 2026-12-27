// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <dwrite.h>
#include <wrl/client.h>

#include <algorithm>
#include <functional>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/font_families.hpp"
#include "import_table.hpp"
#include "render/gdiplus.hpp"
#include "test_framework.hpp"
#include "win/com_object.hpp"
#include "win/font_faces.hpp"

using namespace polarpins;
using Microsoft::WRL::ComPtr;

namespace {

std::wstring Shown(const core::FontFace& face) {
    return face.name + L" | " + face.family + L" | " + face.style + L" | weight " +
           std::to_wstring(face.weight) + L", width " + std::to_wstring(face.stretch) +
           (face.italic ? L", italic" : L"") + L", asked for with " +
           std::to_wstring(face.askWeight);
}

std::wstring EnglishOf(IDWriteLocalizedStrings* names) {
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

using NamesOfGdi = std::map<std::wstring, core::FontFace, std::less<>>;

int CALLBACK CollectName(const LOGFONTW* font, const TEXTMETRICW*, DWORD type, LPARAM data) {
    if ((type & TRUETYPE_FONTTYPE) && font->lfCharSet != SYMBOL_CHARSET &&
        font->lfFaceName[0] != L'@') {
        core::FontFace face;
        face.name = font->lfFaceName;
        face.family = font->lfFaceName;
        face.style = reinterpret_cast<const ENUMLOGFONTEXW*>(font)->elfStyle;
        face.weight = font->lfWeight;
        face.askWeight = font->lfWeight;
        reinterpret_cast<NamesOfGdi*>(data)->try_emplace(font->lfFaceName, std::move(face));
    }
    return 1;
}

// The faces as every font describes itself when DirectWrite is asked for it:
// what the font is, and by which name and weight GDI would find it. That is
// how the program listed them before. It is exact, and slow with many fonts,
// since DirectWrite opens the file of each font that did not come with
// Windows.
std::vector<core::FontFace> FacesOfEveryFontAskedItself() {
    NamesOfGdi named;
    LOGFONTW filter{};
    filter.lfCharSet = DEFAULT_CHARSET;
    const HDC dc = GetDC(nullptr);
    EnumFontFamiliesExW(dc, &filter, CollectName, reinterpret_cast<LPARAM>(&named), 0);
    ReleaseDC(nullptr, dc);

    std::vector<core::FontFace> faces;
    std::set<std::wstring, std::less<>> described;
    ComPtr<IDWriteFactory> factory;
    ComPtr<IDWriteFontCollection> fonts;
    ComPtr<IDWriteGdiInterop> interop;
    REQUIRE(SUCCEEDED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                          reinterpret_cast<IUnknown**>(factory.GetAddressOf()))));
    REQUIRE(SUCCEEDED(factory->GetSystemFontCollection(&fonts, FALSE)));
    REQUIRE(SUCCEEDED(factory->GetGdiInterop(&interop)));
    for (UINT32 f = 0; f < fonts->GetFontFamilyCount(); ++f) {
        ComPtr<IDWriteFontFamily> family;
        ComPtr<IDWriteLocalizedStrings> familyNames;
        if (FAILED(fonts->GetFontFamily(f, &family)) ||
            FAILED(family->GetFamilyNames(&familyNames))) {
            continue;
        }
        for (UINT32 i = 0; i < family->GetFontCount(); ++i) {
            ComPtr<IDWriteFont> font;
            ComPtr<IDWriteLocalizedStrings> styleNames;
            LOGFONTW selector{};
            BOOL isSystemFont = FALSE;
            // A face that the system would make up, by thickening or by
            // slanting another one, is not a face of the font.
            if (FAILED(family->GetFont(i, &font)) ||
                font->GetSimulations() != DWRITE_FONT_SIMULATIONS_NONE ||
                FAILED(font->GetFaceNames(&styleNames)) ||
                FAILED(interop->ConvertFontToLOGFONT(font.Get(), &selector, &isSystemFont)) ||
                !named.contains(selector.lfFaceName)) {
                continue;
            }
            core::FontFace face;
            face.name = selector.lfFaceName;
            face.family = EnglishOf(familyNames.Get());
            face.style = EnglishOf(styleNames.Get());
            face.weight = static_cast<int>(font->GetWeight());
            face.stretch = static_cast<int>(font->GetStretch());
            face.italic = font->GetStyle() != DWRITE_FONT_STYLE_NORMAL;
            face.askWeight = selector.lfWeight;
            described.insert(face.name);
            faces.push_back(std::move(face));
        }
    }
    // A face that DirectWrite does not know is a design by itself.
    for (const auto& [name, face] : named) {
        if (!described.contains(name)) {
            faces.push_back(face);
        }
    }
    return faces;
}

// The files that DirectWrite opens in this program, for as long as the object
// lives. DirectWrite calls Windows through a table of its own.
std::mutex g_openedGuard;
std::vector<std::wstring> g_opened;
HANDLE(WINAPI* g_createFile)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD,
                             HANDLE) = CreateFileW;

HANDLE WINAPI NotedCreateFile(LPCWSTR name, DWORD access, DWORD share,
                              LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags,
                              HANDLE pattern) {
    if (name) {
        const std::lock_guard lock(g_openedGuard);
        g_opened.emplace_back(name);
    }
    return g_createFile(name, access, share, security, creation, flags, pattern);
}

class OpenedByDirectWrite {
public:
    OpenedByDirectWrite() {
        if (library_) {
            before_ = test::ExchangeImport("CreateFileW", NotedCreateFile, library_);
        }
        if (before_) {
            g_createFile = static_cast<decltype(g_createFile)>(before_);
        }
    }
    ~OpenedByDirectWrite() {
        if (before_) {
            test::ExchangeImport("CreateFileW", before_, library_);
        }
        Forget();
    }
    OpenedByDirectWrite(const OpenedByDirectWrite&) = delete;
    OpenedByDirectWrite& operator=(const OpenedByDirectWrite&) = delete;

    bool watching() const { return before_ != nullptr; }
    // The files of fonts among those opened so far.
    std::vector<std::wstring> FontFiles() const {
        const std::lock_guard lock(g_openedGuard);
        std::vector<std::wstring> fonts;
        for (const std::wstring& file : g_opened) {
            for (const std::wstring_view ending : {L".ttf", L".ttc", L".otf", L".otc"}) {
                if (file.size() >= ending.size() &&
                    CompareStringOrdinal(file.data() + (file.size() - ending.size()),
                                         static_cast<int>(ending.size()), ending.data(),
                                         static_cast<int>(ending.size()), TRUE) == CSTR_EQUAL) {
                    fonts.push_back(file);
                }
            }
        }
        return fonts;
    }
    void Forget() {
        const std::lock_guard lock(g_openedGuard);
        g_opened.clear();
    }

private:
    HMODULE library_ = GetModuleHandleW(L"DWrite.dll");
    void* before_ = nullptr;
};

// Has DirectWrite read a font from its file, past everything that it keeps
// about the installed fonts.
bool ReadAFontFile() {
    wchar_t windows[MAX_PATH]{};
    GetWindowsDirectoryW(windows, MAX_PATH);
    const std::wstring file = std::wstring(windows) + L"\\Fonts\\arial.ttf";
    ComPtr<IDWriteFactory> factory;
    ComPtr<IDWriteFontFile> font;
    BOOL supported = FALSE;
    DWRITE_FONT_FILE_TYPE fileType = DWRITE_FONT_FILE_TYPE_UNKNOWN;
    DWRITE_FONT_FACE_TYPE faceType = DWRITE_FONT_FACE_TYPE_UNKNOWN;
    UINT32 faces = 0;
    return SUCCEEDED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_ISOLATED, __uuidof(IDWriteFactory),
                                         reinterpret_cast<IUnknown**>(factory.GetAddressOf()))) &&
           SUCCEEDED(factory->CreateFontFileReference(file.c_str(), nullptr, &font)) &&
           SUCCEEDED(font->Analyze(&supported, &fileType, &faceType, &faces)) && supported;
}

const core::FontFace* FaceOf(const std::vector<core::FontFace>& faces, const wchar_t* name,
                             int weight) {
    for (const core::FontFace& face : faces) {
        if (face.name == name && face.weight == weight && !face.italic) {
            return &face;
        }
    }
    return nullptr;
}

const core::FontFamily* FamilyNamed(const core::FontCatalog& catalog, const wchar_t* name) {
    for (const core::FontFamily& family : catalog.families()) {
        if (family.name == name) {
            return &family;
        }
    }
    return nullptr;
}

// The names that DirectWrite keeps for a font, with one name in them. DirectWrite may fail to
// say how long the name is, or to give its letters.
class Names final : public win::ComObject<IDWriteLocalizedStrings> {
public:
    Names(std::wstring name, HRESULT length, HRESULT letters)
        : name_(std::move(name)), length_(length), letters_(letters) {}

    STDMETHOD_(UINT32, GetCount)() override { return 1; }
    STDMETHOD(FindLocaleName)(const WCHAR*, UINT32* index, BOOL* exists) override {
        *index = 0;
        *exists = TRUE;
        return S_OK;
    }
    STDMETHOD(GetLocaleNameLength)(UINT32, UINT32*) override { return E_NOTIMPL; }
    STDMETHOD(GetLocaleName)(UINT32, WCHAR*, UINT32) override { return E_NOTIMPL; }
    STDMETHOD(GetStringLength)(UINT32, UINT32* length) override {
        *length = static_cast<UINT32>(name_.size());
        return length_;
    }
    STDMETHOD(GetString)(UINT32, WCHAR* letters, UINT32 size) override {
        if (SUCCEEDED(letters_) && size > name_.size()) {
            name_.copy(letters, name_.size());
            letters[name_.size()] = L'\0';
        }
        return letters_;
    }

private:
    std::wstring name_;
    HRESULT length_;
    HRESULT letters_;
};

}  // namespace

TEST(FontFacesAreListedWithTheirDesignAndWeight) {
    const std::vector<core::FontFace> faces = win::ListFontFaces();
    CHECK(faces.size() > 20);
    for (const core::FontFace& face : faces) {
        CHECK_FOR(!face.name.empty() && face.name.size() < LF_FACESIZE, face.name);
        CHECK_FOR(face.name[0] != L'@', face.name);  // set for vertical text
        CHECK_FOR(!face.family.empty() && !face.style.empty(), face.name);
        CHECK_FOR(face.weight >= 1 && face.weight <= 999, face.name);
        CHECK_FOR(face.stretch >= 1 && face.stretch <= 9, face.name);
    }
    // Fonts that every Windows has. The weights of Segoe UI go by names of
    // their own, and all of them are one design.
    const core::FontFace* regular = FaceOf(faces, L"Segoe UI", 400);
    const core::FontFace* bold = FaceOf(faces, L"Segoe UI", 700);
    const core::FontFace* light = FaceOf(faces, L"Segoe UI Light", 300);
    const core::FontFace* semibold = FaceOf(faces, L"Segoe UI Semibold", 600);
    CHECK(regular && bold && light && semibold);
    if (regular && bold && light && semibold) {
        CHECK(regular->family == L"Segoe UI" && regular->style == L"Regular");
        CHECK(bold->style == L"Bold" && bold->askWeight == 700);
        CHECK(light->family == L"Segoe UI" && light->style == L"Light");
        CHECK(semibold->family == L"Segoe UI" && semibold->style == L"Semibold");
        CHECK(regular->stretch == core::kNormalFontStretch);
    }
    CHECK(FaceOf(faces, L"Tahoma", 400) && FaceOf(faces, L"Tahoma", 700));
    CHECK(FaceOf(faces, core::PhotoFont{}.name.c_str(), 400) != nullptr);
    // Fonts of symbols are not for captions.
    const auto named = [&faces](const wchar_t* name) {
        return std::ranges::any_of(
            faces, [name](const core::FontFace& face) { return face.name == name; });
    };
    CHECK(!named(L"Wingdings") && !named(L"Symbol") && !named(L"Marlett"));
}

// The list is made from what the system keeps about all fonts at once. It has
// to say of each font what the font says when it is asked itself.
TEST(FontFacesAreWhatEveryFontSaysOfItself) {
    std::vector<core::FontFace> listed = win::ListFontFaces();
    std::vector<core::FontFace> asked = FacesOfEveryFontAskedItself();
    std::ranges::sort(listed);
    std::ranges::sort(asked);
    // A font that is installed twice says the same twice.
    const auto repeated = std::ranges::unique(asked);
    asked.erase(repeated.begin(), repeated.end());
    CHECK(std::ranges::adjacent_find(listed) == listed.end());
    CHECK(asked.size() > 20);
    for (const core::FontFace& face : asked) {
        CHECK_FOR(std::ranges::binary_search(listed, face), Shown(face));
    }
    for (const core::FontFace& face : listed) {
        CHECK_FOR(std::ranges::binary_search(asked, face), Shown(face));
    }
}

// With thousands of fonts installed, DirectWrite opened the file of each one
// every time the properties of a photo opened, and that took most of a second.
TEST(ListingTheFontsOpensNoneOfTheirFiles) {
    OpenedByDirectWrite opened;
    REQUIRE(opened.watching());
    // What DirectWrite opens is seen here.
    REQUIRE(ReadAFontFile());
    REQUIRE(!opened.FontFiles().empty());
    opened.Forget();

    CHECK(win::ListFontFaces().size() > 20);
    const std::vector<std::wstring> files = opened.FontFiles();
    const bool noneWasOpened = files.empty();
    CHECK_FOR(noneWasOpened,
              noneWasOpened ? std::wstring()
                            : files.front() + L", the first of " + std::to_wstring(files.size()));
}

// A face is listed as DirectWrite describes it only if DirectWrite keeps its family and its
// style. A name that could not be read used to count as one, made of as many zeros as the name
// has letters.
TEST(FontNameThatDirectWriteDoesNotGiveIsNoName) {
    const auto nameWith = [](HRESULT length, HRESULT letters) {
        ComPtr<Names> names;
        names.Attach(new Names(L"Segoe UI", length, letters));
        return win::FontNameIn(names.Get());
    };
    CHECK(nameWith(S_OK, S_OK) == L"Segoe UI");
    CHECK(nameWith(S_OK, E_FAIL).empty());
    CHECK(nameWith(E_FAIL, S_OK).empty());
}

TEST(FontFacesMakeFamiliesWithoutTheirWeightsAmongThem) {
    const std::vector<core::FontFace> faces = win::ListFontFaces();
    const core::FontCatalog catalog(faces);
    const core::FontFamily* segoe = FamilyNamed(catalog, L"Segoe UI");
    CHECK(segoe != nullptr);
    if (segoe) {
        CHECK(segoe->HasWeightChoice() && segoe->weights.size() >= 5);
        CHECK(segoe->weights[segoe->regular].face == L"Segoe UI");
        CHECK(segoe->weights[segoe->regular].label == L"Regular");
    }
    for (const wchar_t* weight : {L"Segoe UI Light", L"Segoe UI Semilight", L"Segoe UI Semibold",
                                  L"Segoe UI Black", L"Arial Black"}) {
        CHECK_FOR(FamilyNamed(catalog, weight) == nullptr, weight);
    }
    const core::FontFamily* tahoma = FamilyNamed(catalog, L"Tahoma");
    CHECK(tahoma && !tahoma->HasWeightChoice() && tahoma->weights.size() == 2);
    // Every face that was listed can be the font of a photo.
    for (const core::FontFace& face : faces) {
        core::PhotoFont font;
        font.name = face.name;
        CHECK_FOR(catalog.Find(font).has_value(), face.name);
    }
}

TEST(FontWeightsAreFacesThatTheSystemHas) {
    const core::FontCatalog catalog(win::ListFontFaces());
    const HDC dc = CreateCompatibleDC(nullptr);
    for (const core::FontFamily& family : catalog.families()) {
        for (const core::FontWeight& weight : family.weights) {
            // GDI, which draws the lists of the properties window, gives the
            // face itself and not a thickened one of another weight.
            const HFONT font = CreateFontW(-20, 0, 0, 0, weight.askWeight, FALSE, FALSE, FALSE,
                                           DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                                           CLEARTYPE_QUALITY, VARIABLE_PITCH, weight.face.c_str());
            const HGDIOBJ previous = SelectObject(dc, font);
            wchar_t face[LF_FACESIZE]{};
            GetTextFaceW(dc, LF_FACESIZE, face);
            TEXTMETRICW metrics{};
            GetTextMetricsW(dc, &metrics);
            SelectObject(dc, previous);
            DeleteObject(font);
            CHECK_FOR(CompareStringOrdinal(face, -1, weight.face.c_str(), -1, TRUE) == CSTR_EQUAL,
                      weight.face);
            CHECK_FOR(metrics.tmWeight == weight.askWeight, weight.face + L" / " + weight.label);

            // GDI+, which draws the caption, knows the name as a family, and
            // has the bold face where the bold switch stands for a weight.
            const Gdiplus::FontFamily known(weight.face.c_str());
            CHECK_FOR(known.GetLastStatus() == Gdiplus::Ok && known.IsAvailable(), weight.face);
            if (weight.bold) {
                CHECK_FOR(known.IsStyleAvailable(Gdiplus::FontStyleBold), weight.face);
            }
        }
    }
    DeleteDC(dc);
}

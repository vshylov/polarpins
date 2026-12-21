// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <string>
#include <vector>

#include "core/font_families.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

FontFace Face(const wchar_t* family, const wchar_t* style, int weight, const wchar_t* name,
              int stretch = kNormalFontStretch, bool italic = false) {
    FontFace face;
    face.name = name;
    face.family = family;
    face.style = style;
    face.weight = weight;
    face.stretch = stretch;
    face.italic = italic;
    face.askWeight = weight;
    return face;
}

// A cut of what Windows 11 has, in the order in which the system lists it.
std::vector<FontFace> SomeFonts() {
    constexpr int kCondensed = 3;
    return {
        Face(L"Segoe UI", L"Regular", 400, L"Segoe UI"),
        Face(L"Segoe UI", L"Italic", 400, L"Segoe UI", kNormalFontStretch, true),
        Face(L"Segoe UI", L"Bold", 700, L"Segoe UI"),
        Face(L"Segoe UI", L"Bold Italic", 700, L"Segoe UI", kNormalFontStretch, true),
        Face(L"Segoe UI", L"Light", 300, L"Segoe UI Light"),
        Face(L"Segoe UI", L"Semilight", 350, L"Segoe UI Semilight"),
        Face(L"Segoe UI", L"Semibold", 600, L"Segoe UI Semibold"),
        Face(L"Segoe UI", L"Black", 900, L"Segoe UI Black"),
        Face(L"Georgia", L"Regular", 400, L"Georgia"),
        Face(L"Georgia", L"Bold", 700, L"Georgia"),
        Face(L"Sylfaen", L"Regular", 400, L"Sylfaen"),
        Face(L"Arial", L"Regular", 400, L"Arial"),
        Face(L"Arial", L"Bold", 700, L"Arial"),
        Face(L"Arial", L"Black", 900, L"Arial Black"),
        Face(L"Arial", L"Narrow", 400, L"Arial Narrow", kCondensed),
        Face(L"Arial", L"Narrow Bold", 700, L"Arial Narrow", kCondensed),
        Face(L"Franklin Gothic", L"Medium", 500, L"Franklin Gothic Medium"),
        Face(L"Impact", L"Regular", 400, L"Impact", kCondensed),
        Face(L"Bahnschrift", L"Light", 300, L"Bahnschrift Light"),
        Face(L"Bahnschrift", L"Regular", 400, L"Bahnschrift"),
        Face(L"Bahnschrift", L"Bold", 700, L"Bahnschrift"),
        Face(L"Bahnschrift", L"Light Condensed", 300, L"Bahnschrift Light Condensed", kCondensed),
        Face(L"Bahnschrift", L"Condensed", 400, L"Bahnschrift Condensed", kCondensed),
        Face(L"Bahnschrift", L"Bold Condensed", 700, L"Bahnschrift Condensed", kCondensed),
        Face(L"Yu Gothic", L"Light", 300, L"Yu Gothic Light"),
        Face(L"Yu Gothic", L"Regular", 400, L"Yu Gothic"),
        Face(L"Yu Gothic", L"Medium", 500, L"Yu Gothic Medium"),
        Face(L"Yu Gothic", L"Bold", 700, L"Yu Gothic"),
        Face(L"Demi Slab", L"Book", 350, L"Demi Slab Book"),
        Face(L"Demi Slab", L"Demi", 600, L"Demi Slab Demi"),
        Face(L"Demi Slab", L"Extra", 800, L"Demi Slab Extra"),
    };
}

const FontFamily* FamilyNamed(const FontCatalog& catalog, const wchar_t* name) {
    for (const FontFamily& family : catalog.families()) {
        if (family.name == name) {
            return &family;
        }
    }
    return nullptr;
}

std::size_t IndexOf(const FontCatalog& catalog, const wchar_t* name) {
    const FontFamily* family = FamilyNamed(catalog, name);
    return family ? static_cast<std::size_t>(family - catalog.families().data()) : 1000;
}

std::vector<std::wstring> LabelsOf(const FontFamily& family) {
    std::vector<std::wstring> labels;
    for (const FontWeight& weight : family.weights) {
        labels.push_back(weight.label);
    }
    return labels;
}

PhotoFont Font(const wchar_t* name, bool bold = false) {
    PhotoFont font;
    font.name = name;
    font.bold = bold;
    return font;
}

bool Is(const PhotoFont& font, const wchar_t* name, bool bold) {
    return font.name == name && font.bold == bold;
}

}  // namespace

TEST(FontFamiliesListADesignOnceWhateverItsWeights) {
    const std::vector<FontFace> faces = SomeFonts();
    const FontCatalog catalog(faces);
    std::vector<std::wstring> names;
    for (const FontFamily& family : catalog.families()) {
        names.push_back(family.name);
    }
    const std::vector<std::wstring> expected{L"Arial",       L"Arial Narrow",
                                             L"Bahnschrift", L"Bahnschrift Condensed",
                                             L"Demi Slab",   L"Franklin Gothic Medium",
                                             L"Georgia",     L"Impact",
                                             L"Segoe UI",    L"Sylfaen",
                                             L"Yu Gothic"};
    CHECK(names == expected);
}

TEST(FontFamilyHasItsWeightsFromTheLightest) {
    const std::vector<FontFace> faces = SomeFonts();
    const FontCatalog catalog(faces);
    const FontFamily* segoe = FamilyNamed(catalog, L"Segoe UI");
    CHECK(segoe != nullptr);
    if (!segoe) {
        return;
    }
    CHECK((LabelsOf(*segoe) == std::vector<std::wstring>{L"Light", L"Semilight", L"Regular",
                                                         L"Semibold", L"Bold", L"Black"}));
    CHECK(segoe->regular == 2);
    CHECK(segoe->HasWeightChoice());
    // What a photo keeps for each of them: the name of a face, and the bold
    // switch for the heavier face of the two that share a name.
    CHECK((segoe->weights[0] == FontWeight{L"Light", L"Segoe UI Light", false, 300, 300}));
    CHECK((segoe->weights[2] == FontWeight{L"Regular", L"Segoe UI", false, 400, 400}));
    CHECK((segoe->weights[3] == FontWeight{L"Semibold", L"Segoe UI Semibold", false, 600, 600}));
    CHECK((segoe->weights[4] == FontWeight{L"Bold", L"Segoe UI", true, 700, 700}));
    CHECK((segoe->weights[5] == FontWeight{L"Black", L"Segoe UI Black", false, 900, 900}));

    // A face that the system keeps apart from the design by its name alone.
    const FontFamily* arial = FamilyNamed(catalog, L"Arial");
    CHECK(arial && (LabelsOf(*arial) == std::vector<std::wstring>{L"Regular", L"Bold", L"Black"}));
    CHECK(arial && arial->HasWeightChoice());
}

TEST(FontFamilyOfAFaceAndItsBoldOffersNoChoice) {
    const std::vector<FontFace> faces = SomeFonts();
    const FontCatalog catalog(faces);
    const FontFamily* georgia = FamilyNamed(catalog, L"Georgia");
    CHECK(georgia && georgia->weights.size() == 2 && !georgia->HasWeightChoice());
    CHECK(georgia && georgia->weights[1].bold && georgia->weights[1].face == L"Georgia");
    const FontFamily* sylfaen = FamilyNamed(catalog, L"Sylfaen");
    CHECK(sylfaen && sylfaen->weights.size() == 1 && !sylfaen->HasWeightChoice());
    // The only face of a design keeps the name it was always listed under.
    const FontFamily* franklin = FamilyNamed(catalog, L"Franklin Gothic Medium");
    CHECK(franklin && franklin->weights.size() == 1 && franklin->regular == 0);
    CHECK(FamilyNamed(catalog, L"Franklin Gothic") == nullptr);
}

TEST(FontFamiliesOfAnotherWidthStandApart) {
    const std::vector<FontFace> faces = SomeFonts();
    const FontCatalog catalog(faces);
    const FontFamily* wide = FamilyNamed(catalog, L"Bahnschrift");
    CHECK(wide && (LabelsOf(*wide) == std::vector<std::wstring>{L"Light", L"Regular", L"Bold"}));
    // The narrow faces are named after the regular one of them.
    const FontFamily* narrow = FamilyNamed(catalog, L"Bahnschrift Condensed");
    CHECK(narrow && narrow->HasWeightChoice() && narrow->regular == 1);
    CHECK(narrow &&
          (LabelsOf(*narrow) ==
           std::vector<std::wstring>{L"Light Condensed", L"Condensed", L"Bold Condensed"}));
    CHECK(narrow && narrow->weights[2].bold && narrow->weights[2].face == L"Bahnschrift Condensed");
    const FontFamily* arialNarrow = FamilyNamed(catalog, L"Arial Narrow");
    CHECK(arialNarrow && arialNarrow->weights.size() == 2 && !arialNarrow->HasWeightChoice());
    const FontFamily* impact = FamilyNamed(catalog, L"Impact");
    CHECK(impact && impact->weights.size() == 1);
}

TEST(FontFamilyTakesForPlainTextTheWeightNearestToRegular) {
    const std::vector<FontFace> faces = SomeFonts();
    const FontCatalog catalog(faces);
    // 350 is nearer to regular than 600.
    const FontFamily* slab = FamilyNamed(catalog, L"Demi Slab");
    CHECK(slab && slab->regular == 0 && slab->HasWeightChoice());
    // Of two equally near, the heavier.
    const std::vector<FontFace> pair{Face(L"Pair", L"Light", 300, L"Pair Light"),
                                     Face(L"Pair", L"Medium", 500, L"Pair Medium")};
    const FontCatalog pairs(pair);
    CHECK(pairs.families().size() == 1 && pairs.families()[0].regular == 1);
    CHECK(pairs.families()[0].name == L"Pair");
}

TEST(FontFamiliesLeaveOutItalicsAndRepeats) {
    std::vector<FontFace> faces = SomeFonts();
    // A font installed twice, as Cascadia Code is on many machines.
    faces.push_back(Face(L"Georgia", L"Regular", 400, L"Georgia"));
    faces.push_back(Face(L"Georgia", L"Bold", 700, L"georgia"));
    // A design with no upright face keeps what it has.
    faces.push_back(Face(L"Corsiva", L"Italic", 400, L"Corsiva", kNormalFontStretch, true));
    // The upright face is the one listed, wherever it comes.
    faces.push_back(Face(L"Tilt", L"Bold Italic", 700, L"Tilt", kNormalFontStretch, true));
    faces.push_back(Face(L"Tilt", L"Italic", 400, L"Tilt", kNormalFontStretch, true));
    faces.push_back(Face(L"Tilt", L"Bold", 700, L"Tilt"));
    faces.push_back(Face(L"Tilt", L"Regular", 400, L"Tilt"));
    // A weight that comes in italic alone, under a name of its own, is a
    // weight like the others.
    faces.push_back(Face(L"Tilt", L"Light Italic", 300, L"Tilt Light", kNormalFontStretch, true));
    // Nothing can select a face without a name.
    faces.push_back(Face(L"Nameless", L"Regular", 400, L""));
    // Without a family a face is a design by itself.
    faces.push_back(Face(L"", L"Regular", 400, L"Lonely"));
    const FontCatalog catalog(faces);
    CHECK(catalog.families().size() == 14);
    const FontFamily* georgia = FamilyNamed(catalog, L"Georgia");
    CHECK(georgia && georgia->weights.size() == 2);
    const FontFamily* segoe = FamilyNamed(catalog, L"Segoe UI");
    CHECK(segoe && segoe->weights.size() == 6);
    const FontFamily* corsiva = FamilyNamed(catalog, L"Corsiva");
    CHECK(corsiva && corsiva->weights.size() == 1 && corsiva->weights[0].label == L"Italic");
    const FontFamily* tilt = FamilyNamed(catalog, L"Tilt");
    CHECK(tilt &&
          (LabelsOf(*tilt) == std::vector<std::wstring>{L"Light Italic", L"Regular", L"Bold"}));
    CHECK(tilt && tilt->weights[0].face == L"Tilt Light" && tilt->weights[2].bold);
    CHECK(FamilyNamed(catalog, L"Lonely") != nullptr);
    CHECK(FamilyNamed(catalog, L"Nameless") == nullptr && FamilyNamed(catalog, L"") == nullptr);

    const FontCatalog nothing;
    CHECK(nothing.families().empty());
    CHECK(!nothing.Find(Font(L"Georgia")));
}

TEST(FontFamilyWithTwoFacesOfOneWeightIsNoChoiceOfWeights) {
    // Faces for small and for large sizes under one design.
    const std::vector<FontFace> faces{
        Face(L"Sitka", L"Text", 400, L"Sitka Text"),
        Face(L"Sitka", L"Text Bold", 700, L"Sitka Text"),
        Face(L"Sitka", L"Banner", 400, L"Sitka Banner"),
        Face(L"Sitka", L"Banner Bold", 700, L"Sitka Banner"),
        Face(L"Sitka", L"Banner Semibold", 600, L"Sitka Banner Semibold"),
    };
    const FontCatalog catalog(faces);
    std::vector<std::wstring> names;
    for (const FontFamily& family : catalog.families()) {
        names.push_back(family.name);
        CHECK(!family.HasWeightChoice());
    }
    CHECK((names ==
           std::vector<std::wstring>{L"Sitka Banner", L"Sitka Banner Semibold", L"Sitka Text"}));
    const FontFamily* text = FamilyNamed(catalog, L"Sitka Text");
    CHECK(text && text->weights.size() == 2 && text->weights[1].bold);

    // So are an upright face and an italic one that goes by a name of its
    // own: no name that was listed before is lost.
    const std::vector<FontFace> apart{
        Face(L"Odd", L"Regular", 400, L"Odd"),
        Face(L"Odd", L"Bold", 700, L"Odd"),
        Face(L"Odd", L"Italic", 400, L"Odd Italic", kNormalFontStretch, true),
        Face(L"Odd", L"Light", 300, L"Odd Light"),
    };
    const FontCatalog odd(apart);
    CHECK(odd.families().size() == 3);
    for (const wchar_t* name : {L"Odd", L"Odd Italic", L"Odd Light"}) {
        CHECK_FOR(FamilyNamed(odd, name) != nullptr, name);
        CHECK_FOR(odd.Find(Font(name)).has_value(), name);
    }
}

TEST(FontOfAPhotoIsFoundByTheNameOfItsFace) {
    const std::vector<FontFace> faces = SomeFonts();
    const FontCatalog catalog(faces);
    const std::size_t segoe = IndexOf(catalog, L"Segoe UI");
    CHECK((catalog.Find(Font(L"Segoe UI")) == FontPlace{segoe, 2}));
    CHECK((catalog.Find(Font(L"Segoe UI", true)) == FontPlace{segoe, 4}));
    CHECK((catalog.Find(Font(L"Segoe UI Light")) == FontPlace{segoe, 0}));
    CHECK((catalog.Find(Font(L"segoe ui BLACK")) == FontPlace{segoe, 5}));
    CHECK((catalog.Find(Font(L"Arial Black")) == FontPlace{IndexOf(catalog, L"Arial"), 2}));
    CHECK((catalog.Find(Font(L"Bahnschrift Condensed", true)) ==
           FontPlace{IndexOf(catalog, L"Bahnschrift Condensed"), 2}));
    // A bold that the system makes by thickening a face is at that face.
    CHECK((catalog.Find(Font(L"Segoe UI Light", true)) == FontPlace{segoe, 0}));
    CHECK((catalog.Find(Font(L"Sylfaen", true)) == FontPlace{IndexOf(catalog, L"Sylfaen"), 0}));
    CHECK(!catalog.Find(Font(L"Segoe")));
    CHECK(!catalog.Find(Font(L"")));
    CHECK(!catalog.Find(Font(L"Not Installed", true)));
}

TEST(FontIsBoldWhenHeavierThanThePlainTextOfItsFamily) {
    const std::vector<FontFace> faces = SomeFonts();
    const FontCatalog catalog(faces);
    CHECK(!catalog.IsBold(Font(L"Segoe UI")));
    CHECK(!catalog.IsBold(Font(L"Segoe UI Light")));
    CHECK(catalog.IsBold(Font(L"Segoe UI Semibold")));
    CHECK(catalog.IsBold(Font(L"Segoe UI", true)));
    CHECK(catalog.IsBold(Font(L"Arial Black")));
    CHECK(catalog.IsBold(Font(L"Yu Gothic Medium")));
    // The only face of a design is its plain text, however heavy.
    CHECK(!catalog.IsBold(Font(L"Franklin Gothic Medium")));
    CHECK(catalog.IsBold(Font(L"Franklin Gothic Medium", true)));
    CHECK(catalog.IsBold(Font(L"Segoe UI Light", true)));
    CHECK(!catalog.IsBold(Font(L"Not Installed")));
    CHECK(catalog.IsBold(Font(L"Not Installed", true)));
}

TEST(FontWeightIsSetAsTheFaceThatStandsForIt) {
    const std::vector<FontFace> faces = SomeFonts();
    const FontCatalog catalog(faces);
    const std::size_t segoe = IndexOf(catalog, L"Segoe UI");
    PhotoFont font = Font(L"Segoe UI");
    font.italic = true;
    font.size = 17;
    catalog.SetWeight(font, segoe, 0);
    CHECK(Is(font, L"Segoe UI Light", false));
    catalog.SetWeight(font, segoe, 4);
    CHECK(Is(font, L"Segoe UI", true));
    catalog.SetWeight(font, segoe, 5);
    CHECK(Is(font, L"Segoe UI Black", false));
    // Every weight is found again where it was set.
    for (std::size_t family = 0; family < catalog.families().size(); ++family) {
        for (std::size_t weight = 0; weight < catalog.families()[family].weights.size(); ++weight) {
            catalog.SetWeight(font, family, weight);
            CHECK_FOR((catalog.Find(font) == FontPlace{family, weight}), font.name);
        }
    }
    // The rest of the font is left alone, and so is all of it by a weight
    // that is not there.
    CHECK(font.italic && font.size == 17);
    const PhotoFont before = font;
    catalog.SetWeight(font, segoe, 6);
    catalog.SetWeight(font, catalog.families().size(), 0);
    CHECK(Is(font, before.name.c_str(), before.bold));
}

TEST(FontBoldSwitchGoesToTheBoldFaceAndBackToPlainText) {
    const std::vector<FontFace> faces = SomeFonts();
    const FontCatalog catalog(faces);
    const auto switched = [&catalog](PhotoFont font, bool bold) {
        catalog.SetBold(font, bold);
        return font;
    };
    CHECK(Is(switched(Font(L"Georgia"), true), L"Georgia", true));
    CHECK(Is(switched(Font(L"Georgia", true), false), L"Georgia", false));
    CHECK(Is(switched(Font(L"Segoe UI"), true), L"Segoe UI", true));
    CHECK(Is(switched(Font(L"Segoe UI Light"), true), L"Segoe UI", true));
    // What is bold already stays as it is.
    CHECK(Is(switched(Font(L"Segoe UI Semibold"), true), L"Segoe UI Semibold", false));
    CHECK(Is(switched(Font(L"Arial Black"), true), L"Arial Black", false));
    CHECK(Is(switched(Font(L"Segoe UI Semibold"), false), L"Segoe UI", false));
    CHECK(Is(switched(Font(L"Arial Black"), false), L"Arial", false));
    CHECK(Is(switched(Font(L"Segoe UI", true), false), L"Segoe UI", false));
    // What is not bold stays as it is, too.
    CHECK(Is(switched(Font(L"Segoe UI Light"), false), L"Segoe UI Light", false));
    // Without a face at 700 the nearest heavier one stands for bold: 600 of
    // 600 and 800.
    CHECK(Is(switched(Font(L"Demi Slab Book"), true), L"Demi Slab Demi", false));
    CHECK(Is(switched(Font(L"Demi Slab Extra"), false), L"Demi Slab Book", false));
    // A family with nothing heavier has the system thicken its face.
    CHECK(Is(switched(Font(L"Sylfaen"), true), L"Sylfaen", true));
    CHECK(Is(switched(Font(L"Sylfaen", true), false), L"Sylfaen", false));
    CHECK(Is(switched(Font(L"Franklin Gothic Medium"), true), L"Franklin Gothic Medium", true));
    // A thickened light face goes back to itself, not to the regular one.
    CHECK(Is(switched(Font(L"Segoe UI Light", true), false), L"Segoe UI Light", false));
    CHECK(Is(switched(Font(L"Segoe UI Light", true), true), L"Segoe UI Light", true));
    // A font that is not installed keeps its name.
    CHECK(Is(switched(Font(L"Not Installed"), true), L"Not Installed", true));
    CHECK(Is(switched(Font(L"Not Installed", true), false), L"Not Installed", false));
}

TEST(FontFamilyIsChangedKeepingTheWeight) {
    const std::vector<FontFace> faces = SomeFonts();
    const FontCatalog catalog(faces);
    const auto moved = [&catalog](PhotoFont font, const wchar_t* family) {
        catalog.SetFamily(font, IndexOf(catalog, family));
        return font;
    };
    CHECK(Is(moved(Font(L"Georgia"), L"Segoe UI"), L"Segoe UI", false));
    CHECK(Is(moved(Font(L"Georgia", true), L"Segoe UI"), L"Segoe UI", true));
    // The same weight where the family has it.
    CHECK(Is(moved(Font(L"Segoe UI Light"), L"Yu Gothic"), L"Yu Gothic Light", false));
    CHECK(Is(moved(Font(L"Arial Black"), L"Segoe UI"), L"Segoe UI Black", false));
    CHECK(Is(moved(Font(L"Bahnschrift", true), L"Bahnschrift Condensed"), L"Bahnschrift Condensed",
             true));
    // Otherwise bold stays bold and anything else becomes plain text.
    CHECK(Is(moved(Font(L"Segoe UI Light"), L"Georgia"), L"Georgia", false));
    CHECK(Is(moved(Font(L"Segoe UI Semilight"), L"Yu Gothic"), L"Yu Gothic", false));
    CHECK(Is(moved(Font(L"Segoe UI Semibold"), L"Georgia"), L"Georgia", true));
    CHECK(Is(moved(Font(L"Segoe UI Black"), L"Yu Gothic"), L"Yu Gothic", true));
    CHECK(Is(moved(Font(L"Yu Gothic Medium"), L"Demi Slab"), L"Demi Slab Demi", false));
    CHECK(Is(moved(Font(L"Georgia", true), L"Sylfaen"), L"Sylfaen", true));
    CHECK(Is(moved(Font(L"Segoe UI Black"), L"Sylfaen"), L"Sylfaen", true));
    // A bold made by thickening is bold in the new family, not its weight.
    CHECK(Is(moved(Font(L"Sylfaen", true), L"Georgia"), L"Georgia", true));
    CHECK(Is(moved(Font(L"Segoe UI Light", true), L"Yu Gothic"), L"Yu Gothic", true));
    CHECK(Is(moved(Font(L"Not Installed", true), L"Arial"), L"Arial", true));
    CHECK(Is(moved(Font(L"Not Installed"), L"Arial"), L"Arial", false));
    // No such family: nothing changes.
    CHECK(Is(moved(Font(L"Georgia", true), L"Nowhere"), L"Georgia", true));
}

TEST(FontsOfSeveralPhotosShowWhatTheyShare) {
    const std::vector<FontFace> faces = SomeFonts();
    const FontCatalog catalog(faces);
    const std::size_t segoe = IndexOf(catalog, L"Segoe UI");

    const std::vector<PhotoFont> one{Font(L"Segoe UI Semibold")};
    FontSummary summary = catalog.Summarize(one);
    CHECK(summary.sameFamily && summary.family == segoe && summary.weight == 3u);
    CHECK(summary.anyBold);

    // One family in two weights.
    const std::vector<PhotoFont> weights{Font(L"Segoe UI Light"), Font(L"segoe ui"),
                                         Font(L"Segoe UI Light")};
    summary = catalog.Summarize(weights);
    CHECK(summary.sameFamily && summary.family == segoe && !summary.weight);
    CHECK(!summary.anyBold);

    const std::vector<PhotoFont> same{Font(L"Segoe UI", true), Font(L"Segoe UI", true)};
    summary = catalog.Summarize(same);
    CHECK(summary.sameFamily && summary.family == segoe && summary.weight == 4u && summary.anyBold);

    const std::vector<PhotoFont> families{Font(L"Segoe UI"), Font(L"Georgia", true)};
    summary = catalog.Summarize(families);
    CHECK(!summary.sameFamily && !summary.family && !summary.weight && summary.anyBold);

    // Fonts that are not installed are the same by their names.
    const std::vector<PhotoFont> unknown{Font(L"Not Installed"), Font(L"NOT installed")};
    summary = catalog.Summarize(unknown);
    CHECK(summary.sameFamily && !summary.family && !summary.weight && !summary.anyBold);
    const std::vector<PhotoFont> strangers{Font(L"Not Installed"), Font(L"Nor This", true)};
    summary = catalog.Summarize(strangers);
    CHECK(!summary.sameFamily && summary.anyBold);
    const std::vector<PhotoFont> mixed{Font(L"Not Installed"), Font(L"Georgia")};
    CHECK(!catalog.Summarize(mixed).sameFamily);
    const std::vector<PhotoFont> mixedBack{Font(L"Georgia"), Font(L"Not Installed")};
    CHECK(!catalog.Summarize(mixedBack).sameFamily);

    const FontSummary none = catalog.Summarize({});
    CHECK(!none.family && !none.weight && !none.anyBold);
}

TEST(FaceAsksForTheWeightThatItsFileGives) {
    // The light face of Candara: light by its name, and regular by its file.
    std::vector<FontFace> light{
        Face(L"Candara", L"Light", 300, L"Candara Light"),
        Face(L"Candara", L"Light Italic", 300, L"Candara Light", kNormalFontStretch, true)};
    const std::vector<KeptFace> kept{{false, 400}, {true, 400}};
    MatchAskWeights(light, kept);
    CHECK(light[0].askWeight == 400 && light[1].askWeight == 400);
    // What the face is stays what it was.
    CHECK(light[0].weight == 300 && light[1].weight == 300);
}

TEST(LighterFaceOfANameAsksForTheLighterWeight) {
    // In the order of their styles, as a sorted list has them.
    std::vector<FontFace> faces{
        Face(L"Pair", L"Bold", 650, L"Pair"),
        Face(L"Pair", L"Bold Italic", 700, L"Pair", kNormalFontStretch, true),
        Face(L"Pair", L"Italic", 400, L"Pair", kNormalFontStretch, true),
        Face(L"Pair", L"Regular", 350, L"Pair")};
    // The system lists the heavier first, and the upright ones apart from the
    // italic ones.
    const std::vector<KeptFace> kept{{false, 700}, {true, 800}, {false, 400}, {true, 500}};
    MatchAskWeights(faces, kept);
    CHECK(faces[0].askWeight == 700 && faces[3].askWeight == 400);
    CHECK(faces[1].askWeight == 800 && faces[2].askWeight == 500);

    // A face that is there twice asks for the same twice.
    std::vector<FontFace> twice{Face(L"Twin", L"Regular", 400, L"Twin"),
                                Face(L"Twin", L"Regular", 400, L"Twin")};
    const std::vector<KeptFace> one{{false, 500}};
    MatchAskWeights(twice, one);
    CHECK(twice[0].askWeight == 500 && twice[1].askWeight == 500);
}

TEST(FacesThatTheSystemCountsOtherwiseAskForTheirOwnWeight) {
    // Three weights under a name that the system keeps two faces for.
    std::vector<FontFace> faces{Face(L"Trio", L"Light", 300, L"Trio"),
                                Face(L"Trio", L"Regular", 400, L"Trio"),
                                Face(L"Trio", L"Bold", 700, L"Trio"),
                                Face(L"Trio", L"Italic", 400, L"Trio", kNormalFontStretch, true)};
    for (FontFace& face : faces) {
        face.askWeight = 1;  // not yet known
    }
    const std::vector<KeptFace> kept{{false, 450}, {false, 750}, {true, 450}};
    MatchAskWeights(faces, kept);
    CHECK(faces[0].askWeight == 300 && faces[1].askWeight == 400 && faces[2].askWeight == 700);
    // The italic ones count alike, so they are matched all the same.
    CHECK(faces[3].askWeight == 450);

    // A name that the system does not keep at all.
    std::vector<FontFace> alone{Face(L"Alone", L"Black", 900, L"Alone Black")};
    alone[0].askWeight = 1;
    MatchAskWeights(alone, {});
    CHECK(alone[0].askWeight == 900);
}

TEST(FontFacesAreInTheOrderOfTheirNames) {
    std::vector<FontFace> faces{
        Face(L"B", L"Regular", 400, L"Beta"), Face(L"A", L"Bold", 700, L"Alpha"),
        Face(L"Z", L"Regular", 400, L"Alpha"), Face(L"A", L"Bold", 700, L"Alpha")};
    std::ranges::sort(faces);
    CHECK(faces[0].name == L"Alpha" && faces[1].name == L"Alpha" && faces[2].name == L"Alpha");
    CHECK(faces[3].name == L"Beta");
    // The same face twice is one after the other, and equal.
    CHECK(faces[0] == faces[1] && faces[1] != faces[2]);

    // Of two faces that differ in nothing else, the upright one comes first,
    // and then the one that asks for the lighter weight.
    FontFace upright = Face(L"A", L"Regular", 400, L"Alpha");
    FontFace italic = Face(L"A", L"Regular", 400, L"Alpha", kNormalFontStretch, true);
    italic.askWeight = 300;
    CHECK(upright < italic && !(italic < upright) && upright != italic);
    FontFace heavier = upright;
    heavier.askWeight = 700;
    CHECK(upright < heavier && heavier > upright && heavier < italic);
    // What comes earlier among the members decides before that.
    FontFace wider = upright;
    wider.stretch = kNormalFontStretch + 1;
    CHECK(italic < wider && heavier < wider);
}

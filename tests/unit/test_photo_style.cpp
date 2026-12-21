// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <vector>

#include "core/photo_style.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

TEST(ResetStyleKeepsCaptionAndTexture) {
    PhotoStyle style;
    style.text = L"Mona Lisa";
    style.texturedBackground = false;
    style.frameWidth = 2;
    style.shadowWidth = 1;
    style.font.name = L"Arial";
    style.font.bold = true;
    style.textAlign = TextAlign::Right;
    style.background = {255, 1, 2, 3};

    const PhotoStyle defaults;
    ResetStyleKeepingText(style, defaults);

    CHECK(style.text == L"Mona Lisa");
    CHECK(!style.texturedBackground);
    CHECK(style.frameWidth == defaults.frameWidth);
    CHECK(style.shadowWidth == defaults.shadowWidth);
    CHECK(style.font.name == defaults.font.name);
    CHECK(!style.font.bold);
    CHECK(style.textAlign == TextAlign::Center);
    CHECK(style.background == defaults.background);
}

// The default look can be one that the user has set. A caption or a texture
// that came with it is not the photo's.
TEST(ResetStyleGivesTheLookItIsHanded) {
    PhotoStyle defaults;
    defaults.text = L"Not a caption";
    defaults.texturedBackground = false;
    defaults.frameWidth = 9;
    defaults.shadowWidth = 3;
    defaults.background = {255, 250, 240, 200};
    defaults.shadow = {255, 40, 20, 0};
    defaults.textColor = {255, 90, 60, 30};
    defaults.textAlign = TextAlign::Left;
    defaults.font = {L"Georgia", 17, true, true, true, true};

    PhotoStyle style;
    style.text = L"Mona Lisa";
    ResetStyleKeepingText(style, defaults);

    PhotoStyle expected = defaults;
    expected.text = L"Mona Lisa";
    expected.texturedBackground = true;
    CHECK(style == expected);
    // Once more changes nothing.
    ResetStyleKeepingText(style, defaults);
    CHECK(style == expected);
}

TEST(LookWithoutCaptionDiffersInTheCaptionAlone) {
    PhotoStyle style;
    style.text = L"Mona Lisa";
    style.frameWidth = 2;
    style.font.italic = true;
    style.texturedBackground = false;
    PhotoStyle expected = style;
    expected.text.clear();
    CHECK(WithoutCaption(style) == expected);
    CHECK(WithoutCaption(expected) == expected);
}

TEST(SummaryOfOnePhotoIsUniform) {
    PhotoStyle style;
    style.text = L"A";
    style.font.italic = true;
    const StyleSummary summary = SummarizeStyles(std::span(&style, 1), style);
    CHECK(summary.sameText);
    CHECK(summary.sameAlign);
    CHECK(summary.sameFont);
    CHECK(summary.anyItalic);
    CHECK(!summary.anyBold);
    CHECK(summary.text == L"A");
}

TEST(SummaryReportsDifferencesAndAnyFlags) {
    std::vector<PhotoStyle> styles(2);
    styles[0].text = L"A";
    styles[1].text = L"B";
    styles[1].textAlign = TextAlign::Left;
    styles[1].font.name = L"Arial";
    styles[1].font.bold = true;
    styles[1].font.underline = true;
    styles[1].frameWidth = 9;

    const StyleSummary summary = SummarizeStyles(styles, styles[0]);
    CHECK(!summary.sameText);
    CHECK(!summary.sameAlign);
    CHECK(!summary.sameFont);
    CHECK(summary.anyBold);
    CHECK(summary.anyUnderline);
    CHECK(!summary.anyItalic);
    CHECK(summary.frameWidth == styles[0].frameWidth);  // the lead photo's value
}

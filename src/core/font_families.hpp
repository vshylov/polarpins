// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <compare>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "core/photo.hpp"

namespace polarpins::core {

inline constexpr int kRegularFontWeight = 400;
inline constexpr int kBoldFontWeight = 700;
inline constexpr int kNormalFontStretch = 5;

// One face of an installed font, as the system describes it. A photo names its
// font the way the profile always did: by the name of a face and whether it is
// bold. Under one such name the system keeps a face and, at most, its bold
// one, so the six weights of Segoe UI go by four names, "Segoe UI Light" and
// "Segoe UI Black" among them.
struct FontFace {
    std::wstring name;                 // what selects the face: "Segoe UI Light"
    std::wstring family;               // what the weights of one design share: "Segoe UI"
    std::wstring style;                // what the font calls the face: "Light"
    int weight = kRegularFontWeight;   // 1 to 999
    int stretch = kNormalFontStretch;  // 1 to 9, how wide the design is
    bool italic = false;
    int askWeight = kRegularFontWeight;  // the weight to ask for under the name

    // By the name first, so that sorted faces have those of a name together,
    // then by the other members in their order, the upright face before the
    // italic one.
    std::strong_ordering operator<=>(const FontFace& other) const;
    bool operator==(const FontFace&) const = default;
};

// A face as the system keeps it under a name: upright or italic, and with the
// weight that its file gives.
struct KeptFace {
    bool italic = false;
    int weight = kRegularFontWeight;

    bool operator==(const KeptFace&) const = default;
};

// Gives the faces of one name the weight to ask for under it. What describes
// a face may call it lighter or heavier than its file does, going by what the
// font calls it, as with a "Light" whose file says regular. The system picks
// the face by the weight of the file. So the upright faces take the weights
// kept under the name, the lightest that of the lightest and so on, and the
// italic ones do the same among themselves. Where the two do not count alike,
// a face asks for its own weight.
void MatchAskWeights(std::span<FontFace> ofOneName, std::span<const KeptFace> kept);

// One weight of a family, and what a photo keeps to have it.
struct FontWeight {
    std::wstring label;  // "Light"
    std::wstring face;   // PhotoFont::name
    bool bold = false;   // PhotoFont::bold
    int weight = kRegularFontWeight;
    int askWeight = kRegularFontWeight;

    bool operator==(const FontWeight&) const = default;
};

// The weights of one design, the lightest first.
struct FontFamily {
    std::wstring name;
    std::vector<FontWeight> weights;
    std::size_t regular = 0;  // the weight of plain text

    // False for a family of one face, or of a face and its bold one: there the
    // bold switch says all there is to say.
    bool HasWeightChoice() const;
};

struct FontPlace {
    std::size_t family = 0;
    std::size_t weight = 0;

    bool operator==(const FontPlace&) const = default;
};

// What the fonts of several photos have in common.
struct FontSummary {
    // All of one family, or all under one name that the system does not know.
    bool sameFamily = true;
    std::optional<std::size_t> family;  // the family they share
    std::optional<std::size_t> weight;  // the weight they share within it
    bool anyBold = false;
};

// The installed fonts as families, so that a list of fonts shows "Segoe UI"
// once and its weights are a choice of their own. Faces that differ in width
// make families of their own, each named after its regular face, as
// "Bahnschrift Condensed".
class FontCatalog {
public:
    FontCatalog() = default;
    explicit FontCatalog(std::span<const FontFace> faces);

    // In the order of their names.
    const std::vector<FontFamily>& families() const { return families_; }

    // Where the font of a photo is. A bold switch that no face stands for, as
    // on a font thickened by the system, gives the place of its face.
    std::optional<FontPlace> Find(const PhotoFont& font) const;

    // Heavier than the plain text of its family, or thickened by the system.
    bool IsBold(const PhotoFont& font) const;

    void SetWeight(PhotoFont& font, std::size_t family, std::size_t weight) const;

    // What the bold switch does: the bold face of the family, or the nearest
    // to it among those heavier than plain text, and back to plain text. A
    // family with none such has the system thicken its face.
    void SetBold(PhotoFont& font, bool bold) const;

    // Another family in the same weight, if it has that weight, and otherwise
    // bold or plain as the font was.
    void SetFamily(PhotoFont& font, std::size_t family) const;

    FontSummary Summarize(std::span<const PhotoFont> fonts) const;

private:
    struct NamedPlace {
        std::wstring key;
        FontPlace place;
    };

    const FontWeight& At(FontPlace place) const {
        return families_[place.family].weights[place.weight];
    }

    std::vector<FontFamily> families_;
    std::vector<NamedPlace> places_;  // by the key
};

}  // namespace polarpins::core

// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/font_families.hpp"

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <iterator>
#include <map>
#include <ranges>
#include <set>
#include <string_view>
#include <tuple>
#include <utility>

namespace polarpins::core {
namespace {

// The places that keep the name of a font do not agree on its case.
std::wstring Folded(std::wstring_view text) {
    std::wstring folded(text);
    for (wchar_t& letter : folded) {
        if (letter >= L'A' && letter <= L'Z') {
            letter = static_cast<wchar_t>(letter - L'A' + L'a');
        }
    }
    return folded;
}

int Apart(int weight, int from) {
    return std::abs(weight - from);
}

int WeightOfPlainText(const FontFamily& family) {
    return family.weights[family.regular].weight;
}

// The weight that stands for bold: the nearest to it among those heavier than
// plain text, and of two equally near the lighter.
std::optional<std::size_t> BoldWeightOf(const FontFamily& family) {
    std::optional<std::size_t> best;
    for (std::size_t i = 0; i < family.weights.size(); ++i) {
        const int weight = family.weights[i].weight;
        if (weight > WeightOfPlainText(family) &&
            (!best || Apart(weight, kBoldFontWeight) <
                          Apart(family.weights[*best].weight, kBoldFontWeight))) {
            best = i;
        }
    }
    return best;
}

std::optional<std::size_t> WeightIn(const FontFamily& family, int weight) {
    for (std::size_t i = 0; i < family.weights.size(); ++i) {
        if (family.weights[i].weight == weight) {
            return i;
        }
    }
    return std::nullopt;
}

// A family of the faces given, the lightest first.
FontFamily MakeFamily(const std::vector<const FontFace*>& faces) {
    FontFamily family;
    for (const FontFace* face : faces) {
        FontWeight weight;
        weight.label = face->style;
        weight.face = face->name;
        weight.weight = face->weight;
        weight.askWeight = face->askWeight;
        // Under a name that a lighter face has, a face is the bold one.
        weight.bold = std::ranges::any_of(family.weights, [&](const FontWeight& lighter) {
            return Folded(lighter.face) == Folded(face->name);
        });
        family.weights.push_back(std::move(weight));
    }
    // Plain text is the weight nearest to regular, of two equally near the heavier.
    for (std::size_t i = 0; i < family.weights.size(); ++i) {
        if (Apart(family.weights[i].weight, kRegularFontWeight) <=
            Apart(WeightOfPlainText(family), kRegularFontWeight)) {
            family.regular = i;
        }
    }
    // A choice of weights goes by the name of the design. Any other family
    // keeps the name of its face, which is how it was always listed.
    const FontFace& plain = *faces[family.regular];
    family.name =
        family.HasWeightChoice() && plain.stretch == kNormalFontStretch && !plain.family.empty()
            ? plain.family
            : plain.name;
    return family;
}

}  // namespace

std::strong_ordering FontFace::operator<=>(const FontFace& other) const {
    const auto order = std::tie(name, family, style, weight, stretch) <=>
                       std::tie(other.name, other.family, other.style, other.weight, other.stretch);
    if (order != 0) {
        return order;
    }
    if (italic != other.italic) {
        return italic ? std::strong_ordering::greater : std::strong_ordering::less;
    }
    return askWeight <=> other.askWeight;
}

void MatchAskWeights(std::span<FontFace> ofOneName, std::span<const KeptFace> kept) {
    for (const bool italic : {false, true}) {
        // The weights of the faces that stand this way, the lightest first.
        std::set<int> described;
        std::set<int> asked;
        for (const FontFace& face : ofOneName) {
            if (face.italic == italic) {
                described.insert(face.weight);
            }
        }
        for (const KeptFace& face : kept) {
            if (face.italic == italic) {
                asked.insert(face.weight);
            }
        }
        const bool alike = described.size() == asked.size();
        for (FontFace& face : ofOneName) {
            if (face.italic != italic) {
                continue;
            }
            const auto place = std::distance(described.begin(), described.find(face.weight));
            face.askWeight = alike ? *std::next(asked.begin(), place) : face.weight;
        }
    }
}

bool FontFamily::HasWeightChoice() const {
    return std::ranges::any_of(weights, [this](const FontWeight& weight) {
        return Folded(weight.face) != Folded(weights.front().face);
    });
}

FontCatalog::FontCatalog(std::span<const FontFace> faces) {
    std::map<std::pair<std::wstring, int>, std::vector<const FontFace*>> designs;
    for (const FontFace& face : faces) {
        if (!face.name.empty()) {
            const std::wstring& family = face.family.empty() ? face.name : face.family;
            designs[{Folded(family), face.stretch}].push_back(&face);
        }
    }
    for (std::vector<const FontFace*>& members : designs | std::views::values) {
        const auto key = [](const FontFace* face) {
            return std::pair(face->weight, Folded(face->name));
        };
        std::ranges::stable_sort(members, [&](const FontFace* a, const FontFace* b) {
            return std::pair(key(a), a->italic) < std::pair(key(b), b->italic);
        });
        // One face for a name and a weight: the upright one. Its italic goes
        // by the same name, so it is a switch of the font and not a face to
        // list, and a font installed twice is listed twice.
        const auto repeated = std::ranges::unique(
            members, [&](const FontFace* a, const FontFace* b) { return key(a) == key(b); });
        members.erase(repeated.begin(), repeated.end());

        const bool oneFaceForAWeight =
            std::ranges::adjacent_find(members, [](const FontFace* a, const FontFace* b) {
                return a->weight == b->weight;
            }) == members.end();
        if (oneFaceForAWeight) {
            families_.push_back(MakeFamily(members));
            continue;
        }
        // Faces of one weight differ in something else, so their weights are
        // no choice to offer: each name stays a font of its own.
        std::map<std::wstring, std::vector<const FontFace*>, std::less<>> names;
        for (const FontFace* face : members) {
            names[Folded(face->name)].push_back(face);
        }
        for (const std::vector<const FontFace*>& named : names | std::views::values) {
            families_.push_back(MakeFamily(named));
        }
    }
    std::ranges::stable_sort(families_, [](const FontFamily& a, const FontFamily& b) {
        return std::pair(Folded(a.name), a.name) < std::pair(Folded(b.name), b.name);
    });

    for (std::size_t family = 0; family < families_.size(); ++family) {
        for (std::size_t weight = 0; weight < families_[family].weights.size(); ++weight) {
            places_.push_back({Folded(families_[family].weights[weight].face), {family, weight}});
        }
    }
    std::ranges::stable_sort(places_, {}, &NamedPlace::key);
}

std::optional<FontPlace> FontCatalog::Find(const PhotoFont& font) const {
    const std::wstring key = Folded(font.name);
    const auto first = std::ranges::lower_bound(places_, key, {}, &NamedPlace::key);
    std::optional<FontPlace> found;
    for (auto at = first; at != places_.end() && at->key == key; ++at) {
        if (At(at->place).bold == font.bold) {
            return at->place;
        }
        if (!found || !At(at->place).bold) {
            found = at->place;
        }
    }
    return found;
}

bool FontCatalog::IsBold(const PhotoFont& font) const {
    if (font.bold) {
        return true;
    }
    const auto place = Find(font);
    return place && At(*place).weight > WeightOfPlainText(families_[place->family]);
}

void FontCatalog::SetWeight(PhotoFont& font, std::size_t family, std::size_t weight) const {
    if (family < families_.size() && weight < families_[family].weights.size()) {
        const FontWeight& chosen = families_[family].weights[weight];
        font.name = chosen.face;
        font.bold = chosen.bold;
    }
}

void FontCatalog::SetBold(PhotoFont& font, bool bold) const {
    const auto place = Find(font);
    if (!place) {
        font.bold = bold;
        return;
    }
    const FontFamily& family = families_[place->family];
    if (bold) {
        if (IsBold(font)) {
            return;
        }
        if (const auto heavy = BoldWeightOf(family); heavy.has_value()) {
            SetWeight(font, place->family, *heavy);
        } else {
            font.bold = true;
        }
    } else if (At(*place).weight > WeightOfPlainText(family)) {
        SetWeight(font, place->family, family.regular);
    } else {
        font.bold = false;
    }
}

void FontCatalog::SetFamily(PhotoFont& font, std::size_t family) const {
    if (family >= families_.size()) {
        return;
    }
    const FontFamily& target = families_[family];
    const bool wasBold = IsBold(font);
    // Only a weight that a face stands for is one to look for in the family.
    if (const auto from = Find(font); from && At(*from).bold == font.bold) {
        if (const auto same = WeightIn(target, At(*from).weight); same.has_value()) {
            SetWeight(font, family, *same);
            return;
        }
    }
    SetWeight(font, family, target.regular);
    if (wasBold) {
        SetBold(font, true);
    }
}

FontSummary FontCatalog::Summarize(std::span<const PhotoFont> fonts) const {
    FontSummary summary;
    if (fonts.empty()) {
        return summary;
    }
    const auto first = Find(fonts.front());
    bool sameWeight = true;
    for (const PhotoFont& font : fonts) {
        summary.anyBold = summary.anyBold || IsBold(font);
        const auto place = Find(font);
        if (first && place) {
            summary.sameFamily = summary.sameFamily && place->family == first->family;
            sameWeight = sameWeight && place->weight == first->weight;
        } else if (!first && !place) {
            summary.sameFamily =
                summary.sameFamily && Folded(font.name) == Folded(fonts.front().name);
        } else {
            summary.sameFamily = false;
        }
    }
    if (summary.sameFamily && first) {
        summary.family = first->family;
        if (sameWeight) {
            summary.weight = first->weight;
        }
    }
    return summary;
}

}  // namespace polarpins::core

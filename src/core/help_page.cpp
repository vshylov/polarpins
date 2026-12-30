// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/help_page.hpp"

#include <algorithm>
#include <format>
#include <utility>

namespace polarpins::core {
namespace {

constexpr size_t kNone = std::wstring_view::npos;
constexpr wchar_t kNoBreakSpace = 0x00A0;

// The white space of HTML. A space that does not break is none of it: it stays in the text.
bool IsSpace(wchar_t letter) {
    return letter == L' ' || letter == L'\t' || letter == L'\n' || letter == L'\r' ||
           letter == L'\f';
}

bool IsNameLetter(wchar_t letter) {
    return (letter >= L'a' && letter <= L'z') || (letter >= L'A' && letter <= L'Z') ||
           (letter >= L'0' && letter <= L'9') || letter == L'-';
}

struct Attribute {
    std::wstring_view name;
    std::wstring value;
    bool known = false;  // a handler has taken it
};

struct Tag {
    std::wstring_view name;
    bool closing = false;
    std::vector<Attribute> attributes;
};

// The value of an attribute, or nothing. What a handler does not take is refused afterwards.
std::wstring Take(Tag& tag, std::wstring_view name) {
    for (Attribute& attribute : tag.attributes) {
        if (attribute.name == name && !attribute.known) {
            attribute.known = true;
            return std::move(attribute.value);
        }
    }
    return {};
}

// A part of a text that has begun and not ended yet.
struct OpenPart {
    std::wstring_view tag;
    size_t start = 0;
    std::wstring target;
};

enum class Place { Outside, Cover, Sheet };

class Reader {
public:
    explicit Reader(std::wstring_view html) : html_(html) {}

    HelpPage Read();

private:
    void Problem(std::wstring_view what);
    void MoveTo(size_t to);
    std::wstring Decoded(std::wstring_view raw);
    Tag ReadTag();
    bool ReadAttribute(Tag& tag, size_t& i);
    void RefuseTheRest(const Tag& tag);

    void SkipComment();
    void ReadText();
    void Handle(Tag& tag);
    void HandlePlace(Tag& tag);
    void HandleBlock(Tag& tag);
    void HandleList(Tag& tag);
    void HandleFigure(Tag& tag);
    void HandlePicture(Tag& tag);
    void HandlePart(Tag& tag);
    void EndOpenBlock(std::wstring_view before);
    void FinishBlock();
    void CheckPlace(HelpBlockKind kind, std::wstring_view tag);

    std::wstring_view html_;
    size_t at_ = 0;
    size_t line_ = 1;      // of at_
    size_t reported_ = 1;  // the line that a problem names: where its tag or text begins
    HelpPage page_;

    Place place_ = Place::Outside;
    bool open_ = false;  // a block of text is being read
    std::wstring_view openTag_;
    HelpBlock block_;
    std::vector<OpenPart> parts_;

    bool inList_ = false;
    std::wstring_view listTag_;
    HelpBlockKind item_ = HelpBlockKind::Item;
    int counter_ = 0;
    size_t lastItem_ = kNone;  // where the last item of the list is among the blocks

    bool inFigure_ = false;
    HelpGround ground_ = HelpGround::Sky;
    int pictures_ = 0;  // of the figure
};

void Reader::Problem(std::wstring_view what) {
    page_.problems.push_back(std::format(L"line {}: {}", reported_, what));
}

// Every step forward goes through here, so that the line is counted once for each letter.
void Reader::MoveTo(size_t to) {
    to = std::min(to, html_.size());
    if (to <= at_) {
        return;  // a tag that did not end has taken what should have come after it
    }
    line_ += static_cast<size_t>(std::count(html_.begin() + static_cast<ptrdiff_t>(at_),
                                            html_.begin() + static_cast<ptrdiff_t>(to), L'\n'));
    at_ = to;
}

std::wstring Reader::Decoded(std::wstring_view raw) {
    // The longest name is "quot", so a letter far behind an "&" is none of its name.
    constexpr size_t kLongestName = 5;
    std::wstring text;
    text.reserve(raw.size());
    size_t i = 0;
    while (i < raw.size()) {
        wchar_t letter = raw[i];
        size_t taken = 1;  // the letters of the page that make this one of the text
        if (letter == L'&') {
            const std::wstring_view after = raw.substr(i + 1, kLongestName);
            const size_t end = after.find(L';');
            const std::wstring_view name =
                end == kNone ? std::wstring_view{} : after.substr(0, end);
            const wchar_t named = name == L"amp"    ? L'&'
                                  : name == L"lt"   ? L'<'
                                  : name == L"gt"   ? L'>'
                                  : name == L"quot" ? L'"'
                                  : name == L"nbsp" ? kNoBreakSpace
                                                    : L'\0';
            if (named == L'\0') {
                Problem(L"an \"&\" that begins none of &amp; &lt; &gt; &quot; &nbsp;");
            } else {
                letter = named;
                taken = end + 2;  // the "&", the name and the ";"
            }
        }
        text += letter;
        i += taken;
    }
    return text;
}

// Reads the tag that begins at the "<" where the reader stands, and goes past it.
Tag Reader::ReadTag() {
    Tag tag;
    const size_t size = html_.size();
    size_t i = at_ + 1;
    if (i < size && html_[i] == L'/') {
        tag.closing = true;
        ++i;
    }
    const size_t nameStart = i;
    while (i < size && IsNameLetter(html_[i])) {
        ++i;
    }
    tag.name = html_.substr(nameStart, i - nameStart);
    bool goesOn = true;
    while (goesOn) {
        goesOn = ReadAttribute(tag, i);
    }
    MoveTo(i);
    return tag;
}

// Reads what a tag has at `i`, an attribute or its end, moves `i` past it, and says whether the
// tag goes on after it.
bool Reader::ReadAttribute(Tag& tag, size_t& i) {
    const size_t size = html_.size();
    while (i < size && (IsSpace(html_[i]) || html_[i] == L'/')) {
        ++i;
    }
    if (i >= size) {
        Problem(std::format(L"<{}> does not end", tag.name));
        return false;
    }
    if (html_[i] == L'>') {
        ++i;
        return false;
    }
    const size_t keyStart = i;
    while (i < size && IsNameLetter(html_[i])) {
        ++i;
    }
    if (i == keyStart) {
        Problem(std::format(L"<{}> has \"{}\" where an attribute should be", tag.name,
                            html_.substr(i, 1)));
        ++i;
        return true;
    }
    Attribute attribute;
    attribute.name = html_.substr(keyStart, i - keyStart);
    if (i + 1 < size && html_[i] == L'=' && html_[i + 1] == L'"') {
        const size_t end = html_.find(L'"', i + 2);
        if (end == kNone) {
            Problem(
                std::format(L"the value of \"{}\" in <{}> does not end", attribute.name, tag.name));
            i = size;
            return false;
        }
        attribute.value = Decoded(html_.substr(i + 2, end - i - 2));
        i = end + 1;
    } else {
        Problem(std::format(L"\"{}\" in <{}> has no value in quotes", attribute.name, tag.name));
    }
    tag.attributes.push_back(std::move(attribute));
    return true;
}

void Reader::RefuseTheRest(const Tag& tag) {
    for (const Attribute& attribute : tag.attributes) {
        if (!attribute.known) {
            Problem(
                std::format(L"the help does not know \"{}\" in <{}>", attribute.name, tag.name));
        }
    }
}

void Reader::SkipComment() {
    const size_t end = html_.find(L"-->", at_);
    if (end == kNone) {
        Problem(L"a comment does not end");
    }
    MoveTo(end == kNone ? html_.size() : end + 3);
}

// The text up to the next tag: a part of the block that is open, or nothing but white space.
void Reader::ReadText() {
    const size_t end = std::min(html_.find(L'<', at_), html_.size());
    const std::wstring_view raw = html_.substr(at_, end - at_);
    if (!open_) {
        const auto letter = std::ranges::find_if_not(raw, IsSpace);
        if (letter != raw.end()) {
            // The white space before it may be lines long.
            reported_ += static_cast<size_t>(std::count(raw.begin(), letter, L'\n'));
            Problem(L"text outside a block");
        }
    } else {
        std::wstring& text = block_.text;
        for (const wchar_t letter : Decoded(raw)) {
            if (!IsSpace(letter)) {
                text += letter;
            } else if (!text.empty() && text.back() != L' ') {
                text += L' ';
            }
        }
    }
    MoveTo(end);
}

void Reader::CheckPlace(HelpBlockKind kind, std::wstring_view tag) {
    const bool ofCover = kind == HelpBlockKind::Eyebrow || kind == HelpBlockKind::Title;
    if (place_ == Place::Outside) {
        Problem(std::format(L"<{}> is neither on the cover nor on the sheet", tag));
    } else if (ofCover != (place_ == Place::Cover)) {
        Problem(ofCover ? std::format(L"<{}> belongs on the cover", tag)
                        : std::format(L"<{}> belongs on the sheet", tag));
    }
}

// A block that is still open where it cannot be: it ends there, so that what follows is read.
void Reader::EndOpenBlock(std::wstring_view before) {
    if (open_) {
        Problem(std::format(L"<{}> is not closed before {}", openTag_, before));
        FinishBlock();
    }
}

void Reader::FinishBlock() {
    for (const OpenPart& part : parts_) {
        Problem(std::format(L"<{}> is not closed in its <{}>", part.tag, openTag_));
    }
    parts_.clear();
    std::wstring& text = block_.text;
    while (text.ends_with(L' ')) {
        text.pop_back();
    }
    if (text.empty()) {
        Problem(std::format(L"<{}> has no text", openTag_));
    }
    // A part may have ended with the space that was just taken away.
    const auto fit = [&text](HelpRange& range) {
        range.length = std::min(range.length, text.size() - std::min(range.start, text.size()));
    };
    std::ranges::for_each(block_.strong, fit);
    std::ranges::for_each(block_.keys, fit);
    std::ranges::for_each(block_.links, fit, &HelpLink::range);
    std::ranges::for_each(block_.quiet, fit);
    const auto isEmpty = [](const HelpRange& range) { return range.length == 0; };
    std::erase_if(block_.strong, isEmpty);
    std::erase_if(block_.keys, isEmpty);
    std::erase_if(block_.links, [](const HelpLink& link) { return link.range.length == 0; });
    std::erase_if(block_.quiet, isEmpty);
    // A part is noted where it ends, and one inside another ends first.
    const auto byStart = [](const HelpRange& a, const HelpRange& b) { return a.start < b.start; };
    std::ranges::stable_sort(block_.strong, byStart);
    std::ranges::stable_sort(block_.keys, byStart);
    std::ranges::stable_sort(block_.links, byStart, &HelpLink::range);

    if (block_.number > 0) {
        lastItem_ = page_.blocks.size();
    }
    page_.blocks.push_back(std::move(block_));
    block_ = HelpBlock{};
    open_ = false;
}

void Reader::HandlePlace(Tag& tag) {
    EndOpenBlock(std::format(L"<{}{}>", tag.closing ? L"/" : L"", tag.name));
    const Place place = tag.name == L"header" ? Place::Cover : Place::Sheet;
    if (tag.closing) {
        if (place_ != place) {
            Problem(std::format(L"</{}> closes nothing", tag.name));
        } else {
            place_ = Place::Outside;
        }
        return;
    }
    if (place_ != Place::Outside) {
        // What follows stays where it was.
        Problem(std::format(L"<{}> inside the cover or the sheet", tag.name));
        return;
    }
    const std::wstring look = Take(tag, L"class");
    if (look != (place == Place::Cover ? L"cover" : L"sheet")) {
        Problem(std::format(L"<{}> with the class \"{}\"", tag.name, look));
    }
    RefuseTheRest(tag);
    place_ = place;
}

void Reader::HandleBlock(Tag& tag) {
    const std::wstring_view name = tag.name;
    if (tag.closing) {
        if (!open_ || openTag_ != name) {
            Problem(std::format(L"</{}> closes nothing", name));
            return;
        }
        FinishBlock();
        return;
    }
    EndOpenBlock(std::format(L"<{}>", name));
    if (inFigure_) {
        Problem(std::format(L"<{}> inside a <figure>", name));
    }
    if (inList_ != (name == L"li")) {
        Problem(inList_ ? std::format(L"<{}> inside a list and outside its items", name)
                        : std::wstring(L"<li> outside a list"));
    }
    HelpBlock block;
    if (name == L"p") {
        const std::wstring look = Take(tag, L"class");
        if (look == L"eyebrow") {
            block.kind = HelpBlockKind::Eyebrow;
        } else if (look == L"note") {
            block.kind = HelpBlockKind::Note;
        } else if (look == L"note warn") {
            block.kind = HelpBlockKind::Warning;
        } else if (!look.empty()) {
            Problem(std::format(L"<p> with the class \"{}\"", look));
        }
    } else if (name == L"li") {
        block.kind = item_;
        block.number = ++counter_;
    } else {
        block.kind = name == L"h1"   ? HelpBlockKind::Title
                     : name == L"h2" ? HelpBlockKind::Heading
                                     : HelpBlockKind::Subheading;
        block.anchor = Take(tag, L"id");
    }
    RefuseTheRest(tag);
    CheckPlace(block.kind, name);
    block_ = std::move(block);
    open_ = true;
    openTag_ = name;
}

void Reader::HandleList(Tag& tag) {
    const std::wstring_view name = tag.name;
    EndOpenBlock(std::format(L"<{}{}>", tag.closing ? L"/" : L"", name));
    if (tag.closing) {
        if (!inList_ || listTag_ != name) {
            Problem(std::format(L"</{}> closes nothing", name));
            return;
        }
        if (counter_ == 0) {
            Problem(std::format(L"<{}> has no items", name));
        } else if (lastItem_ < page_.blocks.size()) {
            page_.blocks[lastItem_].lastOfList = true;
        }
        inList_ = false;
        return;
    }
    if (inList_) {
        Problem(L"a list inside a list");
    }
    const std::wstring look = Take(tag, L"class");
    item_ = HelpBlockKind::Item;
    if (name == L"ol" && look == L"steps") {
        item_ = HelpBlockKind::Step;
    } else if (name == L"ul" && look == L"features") {
        item_ = HelpBlockKind::Feature;
    } else if (name == L"ul" && look == L"optlist") {
        item_ = HelpBlockKind::Option;
    } else if (name == L"ol" || !look.empty()) {
        Problem(std::format(L"<{}> with the class \"{}\"", name, look));
    }
    RefuseTheRest(tag);
    inList_ = true;
    listTag_ = name;
    counter_ = 0;
    lastItem_ = kNone;
}

void Reader::HandleFigure(Tag& tag) {
    EndOpenBlock(tag.closing ? L"</figure>" : L"<figure>");
    if (tag.closing) {
        if (!inFigure_) {
            Problem(L"</figure> closes nothing");
        } else if (pictures_ == 0) {
            Problem(L"<figure> has no picture");
        }
        inFigure_ = false;
        return;
    }
    if (inFigure_ || inList_) {
        Problem(inFigure_ ? L"a <figure> inside a <figure>" : L"a <figure> inside a list");
    }
    const std::wstring look = Take(tag, L"class");
    ground_ = HelpGround::Sky;
    if (look == L"photo") {
        ground_ = HelpGround::Desktop;
    } else if (look == L"taskbar") {
        ground_ = HelpGround::Taskbar;
    } else if (look == L"piece") {
        ground_ = HelpGround::Plain;
    } else if (!look.empty()) {
        Problem(std::format(L"<figure> with the class \"{}\"", look));
    }
    RefuseTheRest(tag);
    inFigure_ = true;
    pictures_ = 0;
}

void Reader::HandlePicture(Tag& tag) {
    EndOpenBlock(L"<img>");
    if (tag.closing) {
        Problem(L"</img> closes nothing");
        return;
    }
    if (!inFigure_) {
        Problem(L"<img> outside a <figure>");
    } else if (++pictures_ > 1) {
        Problem(L"a second picture in one <figure>");
    }
    HelpBlock block;
    block.kind = HelpBlockKind::Picture;
    block.ground = ground_;
    block.picture = Take(tag, L"src");
    block.description = Take(tag, L"alt");
    // No more digits than a size can have: a longer number would not fit into an int.
    const auto pixels = [](const std::wstring& number) {
        int value = 0;
        if (!number.empty() && number.size() <= 5 &&
            std::ranges::all_of(number, [](wchar_t c) { return c >= L'0' && c <= L'9'; })) {
            for (const wchar_t digit : number) {
                value = value * 10 + (digit - L'0');
            }
        }
        return value;
    };
    block.pictureWidth = pixels(Take(tag, L"width"));
    block.pictureHeight = pixels(Take(tag, L"height"));
    if (block.picture.empty() || block.description.empty() || block.pictureWidth <= 0) {
        Problem(LR"(<img> needs "src", "width" in pixels and "alt")");
    } else if (!HelpSceneOf(block.picture).empty() && block.pictureHeight <= 0) {
        Problem(LR"(<img> of a picture that the program draws needs "height" in pixels)");
    }
    RefuseTheRest(tag);
    CheckPlace(block.kind, L"img");
    page_.blocks.push_back(std::move(block));
}

// Bold letters, a key or a link inside the text of a block, or small letters in the title.
void Reader::HandlePart(Tag& tag) {
    const std::wstring_view name = tag.name;
    if (!open_) {
        Problem(std::format(L"<{}{}> outside a block", tag.closing ? L"/" : L"", name));
        return;
    }
    if (!tag.closing) {
        if (name == L"small" && block_.kind != HelpBlockKind::Title) {
            Problem(L"<small> belongs in the <h1>");
        }
        OpenPart part{name, block_.text.size(), {}};
        if (name == L"a") {
            part.target = Take(tag, L"href");
            if (part.target.empty()) {
                Problem(L"<a> needs \"href\"");
            }
        }
        RefuseTheRest(tag);
        if (std::ranges::any_of(parts_, [name](const OpenPart& p) { return p.tag == name; })) {
            Problem(std::format(L"<{0}> inside <{0}>", name));
        }
        parts_.push_back(std::move(part));
        return;
    }
    if (parts_.empty() || parts_.back().tag != name) {
        Problem(std::format(L"</{}> closes nothing", name));
        return;
    }
    OpenPart part = std::move(parts_.back());
    parts_.pop_back();
    const HelpRange range{part.start, block_.text.size() - part.start};
    if (range.length == 0) {
        Problem(std::format(L"<{}> has nothing in it", name));
    } else if (name == L"strong") {
        block_.strong.push_back(range);
    } else if (name == L"kbd") {
        block_.keys.push_back(range);
    } else if (name == L"small") {
        block_.quiet.push_back(range);
    } else {
        block_.links.emplace_back(range, std::move(part.target));
    }
}

void Reader::Handle(Tag& tag) {
    const std::wstring_view name = tag.name;
    if (name == L"body" || name == L"html") {
        // The page begins and ends with them, and <html> is read for its language before.
        if (!tag.closing && name == L"body") {
            RefuseTheRest(tag);
        }
    } else if (name == L"header" || name == L"main") {
        HandlePlace(tag);
    } else if (name == L"p" || name == L"h1" || name == L"h2" || name == L"h3" || name == L"li") {
        HandleBlock(tag);
    } else if (name == L"ul" || name == L"ol") {
        HandleList(tag);
    } else if (name == L"figure") {
        HandleFigure(tag);
    } else if (name == L"img") {
        HandlePicture(tag);
    } else if (name == L"strong" || name == L"kbd" || name == L"a" || name == L"small") {
        HandlePart(tag);
    } else {
        Problem(std::format(L"<{}> is not a tag of the help", name));
    }
}

HelpPage Reader::Read() {
    // What stands before the body is not read, but for the language of the page.
    const size_t body = html_.find(L"<body");
    const size_t root = html_.find(L"<html");
    if (root != kNone && (body == kNone || root < body)) {
        MoveTo(root);
        reported_ = line_;
        Tag tag = ReadTag();
        page_.language = Take(tag, L"lang");
        RefuseTheRest(tag);
    }
    if (page_.language.empty()) {
        Problem(L"the page does not name its language: <html lang=\"...\">");
    }
    if (body == kNone) {
        reported_ = line_;
        Problem(L"the page has no <body>");
        return std::move(page_);
    }
    MoveTo(body);
    while (at_ < html_.size()) {
        reported_ = line_;
        const std::wstring_view rest = html_.substr(at_);
        if (rest[0] != L'<') {
            ReadText();
        } else if (rest.starts_with(L"<!--")) {
            SkipComment();
        } else if (const size_t name = rest.starts_with(L"</") ? 2 : 1;
                   name < rest.size() && IsNameLetter(rest[name])) {
            Tag tag = ReadTag();
            Handle(tag);
        } else {
            // Read as the letter that it is, so that the tags after it are still found.
            Problem(L"a \"<\" that begins no tag: write &lt;");
            if (open_) {
                block_.text += L'<';
            }
            MoveTo(at_ + 1);
        }
    }
    reported_ = line_;
    EndOpenBlock(L"the end of the page");
    if (inList_) {
        Problem(std::format(L"<{}> is not closed", listTag_));
        if (lastItem_ < page_.blocks.size()) {
            page_.blocks[lastItem_].lastOfList = true;
        }
    }
    if (inFigure_) {
        Problem(L"<figure> is not closed");
    }
    return std::move(page_);
}

}  // namespace

HelpPage ReadHelpPage(std::wstring_view html) {
    return Reader(html).Read();
}

std::wstring_view HelpSceneOf(std::wstring_view picture) {
    constexpr std::wstring_view kScene = L"scene:";
    return picture.starts_with(kScene) ? picture.substr(kScene.size()) : std::wstring_view{};
}

}  // namespace polarpins::core

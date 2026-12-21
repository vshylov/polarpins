// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/vector_path.hpp"

#include <charconv>
#include <system_error>

namespace polarpins::core {
namespace {

bool IsLetter(char symbol) {
    return (symbol >= 'A' && symbol <= 'Z') || (symbol >= 'a' && symbol <= 'z');
}

bool IsSeparator(char symbol) {
    return symbol == ' ' || symbol == ',' || symbol == '\t' || symbol == '\n' || symbol == '\r';
}

class Reader {
public:
    explicit Reader(std::string_view text) : at_(text.data()), end_(text.data() + text.size()) {}

    bool AtEnd() {
        while (at_ != end_ && IsSeparator(*at_)) {
            ++at_;
        }
        return at_ == end_;
    }

    // The letter of a command, or 0 where numbers go on.
    char Letter() {
        if (AtEnd() || !IsLetter(*at_)) {
            return 0;
        }
        return *at_++;
    }

    // Numbers may follow one another without anything between them, as in "1-2" and ".5.5".
    bool Number(float& value) {
        if (AtEnd()) {
            return false;
        }
        if (*at_ == '+') {
            ++at_;  // std::from_chars reads no plus sign
        }
        const std::from_chars_result result = std::from_chars(at_, end_, value);
        if (result.ec != std::errc{}) {
            return false;
        }
        at_ = result.ptr;
        return true;
    }

private:
    const char* at_;
    const char* end_;
};

PointF Between(PointF from, PointF to, float part) {
    return {from.x + (to.x - from.x) * part, from.y + (to.y - from.y) * part};
}

}  // namespace

std::vector<PathStep> ParsePath(std::string_view data) {
    std::vector<PathStep> steps;
    Reader reader(data);
    PointF current;
    PointF start;
    PointF lastControl;
    bool afterCurve = false;
    char command = 0;
    while (!reader.AtEnd()) {
        if (const char letter = reader.Letter(); letter != 0) {
            command = letter;
        } else if (command == 'Z' || command == 'z') {
            return {};  // a closed figure takes no numbers
        }
        const bool relative = command >= 'a';
        const char kind = relative ? static_cast<char>(command - 'a' + 'A') : command;
        if (steps.empty() && kind != 'M') {
            return {};  // every path starts by moving somewhere
        }
        const PointF base = relative ? current : PointF{};
        bool complete = true;
        const auto number = [&reader, &complete] {
            float value = 0;
            complete = reader.Number(value) && complete;
            return value;
        };
        const auto point = [&number, &base] {
            const float x = number();
            const float y = number();
            return PointF{base.x + x, base.y + y};
        };
        const auto lineTo = [&steps, &current](PointF next) {
            steps.push_back({PathStep::Kind::LineTo, {}, {}, next});
            current = next;
        };
        const auto curveTo = [&steps, &current](PointF first, PointF second, PointF next) {
            steps.emplace_back(PathStep::Kind::CurveTo, first, second, next);
            current = next;
        };

        bool isCurve = false;
        switch (kind) {
            case 'M':
                current = point();
                start = current;
                steps.push_back({PathStep::Kind::MoveTo, {}, {}, current});
                command = relative ? 'l' : 'L';  // the pairs that follow are lines
                break;
            case 'L':
                lineTo(point());
                break;
            case 'H':
                lineTo({base.x + number(), current.y});
                break;
            case 'V':
                lineTo({current.x, base.y + number()});
                break;
            case 'C': {
                const PointF first = point();
                lastControl = point();
                curveTo(first, lastControl, point());
                isCurve = true;
                break;
            }
            case 'S': {
                // The curve leaves its start the way the curve before arrived there.
                const PointF mirrored{2 * current.x - lastControl.x, 2 * current.y - lastControl.y};
                const PointF first = afterCurve ? mirrored : current;
                lastControl = point();
                curveTo(first, lastControl, point());
                isCurve = true;
                break;
            }
            case 'Q': {
                const PointF control = point();
                const PointF next = point();
                curveTo(Between(current, control, 2.0f / 3), Between(next, control, 2.0f / 3),
                        next);
                break;
            }
            case 'Z':
                steps.push_back({PathStep::Kind::Close, {}, {}, {}});
                current = start;
                break;
            default:
                return {};
        }
        if (!complete) {
            return {};
        }
        afterCurve = isCurve;
    }
    return steps;
}

}  // namespace polarpins::core

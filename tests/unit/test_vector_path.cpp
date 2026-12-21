// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <vector>

#include "core/vector_path.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

using Kind = PathStep::Kind;

bool Near(PointF point, float x, float y) {
    return std::abs(point.x - x) < 0.001f && std::abs(point.y - y) < 0.001f;
}

bool IsStep(const PathStep& step, Kind kind, float x, float y) {
    return step.kind == kind && Near(step.point, x, y);
}

}  // namespace

TEST(Path_LinesAndClose) {
    const std::vector<PathStep> steps = ParsePath("M10,20 L30,40 H50 V60 Z");
    CHECK(steps.size() == 5);
    if (steps.size() != 5) {
        return;
    }
    CHECK(IsStep(steps[0], Kind::MoveTo, 10, 20));
    CHECK(IsStep(steps[1], Kind::LineTo, 30, 40));
    CHECK(IsStep(steps[2], Kind::LineTo, 50, 40));
    CHECK(IsStep(steps[3], Kind::LineTo, 50, 60));
    CHECK(steps[4].kind == Kind::Close);
}

TEST(Path_RelativeCommandsStartWhereTheLastOneEnded) {
    const std::vector<PathStep> steps = ParsePath("m10,10 l5,5 h-3 v2 z");
    CHECK(steps.size() == 5);
    if (steps.size() != 5) {
        return;
    }
    CHECK(IsStep(steps[0], Kind::MoveTo, 10, 10));
    CHECK(IsStep(steps[1], Kind::LineTo, 15, 15));
    CHECK(IsStep(steps[2], Kind::LineTo, 12, 15));
    CHECK(IsStep(steps[3], Kind::LineTo, 12, 17));
    CHECK(steps[4].kind == Kind::Close);
}

// As in the hull of the boats: "M136,89 h13 l-2.4,3.4 h-8.2Z".
TEST(Path_MixesAbsoluteAndRelativeCommands) {
    const std::vector<PathStep> steps = ParsePath("M136,89 h13 l-2.4,3.4 h-8.2Z");
    CHECK(steps.size() == 5);
    if (steps.size() != 5) {
        return;
    }
    CHECK(IsStep(steps[1], Kind::LineTo, 149, 89));
    CHECK(IsStep(steps[2], Kind::LineTo, 146.6f, 92.4f));
    CHECK(IsStep(steps[3], Kind::LineTo, 138.4f, 92.4f));
}

TEST(Path_PairsAfterAMoveAreLines) {
    const std::vector<PathStep> absolute = ParsePath("M1,1 5,1 5,5");
    CHECK(absolute.size() == 3);
    if (absolute.size() == 3) {
        CHECK(IsStep(absolute[1], Kind::LineTo, 5, 1));
        CHECK(IsStep(absolute[2], Kind::LineTo, 5, 5));
    }
    const std::vector<PathStep> relative = ParsePath("m1,1 4,0 0,4");
    CHECK(relative.size() == 3);
    if (relative.size() == 3) {
        CHECK(IsStep(relative[1], Kind::LineTo, 5, 1));
        CHECK(IsStep(relative[2], Kind::LineTo, 5, 5));
    }
}

TEST(Path_CommandRepeatsForFurtherNumbers) {
    const std::vector<PathStep> steps = ParsePath("M0,0 L1,2 3,4 H5 6 V7 8");
    CHECK(steps.size() == 7);
    if (steps.size() != 7) {
        return;
    }
    CHECK(IsStep(steps[2], Kind::LineTo, 3, 4));
    CHECK(IsStep(steps[4], Kind::LineTo, 6, 4));
    CHECK(IsStep(steps[6], Kind::LineTo, 6, 8));
}

TEST(Path_Curve) {
    const std::vector<PathStep> steps = ParsePath("M0,10 C10,0 20,0 30,10 c5,5 10,5 15,0");
    CHECK(steps.size() == 3);
    if (steps.size() != 3) {
        return;
    }
    CHECK(IsStep(steps[1], Kind::CurveTo, 30, 10));
    CHECK(Near(steps[1].control1, 10, 0));
    CHECK(Near(steps[1].control2, 20, 0));
    // Every point of a relative curve is counted from where the curve starts.
    CHECK(IsStep(steps[2], Kind::CurveTo, 45, 10));
    CHECK(Near(steps[2].control1, 35, 15));
    CHECK(Near(steps[2].control2, 40, 15));
}

// As in the ribbons of the northern lights: "M-8,18 C20,10 44,36 70,24 S108,12 134,20".
TEST(Path_SmoothCurveMirrorsTheControlPointBefore) {
    const std::vector<PathStep> steps = ParsePath("M-8,18 C20,10 44,36 70,24 S108,12 134,20");
    CHECK(steps.size() == 3);
    if (steps.size() != 3) {
        return;
    }
    CHECK(IsStep(steps[2], Kind::CurveTo, 134, 20));
    CHECK(Near(steps[2].control1, 96, 12));  // 70 + (70 - 44), 24 + (24 - 36)
    CHECK(Near(steps[2].control2, 108, 12));

    // Twice in a row, the second one mirrors the first one's.
    const std::vector<PathStep> twice = ParsePath("M0,0 C0,10 10,10 10,0 S20,-10 20,0 s10,10 10,0");
    CHECK(twice.size() == 4);
    if (twice.size() == 4) {
        CHECK(Near(twice[2].control1, 10, -10));
        CHECK(Near(twice[3].control1, 20, 10));  // 20 + (20 - 20), 0 + (0 - -10)
        CHECK(Near(twice[3].control2, 30, 10));
        CHECK(IsStep(twice[3], Kind::CurveTo, 30, 0));
    }
}

TEST(Path_SmoothCurveAfterALineStartsStraight) {
    const std::vector<PathStep> steps = ParsePath("M0,0 L10,0 S20,10 30,0");
    CHECK(steps.size() == 3);
    if (steps.size() == 3) {
        CHECK(Near(steps[2].control1, 10, 0));
        CHECK(Near(steps[2].control2, 20, 10));
    }
    // Nor does it mirror a curve that something else has followed.
    const std::vector<PathStep> later = ParsePath("M0,0 C0,10 10,10 10,0 L20,0 S30,10 40,0");
    CHECK(later.size() == 4);
    if (later.size() == 4) {
        CHECK(Near(later[3].control1, 20, 0));
    }
}

TEST(Path_QuadraticCurveBecomesACubicOne) {
    const std::vector<PathStep> steps = ParsePath("M0,0 Q30,60 60,0 q15,-30 30,0");
    CHECK(steps.size() == 3);
    if (steps.size() != 3) {
        return;
    }
    // Two thirds of the way from each end to the control point.
    CHECK(IsStep(steps[1], Kind::CurveTo, 60, 0));
    CHECK(Near(steps[1].control1, 20, 40));
    CHECK(Near(steps[1].control2, 40, 40));
    CHECK(IsStep(steps[2], Kind::CurveTo, 90, 0));
    CHECK(Near(steps[2].control1, 70, -20));
    CHECK(Near(steps[2].control2, 80, -20));
}

TEST(Path_NumbersNeedNothingBetweenThem) {
    const std::vector<PathStep> steps =
        ParsePath("M-8,18C20,10 44,36 70,24L.5.5-1-2+3,4\n\t1e1 2.5E-1");
    CHECK(steps.size() == 6);
    if (steps.size() != 6) {
        return;
    }
    CHECK(IsStep(steps[1], Kind::CurveTo, 70, 24));
    CHECK(IsStep(steps[2], Kind::LineTo, 0.5f, 0.5f));
    CHECK(IsStep(steps[3], Kind::LineTo, -1, -2));
    CHECK(IsStep(steps[4], Kind::LineTo, 3, 4));
    CHECK(IsStep(steps[5], Kind::LineTo, 10, 0.25f));
}

TEST(Path_AfterClosingTheNextFigureStartsAtTheStartOfTheLast) {
    const std::vector<PathStep> steps = ParsePath("M10,10 h5 v5 z l-2,-2 M1,1 z m3,3");
    CHECK(steps.size() == 8);
    if (steps.size() != 8) {
        return;
    }
    CHECK(IsStep(steps[4], Kind::LineTo, 8, 8));
    CHECK(IsStep(steps[5], Kind::MoveTo, 1, 1));
    CHECK(steps[6].kind == Kind::Close);
    CHECK(IsStep(steps[7], Kind::MoveTo, 4, 4));
}

TEST(Path_NothingGivesNoSteps) {
    CHECK(ParsePath("").empty());
    CHECK(ParsePath(" \n\t, ").empty());
}

TEST(Path_MistakeGivesNoStepsAtAll) {
    CHECK(ParsePath("L1,1 L2,2").empty());            // does not start with a move
    CHECK(ParsePath("10,10 L2,2").empty());           // numbers before any command
    CHECK(ParsePath("M1").empty());                   // half a point
    CHECK(ParsePath("M1,1 L2").empty());              // half a point after whole ones
    CHECK(ParsePath("M1,1 C2,2 3,3").empty());        // a curve that is short of a point
    CHECK(ParsePath("M1,1 L2,2 Z 3,3").empty());      // numbers after closing
    CHECK(ParsePath("M1,1 L2,x").empty());            // not a number
    CHECK(ParsePath("M1,1 L2,2 #").empty());          // not a command
    CHECK(ParsePath("M1,1 A5,5 0 0 1 9,9").empty());  // an arc, which is not read
    CHECK(ParsePath("M1,1 T5,5").empty());            // nor is the smooth quadratic curve
}

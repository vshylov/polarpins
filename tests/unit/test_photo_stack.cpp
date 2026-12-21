// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <cstdio>
#include <vector>

#include "core/geometry.hpp"
#include "core/photo_stack.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

PhotoPolygon Square(float centerX, float centerY = 0, float half = 10) {
    const float left = centerX - half;
    const float right = centerX + half;
    const float top = centerY - half;
    const float bottom = centerY + half;
    return {PointF{left, top}, PointF{centerX, top}, PointF{right, top}, PointF{right, bottom},
            PointF{left, bottom}};
}

constexpr float kFarAway = 1000;

}  // namespace

TEST(AddedPhotosStackUpwards) {
    PhotoStack stack;
    stack.Add(1, Square(0));
    stack.Add(2, Square(0));
    stack.Add(3, Square(0));
    CHECK((stack.TopToBottom() == std::vector<PhotoId>{3, 2, 1}));
}

TEST(BringToFrontAndSendToBack) {
    PhotoStack stack;
    stack.Add(1, Square(0));
    stack.Add(2, Square(0));
    stack.Add(3, Square(0));
    stack.BringToFront(1);
    CHECK((stack.TopToBottom() == std::vector<PhotoId>{1, 3, 2}));
    stack.SendToBack(3);
    CHECK((stack.TopToBottom() == std::vector<PhotoId>{1, 2, 3}));
}

TEST(SetOrderShiftsPhotosInBetween) {
    PhotoStack stack;
    for (PhotoId id = 0; id < 5; ++id) {
        stack.Add(id, Square(0));
    }
    stack.SetOrder(0, 3);
    CHECK((stack.TopToBottom() == std::vector<PhotoId>{4, 0, 3, 2, 1}));
    stack.SetOrder(0, 1);
    CHECK((stack.TopToBottom() == std::vector<PhotoId>{4, 3, 2, 0, 1}));
}

TEST(SetOrderClampsToValidRange) {
    PhotoStack stack;
    stack.Add(1, Square(0));
    stack.Add(2, Square(0));
    stack.SetOrder(1, 99);
    CHECK(stack.OrderOf(1) == 1);
    stack.SetOrder(1, -5);
    CHECK(stack.OrderOf(1) == 0);
}

TEST(RemoveKeepsOrderContinuous) {
    PhotoStack stack;
    stack.Add(1, Square(0));
    stack.Add(2, Square(0));
    stack.Add(3, Square(0));
    stack.Remove(2);
    CHECK(stack.size() == 2);
    CHECK(stack.OrderOf(1) == 0);
    CHECK(stack.OrderOf(3) == 1);
    CHECK(stack.OrderOf(2) == -1);
}

TEST(IntersectingAboveIgnoresLowerAndDistantPhotos) {
    PhotoStack stack;
    stack.Add(1, Square(0));
    stack.Add(2, Square(5));
    stack.Add(3, Square(kFarAway));
    CHECK((stack.IntersectingAbove(1) == std::vector<PhotoId>{2}));
    CHECK(stack.IntersectingAbove(2).empty());
}

TEST(IntersectingAboveRecursiveFollowsChains) {
    PhotoStack stack;
    stack.Add(1, Square(0));
    stack.Add(2, Square(15));
    stack.Add(3, Square(30));
    CHECK((stack.IntersectingAbove(1) == std::vector<PhotoId>{2}));
    CHECK((stack.IntersectingAbove(1, true) == std::vector<PhotoId>{2, 3}));
}

TEST(RecursiveIntersectionStaysFastOnLargePiles) {
    // A plain recursion is exponential on a pile like this one.
    PhotoStack stack;
    for (PhotoId id = 0; id < 200; ++id) {
        stack.Add(id, Square(0));
    }
    CHECK(stack.IntersectingAbove(0, true).size() == 199);
}

TEST(ShufflePhotoReturningGoesOnTop) {
    PhotoStack stack;
    stack.Add(1, Square(0));
    stack.Add(2, Square(5));
    stack.BeginShuffle(1);

    stack.SetPolygon(1, Square(kFarAway));
    CHECK(!stack.UpdateShuffle());
    CHECK((stack.TopToBottom() == std::vector<PhotoId>{2, 1}));

    stack.SetPolygon(1, Square(5));
    CHECK(stack.UpdateShuffle());
    CHECK((stack.TopToBottom() == std::vector<PhotoId>{1, 2}));
}

TEST(ShuffleWithoutLeavingKeepsOrder) {
    PhotoStack stack;
    stack.Add(1, Square(0));
    stack.Add(2, Square(5));
    stack.BeginShuffle(1);
    stack.SetPolygon(1, Square(3));
    CHECK(!stack.UpdateShuffle());
    CHECK((stack.TopToBottom() == std::vector<PhotoId>{2, 1}));
}

TEST(ShuffleIgnoresPhotosNotOverlappedAtStart) {
    PhotoStack stack;
    stack.Add(1, Square(0));
    stack.Add(2, Square(kFarAway));
    stack.BeginShuffle(1);
    stack.SetPolygon(1, Square(kFarAway));
    CHECK(!stack.UpdateShuffle());
    CHECK((stack.TopToBottom() == std::vector<PhotoId>{2, 1}));
}

TEST(ShuffleBlockedWhenAnotherPhotoLiesUnderTarget) {
    // 1 is at the bottom, 3 lies between it and 2, and 2 overlaps 3.
    PhotoStack stack;
    stack.Add(1, Square(0));
    stack.Add(3, Square(4));
    stack.Add(2, Square(8));
    stack.BeginShuffle(1);

    stack.SetPolygon(1, Square(-15));  // leaves 2 but still touches 3
    CHECK(!stack.UpdateShuffle());
    stack.SetPolygon(1, Square(4));  // touches 2 again, but 3 lies between them
    CHECK(!stack.UpdateShuffle());

    CHECK((stack.TopToBottom() == std::vector<PhotoId>{2, 3, 1}));
}

TEST(ShuffleLeavesPhotosAboveTargetWhereTheyAre) {
    // 5 lies on the target and on 4, which is nowhere near the dragged photo.
    PhotoStack stack;
    stack.Add(1, Square(0));
    stack.Add(2, Square(15));
    stack.Add(3, Square(kFarAway));
    stack.Add(4, Square(45));
    stack.Add(5, Square(30));
    stack.BeginShuffle(1);

    stack.SetPolygon(1, Square(-100));
    CHECK(!stack.UpdateShuffle());
    stack.SetPolygon(1, Square(0));
    CHECK(stack.UpdateShuffle());

    CHECK((stack.TopToBottom() == std::vector<PhotoId>{5, 4, 3, 1, 2}));
}

TEST(ShuffleLiftsPhotosLyingOnTheDraggedOne) {
    // 3 lies on the dragged photo but not on the target, so it stays on top of the dragged one.
    PhotoStack stack;
    stack.Add(1, Square(0));
    stack.Add(3, Square(-15));
    stack.Add(4, Square(kFarAway));
    stack.Add(2, Square(15));
    stack.Add(5, Square(kFarAway));
    stack.BeginShuffle(1);

    stack.SetPolygon(1, Square(-8));  // leaves 2, still under 3
    CHECK(!stack.UpdateShuffle());
    stack.SetPolygon(1, Square(0));
    CHECK(stack.UpdateShuffle());

    CHECK((stack.TopToBottom() == std::vector<PhotoId>{5, 3, 1, 2, 4}));
}

namespace {

// Repeatable pseudo-random numbers, so a failing scene can be found again.
class Dice {
public:
    explicit Dice(unsigned seed) : state_(seed) {}

    int Below(int limit) {
        state_ = state_ * 1664525u + 1013904223u;
        return static_cast<int>((state_ >> 8) % static_cast<unsigned>(limit));
    }
    float Between(float low, float high) {
        return low + (high - low) * static_cast<float>(Below(10001)) / 10000.0f;
    }

private:
    unsigned state_;
};

PhotoPolygon RandomPhoto(Dice& dice) {
    const PointF center{dice.Between(0, 400), dice.Between(0, 400)};
    const float halfWidth = dice.Between(20, 70);
    const float halfHeight = dice.Between(20, 70);
    const float angle = dice.Between(0, 360);
    PhotoPolygon polygon{PointF{center.x - halfWidth, center.y - halfHeight},
                         PointF{center.x, center.y - halfHeight},
                         PointF{center.x + halfWidth, center.y - halfHeight},
                         PointF{center.x + halfWidth, center.y + halfHeight},
                         PointF{center.x - halfWidth, center.y + halfHeight}};
    for (PointF& point : polygon) {
        point = RotatePoint(angle, point, center);
    }
    return polygon;
}

}  // namespace

TEST(ShuffleNeverReordersPhotosThatAreNotDragged) {
    Dice dice(20261127);
    int violations = 0;
    int sunk = 0;
    int slides = 0;
    for (int scene = 0; scene < 400; ++scene) {
        PhotoStack stack;
        std::vector<PhotoPolygon> polygons;
        const int count = 3 + dice.Below(28);
        for (PhotoId id = 0; id < count; ++id) {
            polygons.push_back(RandomPhoto(dice));
            stack.Add(id, polygons.back());
        }
        for (int drag = 0; drag < 6; ++drag) {
            const PhotoId dragged = dice.Below(count);
            std::vector<int> before;
            for (PhotoId id = 0; id < count; ++id) {
                before.push_back(stack.OrderOf(id));
            }
            stack.BeginShuffle(dragged);
            for (int step = 0; step < 25; ++step) {
                polygons[dragged] = RandomPhoto(dice);
                stack.SetPolygon(dragged, polygons[dragged]);
                if (stack.UpdateShuffle()) {
                    ++slides;
                }
                for (PhotoId a = 0; a < count; ++a) {
                    if (a == dragged) {
                        continue;
                    }
                    // The dragged photo only ever climbs.
                    if (before[dragged] > before[a] && stack.OrderOf(dragged) < stack.OrderOf(a)) {
                        ++sunk;
                    }
                    for (PhotoId b = a + 1; b < count; ++b) {
                        if (b != dragged && PolygonsIntersect(polygons[a], polygons[b]) &&
                            (before[a] < before[b]) != (stack.OrderOf(a) < stack.OrderOf(b))) {
                            ++violations;
                        }
                    }
                }
            }
            stack.EndShuffle();
        }
    }
    CHECK(slides > 1000);  // otherwise the scenes do not exercise shuffling
    CHECK(sunk == 0);
    CHECK(violations == 0);
    if (violations != 0 || sunk != 0) {
        std::printf("  %d slide(s), %d reordered pair(s), %d sunk\n", slides, violations, sunk);
    }
}

TEST(ShuffleEndStopsTracking) {
    PhotoStack stack;
    stack.Add(1, Square(0));
    stack.Add(2, Square(5));
    stack.BeginShuffle(1);
    stack.SetPolygon(1, Square(kFarAway));
    stack.UpdateShuffle();
    stack.EndShuffle();
    stack.SetPolygon(1, Square(5));
    CHECK(!stack.UpdateShuffle());
    CHECK((stack.TopToBottom() == std::vector<PhotoId>{2, 1}));
}

TEST(RemovingPhotoDuringShuffleIsSafe) {
    PhotoStack stack;
    stack.Add(1, Square(0));
    stack.Add(2, Square(5));
    stack.BeginShuffle(1);
    stack.Remove(2);
    stack.SetPolygon(1, Square(kFarAway));
    CHECK(!stack.UpdateShuffle());
    stack.Remove(1);
    CHECK(!stack.UpdateShuffle());
}

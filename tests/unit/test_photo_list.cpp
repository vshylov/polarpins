// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <cmath>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include "core/ini_document.hpp"
#include "core/photo_layout.hpp"
#include "core/photo_list.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

// The photo itself, without its shadow.
float WidthOf(const SizedPhoto& photo) {
    return ComputePhotoSize(photo.placement.sideLength, photo.style, photo.pictureAspect).width;
}

float HeightOf(const SizedPhoto& photo) {
    return ComputePhotoSize(photo.placement.sideLength, photo.style, photo.pictureAspect).height;
}

SizedPhoto MakePhoto(float side, float aspect) {
    SizedPhoto photo;
    photo.placement.sideLength = side;
    photo.placement.maxSideLength = 480;
    photo.pictureAspect = aspect;
    return photo;
}

// A photo as its list has it: the caption tells whose record it is.
PhotoRecord Listed(PhotoId id, const wchar_t* caption = L"of the list") {
    PhotoRecord record;
    record.id = id;
    record.pictureFile = PhotoIdString(id) + L".jpg";
    record.style.text = caption;
    return record;
}

// The same photo as the desk has it once it has a window.
PhotoRecord OnTheDesk(PhotoId id) {
    return Listed(id, L"of the desk");
}

std::vector<PhotoId> IdsOf(const std::vector<PhotoRecord>& records) {
    std::vector<PhotoId> ids;
    for (const PhotoRecord& record : records) {
        ids.push_back(record.id);
    }
    return ids;
}

using Ids = std::vector<PhotoId>;

}  // namespace

TEST(MoveInListPlacesAfterTarget) {
    const std::vector<PhotoId> list{1, 2, 3, 4, 5};
    const std::vector<PhotoId> moved{1, 2};
    CHECK((MoveInList(list, moved, 3, true) == std::vector<PhotoId>{3, 4, 1, 2, 5}));
}

TEST(MoveInListPlacesBeforeTarget) {
    const std::vector<PhotoId> list{1, 2, 3, 4, 5};
    const std::vector<PhotoId> moved{4, 5};
    CHECK((MoveInList(list, moved, 0, false) == std::vector<PhotoId>{4, 5, 1, 2, 3}));
}

TEST(MoveInListGathersScatteredPhotos) {
    const std::vector<PhotoId> list{1, 2, 3, 4, 5};
    const std::vector<PhotoId> moved{1, 3, 5};
    CHECK((MoveInList(list, moved, 3, false) == std::vector<PhotoId>{2, 1, 3, 5, 4}));
}

TEST(MoveNextToTileCountsOnlyPhotosWithATile) {
    // Photos 2 and 4 could not be loaded, so the Photo Manager has tiles for 1, 3, 5.
    const std::vector<PhotoId> list{1, 2, 3, 4, 5};
    const auto hasTile = [](PhotoId id) { return id != 2 && id != 4; };
    CHECK((MoveNextToTile(list, std::vector<PhotoId>{1}, 1, true, hasTile) ==
           std::vector<PhotoId>{2, 3, 1, 4, 5}));
    CHECK((MoveNextToTile(list, std::vector<PhotoId>{5}, 0, false, hasTile) ==
           std::vector<PhotoId>{5, 1, 2, 3, 4}));
    CHECK((MoveNextToTile(list, std::vector<PhotoId>{1}, 2, false, hasTile) ==
           std::vector<PhotoId>{2, 3, 4, 1, 5}));
}

TEST(MoveNextToTileNeedsATileThere) {
    const std::vector<PhotoId> list{1, 2, 3};
    const std::vector<PhotoId> moved{1};
    const auto hasTile = [](PhotoId id) { return id != 3; };
    CHECK(!MoveNextToTile(list, moved, 2, false, hasTile).has_value());
    CHECK(!MoveNextToTile(list, moved, -1, false, hasTile).has_value());
    CHECK(!MoveNextToTile({}, moved, 0, false, hasTile).has_value());
}

TEST(CanDropRejectsDropsThatChangeNothing) {
    const std::vector<PhotoId> list{1, 2, 3, 4, 5};
    const std::vector<PhotoId> moved{2, 3};
    CHECK(!CanDropInList(list, moved, 0, true));   // right after the left neighbor
    CHECK(!CanDropInList(list, moved, 3, false));  // right before the right neighbor
    CHECK(!CanDropInList(list, moved, 1, false));  // onto itself
    CHECK(!CanDropInList(list, moved, 2, true));
    CHECK(CanDropInList(list, moved, 0, false));
    CHECK(CanDropInList(list, moved, 3, true));
    CHECK(CanDropInList(list, moved, 4, true));
}

TEST(CanDropAllowsGatheringScatteredPhotos) {
    const std::vector<PhotoId> list{1, 2, 3, 4};
    const std::vector<PhotoId> moved{1, 3};
    CHECK(CanDropInList(list, moved, 0, false));
}

TEST(OrderByListKeepsUnknownRecordsLast) {
    std::vector<PhotoRecord> records(3);
    records[0].id = 7;
    records[1].id = 8;
    records[2].id = 9;
    const std::vector<PhotoId> list{9, 7};
    const std::vector<PhotoRecord> sorted = OrderByList(records, list);
    CHECK(sorted[0].id == 9);
    CHECK(sorted[1].id == 7);
    CHECK(sorted[2].id == 8);
}

TEST(ListOrderFollowsSectionsNotDesktopOrder) {
    IniDocument ini;
    ini.Set(L"00003", L"OrderNum", L"0");
    ini.Set(L"00001", L"OrderNum", L"2");
    ini.Set(L"00002", L"OrderNum", L"1");
    const std::vector<PhotoRecord> records = ReadPhotoRecords(ini);
    CHECK(records[0].id == 3);  // bottom photo first
    CHECK(records[2].id == 1);
    CHECK((ListOrderOf(records) == std::vector<PhotoId>{3, 1, 2}));
}

TEST(WrittenRecordsKeepTheirListOrder) {
    std::vector<PhotoRecord> records(2);
    records[0].id = 5;
    records[0].order = 1;
    records[1].id = 2;
    records[1].order = 0;
    const std::vector<PhotoRecord> reread = ReadPhotoRecords(WritePhotoRecords(records));
    CHECK((ListOrderOf(reread) == std::vector<PhotoId>{5, 2}));
}

// A photo that is added while the program closes gets no window, which would put it on top
// of the others. Its record gets the order that says so.
TEST(OrderOnTopIsOneAboveTheHighest) {
    CHECK(OrderOnTopOf({}) == 0);
    std::vector<PhotoRecord> records(3);
    records[0].id = 1;
    records[0].order = 4;
    records[1].id = 2;
    records[1].order = 0;
    records[2].id = 3;
    records[2].order = 2;
    CHECK(OrderOnTopOf(records) == 5);

    // Read again, the photo with that order is the last one, which is the top one.
    PhotoRecord added;
    added.id = 9;
    added.order = OrderOnTopOf(records);
    records.insert(records.begin(), added);
    const std::vector<PhotoRecord> reread = ReadPhotoRecords(WritePhotoRecords(records));
    REQUIRE(reread.size() == 4);
    CHECK(reread.back().id == 9);

    // A list that someone else has made can have the largest number there is.
    records[2].order = std::numeric_limits<int>::max();
    CHECK(OrderOnTopOf(records) == std::numeric_limits<int>::max());
}

TEST(LostPhotoNeedsVisiblePartOnAWorkArea) {
    const std::vector<ScreenRect> areas{{0, 0, 1000, 800}};
    CHECK(!IsLostOffScreen({100, 100, 300, 300}, areas));
    CHECK(!IsLostOffScreen({-168, 100, 32, 300}, areas));  // exactly 32 pixels show
    CHECK(IsLostOffScreen({-200, 100, 31, 300}, areas));
    CHECK(IsLostOffScreen({2000, 100, 2200, 300}, areas));
    CHECK(IsLostOffScreen({100, 780, 300, 980}, areas));
}

TEST(MakeSameWidthMatchesLead) {
    std::vector<SizedPhoto> photos{MakePhoto(200, 1.3f), MakePhoto(300, 0.8f),
                                   MakePhoto(150, 1.0f)};
    const float lead = WidthOf(photos[0]);
    MakeSameWidth(photos, 0);
    CHECK_NEAR(WidthOf(photos[0]), lead, 0.01f);
    CHECK_NEAR(WidthOf(photos[1]), lead, 0.01f);
    CHECK_NEAR(WidthOf(photos[2]), lead, 0.01f);
}

// Two photos of one size look alike, whatever shadows they have. While the
// shadow was counted, the one with the wider shadow came out smaller.
TEST(MakeSameSizeDoesNotCountTheShadows) {
    for (const bool byWidth : {true, false}) {
        std::vector<SizedPhoto> photos{MakePhoto(200, 1.3f), MakePhoto(300, 0.8f)};
        photos[0].style.shadowWidth = 1;
        photos[1].style.shadowWidth = 10;
        photos[1].style.frameWidth = 3;
        const float lead = byWidth ? WidthOf(photos[0]) : HeightOf(photos[0]);
        if (byWidth) {
            MakeSameWidth(photos, 0);
        } else {
            MakeSameHeight(photos, 0);
        }
        for (const SizedPhoto& photo : photos) {
            // As the desktop shows them, turned so that no pixel rounds them.
            PhotoPlacement placement = photo.placement;
            placement.angle = 10;
            const RectF paper =
                ComputePhotoLayout(placement, photo.style, photo.pictureAspect, 1).backgroundRect;
            CHECK_FOR(std::abs((byWidth ? paper.width : paper.height) - lead) < 0.01f,
                      byWidth ? L"width" : L"height");
        }
    }
}

TEST(MakeSameHeightMatchesLead) {
    std::vector<SizedPhoto> photos{MakePhoto(200, 0.8f), MakePhoto(300, 1.4f)};
    const float lead = HeightOf(photos[0]);
    MakeSameHeight(photos, 0);
    CHECK_NEAR(HeightOf(photos[0]), lead, 0.01f);
    CHECK_NEAR(HeightOf(photos[1]), lead, 0.01f);
}

TEST(MakeSameWidthShrinksToThePhotoAtItsLimit) {
    std::vector<SizedPhoto> photos{MakePhoto(400, 1.0f), MakePhoto(200, 0.5f)};
    photos[1].placement.maxSideLength = 220;  // cannot grow to the lead's width
    MakeSameWidth(photos, 0);
    CHECK_NEAR(WidthOf(photos[0]), WidthOf(photos[1]), 0.01f);
    CHECK(photos[0].placement.sideLength < 400);
}

TEST(StyleWithOwnCaptionCopiesLookOnly) {
    PhotoStyle lead;
    lead.text = L"Lead";
    lead.frameWidth = 2;
    PhotoStyle own;
    own.text = L"Own";
    const PhotoStyle result = StyleWithOwnCaption(lead, own);
    CHECK(result.text == L"Own");
    CHECK(result.frameWidth == 2);
}

TEST(PhotosOfAProfileWaitForTheirPicturesInTheOrderOfTheList) {
    PhotoList list;
    CHECK(list.order().empty() && list.waitingCount() == 0 && list.shownCount() == 0);
    CHECK(list.All().empty());

    const std::vector<PhotoRecord> profile{Listed(1), Listed(2), Listed(3)};
    list.Reset(profile, {3, 1, 2});
    CHECK(list.order() == (Ids{3, 1, 2}));
    CHECK(list.waitingCount() == 3 && list.shownCount() == 0);
    // Saved before one picture has been read, the list is the one that was read.
    CHECK(IdsOf(list.All()) == (Ids{3, 1, 2}));
    // None of them has a window, and what is asked of a photo with a window finds none.
    CHECK(!list.IsShown(1) && !list.IsShown(9));
    CHECK(!list.ShownRecord(1).has_value() && !list.StyleOf(1).has_value());
    CHECK(list.ShownRecords().empty() && list.TopToBottom().empty());
}

// A photo with a window is changed where it is shown: what the window writes into the record
// that it was given is what the list has, and what is saved.
TEST(PhotoWithAWindowIsSavedAsItsWindowHasIt) {
    PhotoList list;
    const std::vector<PhotoRecord> profile{Listed(1), Listed(2), Listed(3)};
    list.Reset(profile, {3, 1, 2});
    PhotoRecord& ofTheWindow = list.Show(OnTheDesk(1));
    CHECK(list.IsShown(1) && !list.IsShown(2));
    CHECK(list.waitingCount() == 2 && list.shownCount() == 1);
    CHECK(list.order() == (Ids{3, 1, 2}));

    // The user drags the photo and types a caption.
    ofTheWindow.placement.centerX = 123;
    ofTheWindow.style.text = L"moved";
    const std::vector<PhotoRecord> all = list.All();
    REQUIRE(IdsOf(all) == (Ids{3, 1, 2}));
    // Once, and as its window has it.
    CHECK(all[0].style.text == L"of the list");
    CHECK(all[1].style.text == L"moved" && all[1].placement.centerX == 123);
    CHECK(all[2].style.text == L"of the list");
    REQUIRE(list.ShownRecord(1).has_value() && list.StyleOf(1).has_value());
    CHECK(list.ShownRecord(1)->placement.centerX == 123);
    CHECK(list.StyleOf(1)->text == L"moved");

    // Where the photos with a window lie, as they got their windows, for whoever puts a new
    // photo among them. A photo that waits lies nowhere yet.
    PhotoRecord third = OnTheDesk(3);
    third.placement.centerX = 77;
    third.monitor = {-1920, 0, 1920, 1080, 1.0f};
    list.Show(std::move(third));
    const std::vector<PhotoPlacement> placements = list.ShownPlacements();
    REQUIRE(placements.size() == 2);
    CHECK(placements[0].centerX == 123 && placements[1].centerX == 77);
    const std::vector<MonitorBounds> monitors = list.ShownMonitors();
    REQUIRE(monitors.size() == 2);
    CHECK(monitors[0] == ofTheWindow.monitor && monitors[1].x == -1920);
}

// A window keeps the record of its photo for as long as the photo is there, whatever comes to
// the list and goes from it meanwhile.
TEST(RecordOfAPhotoStaysWhereItIsWhileOthersComeAndGo) {
    PhotoList list;
    PhotoRecord& first = list.Show(OnTheDesk(1));
    const PhotoRecord* const place = &first;
    for (PhotoId id = 2; id <= 200; ++id) {
        list.Show(OnTheDesk(id));
    }
    for (PhotoId id = 2; id <= 200; id += 2) {
        CHECK(list.Remove(id).has_value());
    }
    for (PhotoId id = 300; id < 400; ++id) {
        list.KeepWaiting(Listed(id));
    }
    list.SetOrder({5, 3, 1});
    list.BringToFront(3);
    first.style.text = L"still here";
    REQUIRE(list.StyleOf(1).has_value());
    CHECK(list.StyleOf(1)->text == L"still here");
    CHECK(&list.Show(OnTheDesk(1)) == place);  // shown again, it is the same photo
    CHECK(list.shownCount() == 100);
}

// A picture that cannot be read leaves its photo waiting for good. It stays in the list, at its
// place, and is there again when the picture can be read.
TEST(PhotoWhosePictureCannotBeReadStaysInTheList) {
    PhotoList list;
    const std::vector<PhotoRecord> profile{Listed(1), Listed(2), Listed(3)};
    list.Reset(profile, {1, 2, 3});
    list.Show(OnTheDesk(1));
    list.Show(OnTheDesk(3));
    CHECK(list.waitingCount() == 1);
    const std::vector<PhotoRecord> all = list.All();
    REQUIRE(IdsOf(all) == (Ids{1, 2, 3}));
    CHECK(all[0].style.text == L"of the desk");
    CHECK(all[1].pictureFile == L"00002.jpg");
    CHECK(all[1].style.text == L"of the list");
}

TEST(NewPhotoGoesToTheEndOfTheOrderAndOnTopOfTheOthers) {
    PhotoList list;
    const std::vector<PhotoRecord> profile{Listed(1), Listed(2)};
    list.Reset(profile, {2, 1});
    list.Show(OnTheDesk(7));
    CHECK(list.order() == (Ids{2, 1, 7}));
    list.Show(OnTheDesk(7));
    CHECK(list.order() == (Ids{2, 1, 7}));
    CHECK(list.waitingCount() == 2 && list.shownCount() == 1);
    list.Show(OnTheDesk(8));
    CHECK(list.TopToBottom() == (Ids{8, 7}));

    // The first photos of a new profile have their order before they are made.
    list.SetOrder({5, 6, 4});
    CHECK(list.waitingCount() == 2);  // the order alone
    list.Show(OnTheDesk(4));
    list.Show(OnTheDesk(5));
    CHECK(list.order() == (Ids{5, 6, 4}));
    // Those that the order does not name follow: with a window first, as they got it.
    CHECK(IdsOf(list.All()) == (Ids{5, 4, 7, 8, 1, 2}));
    CHECK(IdsOf(list.ShownRecords()) == (Ids{7, 8, 4, 5}));
}

// The photos with a window are counted from the bottom one up, whatever numbers their list
// had. A photo without a window keeps the number of its list.
TEST(PlaceOnTheDesktopIsCountedForThePhotosWithAWindow) {
    PhotoList list;
    std::vector<PhotoRecord> profile{Listed(1), Listed(2), Listed(3), Listed(4)};
    profile[0].order = 40;
    profile[1].order = 7;
    profile[2].order = 19;
    profile[3].order = 3;
    list.Reset(profile, {1, 2, 3, 4});
    for (const PhotoId id : {4, 2, 3}) {
        PhotoRecord record = Listed(id);
        record.order = 100 + id;  // not what counts
        list.Show(std::move(record));
    }
    const auto orders = [&list] {
        std::vector<int> orders;
        for (const PhotoRecord& record : list.All()) {
            orders.push_back(record.order);
        }
        return orders;
    };
    CHECK(orders() == (std::vector<int>{40, 1, 2, 0}));
    REQUIRE(list.ShownRecord(3).has_value());
    CHECK(list.ShownRecord(3)->order == 2);

    list.BringToFront(4);
    CHECK(list.TopToBottom() == (Ids{4, 3, 2}));
    CHECK(orders() == (std::vector<int>{40, 0, 1, 2}));
    list.SendToBack(3);
    CHECK(list.TopToBottom() == (Ids{4, 2, 3}));
    CHECK(orders() == (std::vector<int>{40, 1, 0, 2}));
}

TEST(DeletedPhotoLeavesTheListAndTheOthersCloseTheGap) {
    PhotoList list;
    const std::vector<PhotoRecord> profile{Listed(1), Listed(2), Listed(3), Listed(4)};
    list.Reset(profile, {1, 2, 3, 4});
    for (const PhotoId id : {1, 2, 3}) {
        list.Show(OnTheDesk(id));
    }
    const std::optional<PhotoRecord> removed = list.Remove(2);
    REQUIRE(removed.has_value());
    // As it was, for whoever deletes its files.
    CHECK(removed->id == 2 && removed->order == 1 && removed->style.text == L"of the desk");
    CHECK(list.order() == (Ids{1, 3, 4}));
    CHECK(IdsOf(list.All()) == (Ids{1, 3, 4}));
    CHECK(!list.IsShown(2) && list.shownCount() == 2 && list.waitingCount() == 1);
    CHECK(list.TopToBottom() == (Ids{3, 1}));
    REQUIRE(list.ShownRecord(3).has_value());
    CHECK(list.ShownRecord(3)->order == 1);
    CHECK(!list.Remove(2).has_value());
    CHECK(!list.Remove(9).has_value());

    // A photo that is taken out of the list while it waits is not saved either.
    const std::optional<PhotoRecord> waiting = list.Remove(4);
    REQUIRE(waiting.has_value());
    CHECK(waiting->id == 4 && waiting->style.text == L"of the list");
    CHECK(list.waitingCount() == 0);
    CHECK(IdsOf(list.All()) == (Ids{1, 3}));
}

// The Photo Manager shows the photos of a profile in their places at once, and each gets its
// window on the desktop later, from the bottom one of the stack to the top one.
TEST(PhotosHaveTheirTilesWhileTheirPicturesAreStillRead) {
    PhotoList list;
    CHECK(list.Tiles().empty());
    const std::vector<PhotoRecord> profile{Listed(1), Listed(2), Listed(3)};
    list.Reset(profile, {3, 1, 2});
    const auto tiles = [&list] {
        std::wstring text;
        for (const PhotoTile& tile : list.Tiles()) {
            text += std::to_wstring(tile.id) + (tile.loading ? L"? " : L" ");
        }
        return text;
    };
    CHECK(tiles() == L"3? 1? 2? ");
    REQUIRE(!list.Tiles().empty());
    CHECK(list.Tiles()[0].caption == L"of the list");

    list.Show(OnTheDesk(1));
    CHECK(tiles() == L"3? 1 2? ");
    CHECK(list.Tiles()[1].caption == L"of the desk");
    // The picture of the third cannot be read: it loses its tile, and nothing else.
    list.GiveUpLoading(3);
    CHECK(tiles() == L"1 2? ");
    CHECK(list.waitingCount() == 2);
    CHECK(IdsOf(list.All()) == (Ids{3, 1, 2}));
    list.Show(OnTheDesk(2));
    CHECK(tiles() == L"1 2 ");

    // Said of a photo with a window, or of none, it changes nothing.
    list.GiveUpLoading(1);
    list.GiveUpLoading(77);
    CHECK(tiles() == L"1 2 " && list.waitingCount() == 1);
    // A photo that is being added has no tile until its picture is in the profile, though the
    // order may name it already.
    list.SetOrder({3, 50, 1, 2});
    CHECK(tiles() == L"1 2 ");
    list.Show(OnTheDesk(50));
    CHECK(tiles() == L"50 1 2 ");
    // One that was kept for the next start gets none either.
    list.KeepWaiting(Listed(60));
    list.SetOrder({60, 1, 2, 50});
    CHECK(tiles() == L"1 2 50 ");
    // A restored profile begins anew.
    list.Reset(profile, {1, 2, 3});
    CHECK(tiles() == L"1? 2? 3? ");
}

TEST(PhotosMoveInTheListNextToATile) {
    PhotoList list;
    const std::vector<PhotoRecord> profile{Listed(1), Listed(2), Listed(3), Listed(4)};
    list.Reset(profile, {1, 2, 3, 4});
    // The picture of the second cannot be read, so the Photo Manager shows 1, 3 and 4. That of
    // the third is still being read.
    list.GiveUpLoading(2);
    for (const PhotoId id : {1, 4}) {
        list.Show(OnTheDesk(id));
    }

    // Before the second tile.
    const Ids moved{4};
    CHECK(list.MoveNextToTile(moved, 1, false));
    CHECK(list.order() == (Ids{1, 2, 4, 3}));
    // After the last one.
    const Ids first{1};
    CHECK(list.MoveNextToTile(first, 2, true));
    CHECK(list.order() == (Ids{2, 4, 3, 1}));

    // No tile is there: nothing has changed.
    CHECK(!list.MoveNextToTile(first, 3, false));
    CHECK(!list.MoveNextToTile(first, -1, true));
    CHECK(list.order() == (Ids{2, 4, 3, 1}));
    // The photo that waits kept its record, and the order on the desktop is another matter.
    CHECK(IdsOf(list.All()) == (Ids{2, 4, 3, 1}));
    CHECK(list.TopToBottom() == (Ids{4, 1}));
}

// A photo that was added while the program was closing gets no window, and the order does not
// name it. It is saved after the photos of the order.
TEST(PhotoThatGetsNoWindowIsSavedAfterThoseOfTheOrder) {
    PhotoList list;
    const std::vector<PhotoRecord> profile{Listed(1), Listed(2)};
    list.Reset(profile, {2, 1});
    list.Show(OnTheDesk(1));
    list.KeepWaiting(Listed(9));
    list.KeepWaiting(Listed(8));
    CHECK(list.waitingCount() == 3);
    CHECK(list.order() == (Ids{2, 1}));
    CHECK(IdsOf(list.All()) == (Ids{2, 1, 8, 9}));

    // Kept again, it has the record that came last.
    list.KeepWaiting(Listed(9, L"later"));
    CHECK(list.waitingCount() == 3);
    const std::vector<PhotoRecord> all = list.All();
    REQUIRE(!all.empty());
    CHECK(all.back().style.text == L"later");

    // A photo with a window is saved as its window has it, whatever else is said of it.
    list.KeepWaiting(Listed(1, L"not this"));
    CHECK(list.IsShown(1) && list.shownCount() == 1 && list.waitingCount() == 3);
    REQUIRE(list.StyleOf(1).has_value());
    CHECK(list.StyleOf(1)->text == L"of the desk");
}

// When a backup replaces the photos, whoever shows them has taken their windows away before the
// list is told. The list forgets all of them either way, with their places on the desktop.
TEST(ListOfARestoredProfileForgetsThePhotosOfBefore) {
    PhotoList list;
    const std::vector<PhotoRecord> before{Listed(1), Listed(2), Listed(3)};
    list.Reset(before, {1, 2, 3});
    list.Show(OnTheDesk(1));
    list.Show(OnTheDesk(2));
    list.KeepWaiting(Listed(9));
    CHECK(list.Remove(1).has_value());

    const std::vector<PhotoRecord> restored{Listed(21), Listed(22)};
    list.Reset(restored, {22, 21});
    CHECK(list.order() == (Ids{22, 21}));
    CHECK(list.waitingCount() == 2 && list.shownCount() == 0);
    CHECK(!list.IsShown(2) && list.ShownRecords().empty());
    CHECK(list.TopToBottom().empty());
    CHECK(IdsOf(list.All()) == (Ids{22, 21}));
    // A photo that was being added meanwhile joins the restored ones, at the bottom of a
    // desktop that has no other photo yet.
    list.Show(OnTheDesk(30));
    CHECK(IdsOf(list.All()) == (Ids{22, 21, 30}));
    REQUIRE(list.ShownRecord(30).has_value());
    CHECK(list.ShownRecord(30)->order == 0);
}

// A photo that is pulled out from under another and pushed back lies on it: the list has the
// stack of the photos with a window, and is told their outlines.
TEST(PhotosOfTheListAreShuffledByTheirOutlines) {
    const auto square = [](float centerX) {
        const float left = centerX - 10;
        const float right = centerX + 10;
        return PhotoPolygon{PointF{left, -10}, PointF{centerX, -10}, PointF{right, -10},
                            PointF{right, 10}, PointF{left, 10}};
    };
    PhotoList list;
    list.Show(OnTheDesk(1));
    list.Show(OnTheDesk(2));
    list.SetOutline(1, square(0));
    list.SetOutline(2, square(5));
    CHECK(list.TopToBottom() == (Ids{2, 1}));

    list.BeginShuffle(1);
    list.SetOutline(1, square(1000));
    CHECK(!list.UpdateShuffle());
    list.SetOutline(1, square(0));
    CHECK(list.UpdateShuffle());
    CHECK(list.TopToBottom() == (Ids{1, 2}));
    list.EndShuffle();
    // The drag is over: the outline of a photo that changes later shuffles nothing.
    list.BringToFront(2);
    list.SetOutline(1, square(1000));
    list.SetOutline(1, square(0));
    CHECK(!list.UpdateShuffle());
    CHECK(list.TopToBottom() == (Ids{2, 1}));
}

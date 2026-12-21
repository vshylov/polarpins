# 0069. Photos have their tiles in the Photo Manager while they are still loading

Accepted, 2026-12. The owner had asked for it on 2026-12-15 together with
[0068](0068-the-photo-manager-is-filled-before-it-shows.md), for the restoring of a backup.

## Context

The Photo Manager listed the photos that had a window on the desktop. The photos of a profile get
their windows one after another, from the bottom one of the stack to the top one, so that each new
window lands on top. The Photo Manager has an order of its own, so each photo that came pushed its
tile in somewhere among the others.

Whoever restored a backup with the Photo Manager open saw it empty at first, and then every tile
move for as long as photos came. With the 153 photos of the owner's profile the list changed its
length 47 times in 1.4 s, and was painted anew each time. With the windows of the photos, which
that measurement did not have, it takes longer. The same is to be seen when the window is opened
while the program is still starting.

## Decision

- **The Photo Manager has a tile for every photo from the moment that the list has its record,**
  at its place and with its caption (`PhotoList::Tiles`). Until the photo has its window, the tile
  has the sign of a picture.
- **A tile whose photo is still loading cannot be selected.** The list asks before it selects an
  item (`LVN_ITEMCHANGING`), and the window says no.
- **If the picture cannot be read, the tile goes.** The photo stays in `photos.ini`, as before.
- **The thumbnail is asked for when the photo is there.** The thumbnail of a restored photo is made
  with it, and one of its number from before may be of another picture.
- **The results of the loader are handled for 30 ms at a time, also while no input waits,** and
  those for photos that are there go before new photos. With the tiles alone, photo after photo
  came onto the desktop while their tiles kept the sign: drawing them took as long as reading
  them, up to 2 s of results waited at once, and the message that tells the Photo Manager waited
  behind them.

## Why not the alternatives

- **Tiles that can be selected, with the commands switched off for them.** Every place that takes
  the selection would have to sort them out: the commands, the photo that leads, dragging, the
  photos that come forward, the windows that open for a selection. One that forgets it gets a
  photo without a window.
- **Commands that work without a window.** Deleting or changing a photo while the loader reads its
  picture needs an order between the two that nothing else needs. It is a matter of seconds.
- **Reading the pictures in the order of the Photo Manager.** The tiles would come from the first
  to the last, but the windows have to be made from the bottom one up, and those that came early
  would wait for the others.
- **A tile that says that the picture cannot be read.** The Photo Manager never showed these
  photos, and nothing could be done with the tile but to delete the photo. That would be a new
  feature.

## Consequences

- With the 153 photos, each with its window, all the tiles are there at once. A thumbnail follows
  its photo by a tenth of a second and by at most a quarter, where it was up to 2.6 s without the
  last point ([what has been tried](../tried.md#the-photo-manager-while-a-backup-is-restored)).
  The whole takes 3.9 to 4.0 s instead of 3.7.
- `PhotoList` knows three kinds of photos: those with a window, those that are loading, and those
  that get no window anymore. What counts places in the Photo Manager counts tiles
  (`MoveNextToTile`).
- The number of photos in the status bar is right from the start.
- The tiles are there before the photos, so a test of the program that needs the photos has to
  wait for them in another way: `HasLoadedPhotos` in the smoke tests selects all and counts.
- New photos, also the five of the first start, get their tiles when their pictures are in the
  profile, as before. Until then they are in no list.

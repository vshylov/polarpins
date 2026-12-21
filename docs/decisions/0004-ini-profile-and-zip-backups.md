# 0004. An INI profile with a version, Zip backups, and strict orders

Accepted, 2026-11.

## Context

The profile holds copies of people's pictures, and nothing else has the list of photos. A crash at
the wrong moment, a full disk or a damaged archive must not cost a photo. A restore removes the old
pictures, which cannot be undone.

## Decision

**The profile** is a folder with `options.ini`, `photos.ini` and the pictures
([architecture, section 10](../architecture.md#10-the-profile)). Both files have a format version.
Each is written to a temporary file, flushed, and then replaces the old one in one step.

**The list goes first.** A photo leaves `photos.ini` before its files are removed. When a change
gives a picture a new name, the new file comes first, then the list, then the removal of the old
file.

**A backup** is a Zip archive with the files of the profile under their own names, without the
thumbnails and `photos.ini.bak`. Pictures are stored without compression. The program has its own
reader and writer (`core/zip_format`). The reader also unpacks Deflate, so an archive that another
program has unpacked and packed again still works. Every name is checked before it is used, and
pictures get names of the program's own, so an archive cannot place a file anywhere else.

**A restore replaces the whole profile,** in this order:

1. Unpack everything to the `restore` folder, check every checksum, and flush it to the disk.
2. Ask. The question gives both numbers of photos, and says how many cannot be restored.
3. Give the photos new numbers and move their pictures beside the current ones.
4. Save `photos.ini`.
5. Remove the old files.

**While a backup is being saved,** removals are put off, and an edit of a picture is refused with an
explanation. The Crop Board keeps the edit.

## Why not the alternatives

- **Unpacking over the profile:** a damaged archive would be found halfway, with the old profile
  already gone.
- **Keeping the old numbers:** the new pictures would replace current ones before the list does.
- **Removing every picture that the list does not name:** a photo that is still loading or cannot be
  read could be taken for rubbish. Files are removed only by an explicit list of records.
- **Removing the temporary files that a program that was ended has left behind:** the owner chose
  on 2026-12-12 to leave them. A name that ends in `.tmp` does not tell: a picture that was added
  from a file `x.tmp` is `00012.tmp`. What is left of a pasted picture can be its only copy. And
  the next write of the same picture takes the place of such a file anyway. What was tried is in
  [tried.md](../tried.md#a-new-picture-is-on-disk-before-it-gets-its-name).
- **Putting off edits during a backup:** an edit can change the extension of a picture. A removal
  that was queued earlier could then delete the new file.
- **Compressing:** most pictures are compressed already. Only files such as BMP would gain much.
- **Keeping a copy of the replaced pictures:** this is not done, and the question warns of it. The
  safe way back is a backup made before.

## Consequences

- Every new step that writes or removes a file of the profile needs its place in these orders.
- A picture change can be asked for before the window has handled the one before it, as with two
  quick presses of Apply. `PhotoLoader` therefore follows the names itself and never gives a picture
  a name that it has had: the removal that is still to come would delete the new file. Knowing the
  newest name alone is not enough, as a change from JPEG to PNG and back shows.
- A picture that the program writes, or copies in place of another, is flushed to disk before it
  gets its name, as the lists are (`win::MoveFileOnceOnDisk`). Otherwise the order holds only
  while the power stays on: Windows can write the new name down seconds before what is in the
  file, and by then the old picture is replaced or removed. A thumbnail is not flushed, since
  it can be made again and there is one for every photo. Nor is a file that is being added: it
  takes no place of another, and whoever added it still has it.
- Replaced records stay in `abandoned_` until the program ends. The loader may hold an old picture
  open or make a thumbnail again, so their files are removed more than once.
- The switch waits while a menu of the program is open: what is chosen in the menu of a photo is
  done to that photo. The menu no longer runs inside the message handler of the photo's window
  (architecture, section 13), so closing the program, which cannot wait, destroys no window
  under its own handler.
- Raise `kProfileFormatVersion` when an older program would misread new files. From then on, older
  programs neither open such a profile nor restore a backup of it, so nobody can go back to them
  with that profile. A new key alone is no reason: an older program drops it when it saves. What the
  user sees is in [0010](0010-a-profile-that-cannot-be-read-or-saved.md).
- The order also has to hold when a step fails. If `photos.ini` cannot be written, as on a full
  disk, `AsyncFileWriter` holds back the removals after it and tries the list again. If the program
  ends before that works, those files stay, and so do the old list and its pictures. After a
  restore, this means that the old profile comes back and the restored pictures stay in `images`
  without a record. What the user sees is in
  [0010](0010-a-profile-that-cannot-be-read-or-saved.md).
- `options.ini` does not hold back any removals, because it does not name any pictures.
- `test_backup_archive.cpp` covers damaged archives, odd names, canceling and failed moves.
  `test_async_file_writer.cpp` and `test_profile_folder.cpp` cover failed writes, and files that
  cannot be read. The smoke tests restore a backup over a profile that is still loading, and over
  one whose list cannot be saved at first.

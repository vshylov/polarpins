# What goes into Partner Center

The fields of a submission of Polar Pins to the Microsoft Store, page by page, and what to put into
them. The texts that buyers read are in [listing](listing), one file for each language. How the
package is made is in [releasing.md](../../docs/releasing.md#the-package-for-the-microsoft-store).

The names of the fields and their limits are those of the
[documentation of Microsoft](https://learn.microsoft.com/en-us/windows/apps/publish/publish-your-app/msix/create-app-submission)
in 2026-12. The owner filled them in on 2026-12-29, and sent the submission for certification late
that day, when Partner Center showed all six of its pages as complete: "Pricing and availability",
"Properties", "Age ratings", "Packages", "Store listings" and "Submission options". Where Partner
Center had a field in another place or with another limit than this document had before, the part
about the field says so.

## Pricing and availability

| Field | Value |
| --- | --- |
| Base price | 4.99 USD, for every market. The owner chose it on 2026-12-29. Why the copy has a price at all is in [decision 0102](../../docs/decisions/0102-the-copy-in-the-store-has-a-small-price-and-is-under-the-gpl.md). |
| Free trial | No free trial. The copy on the site is free, and a trial that ends would need code of its own in the program. |

A paid product needs a [tax profile and a payment profile](#tax-and-payment-profiles) first.

The price is a first one. A price is changed with a submission of its own, without a new package,
and Partner Center shows how many of those who saw the page bought the program: look at that after
a month or two. This is what spoke for 4.99 USD on 2026-12-29, in the Store for the United States:

- **Every neighbor is free.** The first ten results for "desktop photo frame" and for "photos on
  desktop widget" were all free. A reader who compares turns away from any price, so 2.99 USD would
  win few of them over, and it would need two thirds more buyers than 4.99 to bring the same.
- **Free programs cost more there.** Paint.NET and Krita cost 14.99 USD and Files 9.99, and all
  three are free on their own sites, as Polar Pins is. Whoever buys such a copy pays for the Store
  that installs it and keeps it up to date, and for the work.
- **Not 9.99 USD.** Those three are known to many, and Polar Pins has no ratings yet.

## Tax and payment profiles

They belong to the account, not to a submission, and are in "Account settings", under "Payout and
tax profile assignment". The owner made them in 2026-12. The forms do not say what is wrong with
them, so this is what they wanted:

1. **The tax profile comes first.** At its end stands the form W-8BEN as a PDF file. Read its line
   10 before signing it. The first time it had "Independent Personal Services" there, without an
   article and a rate, though royalties under a tax treaty had been entered.
   [Another developer](https://learn.microsoft.com/en-us/answers/questions/6058021/microsoft-store-w-8ben-tax-treaty-mismatch-and-eng)
   got the same. Opened again with "Edit", the profile had nothing under "Treaty Benefits". Filled
   in once more, the line was right: the article, the rate, and "Other Copyright Royalties".
2. **The payment profile** wants "Taxpayer identification number" as the "Tax ID Type". With "Not
   VAT Registered" the form failed in two browsers with "Sorry, we are having technical problems",
   and saved nothing. The name of the account is spelled as the bank has it.
3. **The payment profile is assigned twice,** to the earning type "Sell" and to "AdsRevenue", though
   the program shows no ads. "Submit" is gray until both have a profile and a currency.

While Microsoft validates a profile, which it says can take 48 hours, the profile can be neither
selected nor edited. Nothing of these forms belongs in the repository: no numbers, no PDF file and
no picture of them.

## Properties

| Field | Value |
| --- | --- |
| Category | Personalization, Wallpaper + lock screens. The Store has none that fits better. |
| Secondary category | Photo + video |
| Does it access, collect or transmit personal information? | Yes. The photos are that, though they never leave the computer, and policy 10.5.1 asks every desktop program for a privacy policy. |
| Privacy policy URL | `https://polarpins.com/privacy/` |
| Website | `https://polarpins.com/` |
| Support contact info | `support@polarpins.com`, so that a buyer needs no account at GitHub. The Store shows it to everyone, so no private mail address. How the mail reaches the owner, and what an answer shows, is in [website.md](../../docs/website.md#mail). |
| Phone number and address, under "Support info" | Empty. An individual [may leave them out](https://learn.microsoft.com/en-us/windows/apps/publish/publish-your-app/msix/support-info), and Microsoft has both from the account. |
| Minimum hardware | Empty. On a touch screen, fingers move, turn, resize and shuffle photos, too. Without an item that is named here, a buyer [may be warned and cannot rate the program](https://learn.microsoft.com/en-us/windows/apps/publish/publish-your-app/msix/system-requirements) on that computer. |
| Recommended hardware | Mouse. |

Product declarations:

| Declaration | Checked | Why |
| --- | --- | --- |
| Purchases without the commerce system of the Store | No | Nothing can be bought in the program. |
| Tested to meet accessibility guidelines | No | Not all of what Microsoft asks for has been tried. |
| Can be installed to alternate drives | Yes, as it comes | |
| Windows can include its data in automatic backups to OneDrive | **No.** It comes checked | The privacy page says that the photos stay on the computer. |
| Customers can use Windows 10/11 features to record and broadcast clips of this product | No | It is for the category Games alone: under any other it [has no effect](https://learn.microsoft.com/en-us/windows/apps/publish/publish-your-app/msix/product-declarations), and Partner Center warns about it. |
| Pen and ink input | No | |
| Generative AI features | No | The program makes no pictures or texts. |

## Age ratings

The category for a program that is no game, and "No" to every question about violence, fear, sex,
language, drugs and gambling. Users cannot talk to each other or share anything through Polar Pins,
it does not know where they are, and nothing can be bought in it. It opens links to other sites in
the browser and shows no pages of the web itself.

The rating service IARC gets the publisher display name and the mail address of the account.

## Packages

| Field | Value |
| --- | --- |
| Package | `dist\polarpins-X.Y.Z-x64.msix` of the release that is sent, the first time 1.0.1. `tools/make_package.ps1` makes it of the published release, as [releasing.md](../../docs/releasing.md#the-package-for-the-microsoft-store) says. It is not in the repository, and it is not signed: the Store signs what it accepts. What was tried with such a package is in [tried.md](../../docs/tried.md#a-package-for-the-microsoft-store). |
| Device family availability | Windows 10/11 Desktop alone. Partner Center checks it by itself once it has taken the package: the manifest names no other family. |
| Let Microsoft decide whether to make this app available to any future device families | As it comes, checked. |

Partner Center lists `.msix` among the
[files that it takes](https://learn.microsoft.com/en-us/windows/apps/publish/publish-your-app/msix/upload-app-packages),
and recommends an `.msixupload` file, which Visual Studio makes. A package that it refuses has to
be removed there with "Delete", made again and uploaded again: its message says what is wrong, and
the page cannot be saved before. On 2026-12-29 it refused a package of the program of 1.0.0 whose
manifest named Windows 10 version 1703 as the oldest, and took one that named version 1809
([decision 0123](../../docs/decisions/0123-the-copy-in-the-store-needs-windows-10-version-1809.md)).
That one was of 1.0.0 too. The owner put the package of 1.0.1 in its place the same day, and
Partner Center showed it as "Validated": a submission has the package of the release that is
sent, and no other.

It also warns that the restricted capability `runFullTrust` needs approval. That is what the text
under [Submission options](#restricted-capabilities-runfulltrust) is for. While the page has no
valid package, no device family is checked.

## Store listings

Policy 10.7 asks for a description in every language that the package names, so there are 14.
The owner approved the English and the Russian one on 2026-12-22. An AI model translated the others,
with the names that the program and its help have in each language. The owner, a native speaker of
Ukrainian, read the Ukrainian one on 2026-12-28, and no native speaker has read the other eleven.
After a change of one text, change them all: `python tools/check_repo.py` compares their
languages with those of the package, counts their lines, and knows the limits below.

Partner Center can export the listings as a CSV file and take it back filled in:
[Importing the listings](#importing-the-listings) says how.

| Field | Limit | Value |
| --- | --- | --- |
| Description | 10,000 characters, no addresses of sites | In the file of the language |
| Short description | 270 characters are shown | In the file of the language |
| Product features | 20, with 200 characters each | In the file of the language |
| Search terms | 7, with 30 characters each and 21 words in all, without words about the price. On 2026-12-29 Partner Center called them keywords, and named 40 characters as the limit. The check does not count the words: the language with the most has 20. | In the file of the language |
| Screenshots | 1 to 10, PNG, 1366 x 768 pixels or larger, captions up to 200 characters | Six, which `tools/make_store_screenshots.ps1` makes in `out\store-screenshots`. The number in the name of each is that of its caption in the file of the language. |
| App tile icon | PNG, 300 x 300 pixels | The icon of the program: the drawing `resources/icons/app/app-256.svg` at that size on a transparent ground, which Microsoft Edge renders as it does for `tools/make_icon.ps1`. Without it the Store takes a logo of the package, and the largest of those has 150 x 150 pixels. It is the same in every language. |
| Poster art, box art | PNG | None. Partner Center calls the logos optional. Its page says that the poster art is the main logo on Windows, and the documentation of Microsoft that both are for games. Each would need a picture of its own, and on 2026-12-29 the owner chose the icon alone. |
| What's new in this version | 1,500 characters | Empty the first time |
| Copyright and trademark info | | © 2026 Vladimir Shylov. Windows is a trademark of the Microsoft group of companies. |
| Developed by | | Vladimir Shylov |

### Additional license terms

Without a text here the Standard Application License Terms of the Store would hold, which give a
buyer less than the GPL does. It is the same in every language. From its third paragraph on it is
`NOTICE.txt` as it is, so that a buyer reads it before paying, and not behind a link to a file that
can change: `python tools/check_repo.py` compares the two.

```text
These terms apply instead of the Standard Application License Terms of the Microsoft Store. You may install and use Polar Pins on as many devices as you like.

The GNU General Public License, version 3, is at https://www.gnu.org/licenses/gpl-3.0.html and comes with the program as LICENSE.txt. The text below comes with it as NOTICE.txt. The source code of every version is at https://github.com/vshylov/polarpins under a tag with its number, such as v1.0.0.

Polar Pins
Copyright (C) 2026 Vladimir Shylov

Polar Pins is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, version 3 of the License only, with the additional permission and
terms below.

Polar Pins is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
Polar Pins, in LICENSE.txt. If not, see <https://www.gnu.org/licenses/>.

The source code is at https://github.com/vshylov/polarpins

This applies to the program and to everything in its repository, except the
parts by others that are listed at the end.


Additional permission under GNU GPL version 3 section 7
-------------------------------------------------------

If you convey this Program, or any covered work, linked or combined with any of
the parts by others listed below (or a modified version of them), containing
parts covered by the terms of their licenses, the licensors of this Program
grant you additional permission to convey the resulting work. The Corresponding
Source for such a combination need not include the source code of those parts.
Their own licenses still apply to them.


Additional terms under GNU GPL version 3 section 7
--------------------------------------------------

b) You must preserve the copyright notices of Polar Pins and the attribution to
   its author, Vladimir Shylov, in the material from Polar Pins, and in the
   Appropriate Legal Notices displayed by works containing it. In Polar Pins,
   they are in the section "License" of the help.

c) You must not misrepresent the origin of the material from Polar Pins.
   Modified versions must be marked in reasonable ways as different from the
   original version.

e) No rights are granted under trademark law to use the name Polar Pins or its
   icons. You may still say truthfully that a work is based on Polar Pins.


Parts by others
---------------

These are not covered by the license of Polar Pins, but by their own terms. The
README in the source code says more about them.

- The runtime libraries of Microsoft Visual C++, which are linked into the
  program, under the license terms of Microsoft Visual Studio.

- The Mona Lisa in the pictures of the help and on the site, photographed by
  C2RMF and retouched by Dcoetzee, from Wikimedia Commons, in the public domain.
```

### Importing the listings

A listing has 30 texts and seven pictures, and there are 14 of them, so they are not typed in.
"Export listings" on the page of the product gives a CSV file with a row for each field and a
column for each language, and "Import listings" takes it back. The owner did that on 2026-12-29:
[tried.md](../../docs/tried.md#the-listings-imported-into-partner-center) says how it went. The
scripts that fill the files are in `tools/store_listings`, and each says at its top what it
takes: `fill_listings.py` fills the export, `verify_listings.py` reads the result back in
another way, `make_picture_steps.py` and `verify_picture_steps.py` make and check the folders of
the small steps below, and `add_logo.py` adds the icon. None of them fills "What's new in this
version". The rules are those of the
[documentation of Microsoft](https://learn.microsoft.com/en-us/windows/apps/publish/publish-your-app/msix/import-and-export-store-listings),
but for the last one, which the first import taught.

- **Fill in the file that Partner Center exported,** and leave its columns "Field", "ID" and "Type"
  as they are. It is UTF-8 with a byte order mark. A text of several lines is one cell in quotation
  marks, with the line ends of Windows. The column "default" stays empty: every language has cells
  of its own.

  | Rows of the file | What goes into them |
  | --- | --- |
  | `Description`, `ShortDescription` | The parts of these names in the file of the language |
  | `Feature1` to `Feature12` | "Features" |
  | `SearchTerm1` to `SearchTerm7` | "Search terms" |
  | `DesktopScreenshot1` to `DesktopScreenshot6` | The pictures, each under its number |
  | `DesktopScreenshotCaption1` to `DesktopScreenshotCaption6` | "Screenshot captions" |
  | `StoreLogo300x300` | The App tile icon |
  | `DevStudio`, `CopyrightTrademarkInformation`, `AdditionalLicenseTerms` | "Developed by", the line about the copyright and the terms above, the same in every language |
  | `ReleaseNotes` | "What's new in this version" |

- **A new picture is named by its path from the folder that is imported, with the name of that
  folder in front,** such as `01-en-US/1.png`. "Import folder" takes the folder, which has the
  pictures and one `.csv` file. A file without new pictures goes in alone, with "Import .csv".
- **An empty cell of a text takes that text away** in Partner Center, and an empty cell of a
  picture leaves the picture that is there. So a file that is imported later repeats every text
  that went in before. A later export has an address of Partner Center in the cell of each picture
  that it holds, and takes the file back with these addresses in it.
- **Nothing is saved from a file with an error.** Partner Center says which cells it refused.
- **Import in small steps.** A folder with the file and all 84 pictures, 143 MB, was never taken:
  the site answered 403, and then refused every request from the owner's address until later that
  evening. What went in was one file with the texts, then the six pictures of one language at a
  time, 10 MB a folder, then the terms of the license, and the icon last. The file of a folder with
  pictures has the captions of its own language and of the languages before it, and none for a
  language whose pictures are not in yet.

## Submission options

| Field | Value |
| --- | --- |
| Publishing hold options | Don't publish this submission until I select Publish now. The site gets its link to the Store at the same time. |

### Restricted capabilities: runFullTrust

The field takes 504 characters, as the owner found on 2026-12-29, and the text has 487. A longer
one, of 677, also named the entry point of the manifest and the startup task, which the manifest
shows anyway.

```text
Polar Pins is a desktop program in C++ on the Windows API. runFullTrust lets its only executable, PolarPins.exe, run as the desktop application that it is.

It needs this to show each photo as a window on the desktop, under the windows of other programs, to show its icon in the notification area, and to read the picture files that the user chooses.

It runs with the rights of the user, never as an administrator. It installs no service or driver and has no code that uses the network.
```

## Additional testing information

On 2026-12-29 Partner Center had the notes for certification on a page of their own, "Additional
Testing Information" under "Supplemental info" in the menu of the product, and not among the
submission options. The page also asks for credentials, and gets none: the program has no account.

| Field | Value |
| --- | --- |
| Credentials | None |

### Notes for certification

The text has 1,648 characters. Which limit the field has was not looked up: it took the text.

```text
Thank you for testing Polar Pins. It needs no account, no network and no other software.

1. Start Polar Pins. It has no main window. The first time, five sample photos lie on the desktop in the middle of the main monitor, with the Photo Manager window below them. The photos are under all other windows: if you cannot see them, press Win+D.
2. Drag a photo to move it. Double-click it to show a grip that turns and resizes it. Right-click it for its menu.
3. The icon of Polar Pins is in the notification area near the clock, where Windows may hide it behind the arrow. A left click opens the Photo Manager. A right click opens a menu with "Add photos...", "Settings...", "Help..." and "Exit". Starting Polar Pins again while it runs opens the Photo Manager, too.
4. Closing the Photo Manager does not end the program. "Exit" in the menu of the icon does.

"Start with Windows" in the settings is off until the user turns it on. It uses the startup task of the package, which Windows lists among its startup apps.

Polar Pins keeps copies of the pictures in its app data folder and never changes the original files. Uninstalling it deletes the copies, as the description says.

Polar Pins is open source under the GNU GPL, version 3. Its publisher here is its only author and holds the copyright. The same program is free of charge on https://polarpins.com, which the description says, too.

In the Windows App Certification Kit the optional test "Blocked executables" names ShellExecuteW and cmd. ShellExecuteW opens the links of the help in the default browser. The other is three bytes inside a compressed picture: the program never starts cmd.
```

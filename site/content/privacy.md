+++
title = "Privacy"
description = "What Polar Pins stores, and what it sends."
+++

Vladimir Shylov makes Polar Pins and this site, and is the author that this page speaks of. For
questions about your data, or to have something deleted that the author has of you, write to
[support@polarpins.com](mailto:support@polarpins.com).

## The program

Polar Pins sends nothing to its author or to anyone else. It has no account, no telemetry and no
advertising, does not check for updates, and has no code that uses the network.

The installed program stores this on your computer, under your Windows account:

- **Your profile**, in `%APPDATA%\PolarPins`: copies of the pictures you add, where the photos are
  on the desktop, their captions and looks, and your settings. Your original files are never
  changed.
- **A log**, `PolarPins.log`, in the folder of your profile, and up to version 0.6.0 in that of the
  program. It is started anew every time Polar Pins starts. It says
  what the program did and what went wrong, with numbers but no pictures, captions or names of
  files.
- **A startup entry** in your part of the Windows registry, if you turn on “Start with Windows”.

The portable copy keeps the profile in the folder `Data` beside the program instead, and makes no
startup entry. Anyone who has that folder has your pictures.

The copy from the Microsoft Store keeps the profile, with the log, in the folder that Windows gives
it for its data, under `%LOCALAPPDATA%\Packages`. For “Start with Windows” it makes no entry in the
registry. It turns on a startup task, which Windows lists among its startup apps, in Settings and
in Task Manager, where you can turn it off as well.

A backup goes only to the file you choose, and it has your pictures in it. Keep it as safe as the
pictures themselves.

To remove everything, uninstall Polar Pins and then delete the folder of your profile. Of the
portable copy, delete the folder that you unpacked it into. When you uninstall the copy from the
Microsoft Store, Windows deletes its profile with it, and so the photos in it: back up the profile
first if you want to keep them.

## The Microsoft Store

The copy from the Microsoft Store is the same program, and it sends nothing either. But Microsoft
delivers it and its updates, and Windows tells Microsoft how apps from the Store are used and when
they fail, as far as its settings allow: see “Diagnostics & feedback” there. The
[privacy statement of Microsoft](https://www.microsoft.com/privacy/privacystatement) says what
Microsoft collects and what it does with it.

Microsoft shows the author a part of it, as it does for every app in the Store:

- **Numbers**: how many people got Polar Pins, installed it, use it and for how long, and
  uninstalled it. They come by day, country, kind of device, and version of Windows and of Polar
  Pins, and by the age group and gender that people have told Microsoft. No name and no address
  comes with them.
- **Failures**: where in the program it crashed or stopped answering, with the day, the country,
  the version of Windows and the model of the computer. For 30 days the author may also get the
  report that Windows made of the failure. Windows sends such a report only if you have chosen to
  send optional diagnostic data. It can hold some of what the program had in memory then, such as
  the name of a file or a part of a picture. The author deletes a report as soon as the failure is
  understood, and after 30 days at the latest.
- **Purchases**: you pay Microsoft, and it does not give the author your name or the details of
  your card or account. For each purchase and refund the author sees a number, the date, the price
  and the tax, whether it was paid by card, PayPal or in another way, and the country and, for the
  tax, the state, the city and the postal code.
- **Reviews**: what you write about Polar Pins in the Store, which everyone can read there, with
  the name that the Store shows for you. The author also sees your country, your versions of
  Windows and of Polar Pins, and what kind of computer you wrote it on.

The author uses this to find faults and to see where Polar Pins is used, and gives it to nobody.

## The help window

The pages of the help and their pictures are built into Polar Pins, and the program draws them
itself. The help connects to nothing. Links to other sites open in your browser.

## This site

This site sets no cookies, has no analytics and loads nothing from other sites. Its only script
shows the time and the date of your computer on the taskbar that two of its pages draw, and sends
nothing. It is hosted on Amazon Web Services, which handles your IP address in order to send you the
pages. The access logs of the site are turned off.

## Mail

Mail to [support@polarpins.com](mailto:support@polarpins.com), and to
[conduct@polarpins.com](mailto:conduct@polarpins.com), where problems with the conduct of others are
reported, is received by Amazon Web Services and forwarded to the author. A copy is kept there for
30 days and then deleted. The author uses your mail to answer you and to look into what you write,
and for nothing else.

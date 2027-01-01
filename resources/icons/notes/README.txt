The icons of the test programs and the tools: notes on a pin.

Drawn for Polar Pins. Only PolarPins.exe has a photo for its icon, so that it
is found at once among the other programs in the folder of the build. The
tests are on green paper, the tools on yellow paper:

unit-tests.svg         polarpins_tests              a flask
integration-tests.svg  polarpins_integration_tests  two pieces that fit
smoke-tests.svg        polarpins_smoke_tests        a flame
fuzz-targets.svg       polarpins_fuzz_*             a die
help-shots.svg         polarpins_help_shots         a camera
sandbox-session.svg    polarpins_sandbox_session    a castle of sand
icon-frames.svg        polarpins_icon_frames        a brush
probes.svg             polarpins_probe_*            a magnifying glass

paper-tests.svg and paper-tools.svg have the paper and the pin under them.

Each file has four drawings side by side: for 16, 20 and 24 px, where the
straight edges lie on the pixel grid, and a tilted one for 32 px and more. A
view in the file, such as #for-16, shows one of them alone.

tools\make_icon.ps1 renders the paper and what is on it with Microsoft Edge
and writes resources\notes\*.ico. After changing a drawing, run it with
-Name notes\* and look at out\icon\preview.png before committing the icons.

resources\note.rc gives a program its note, and polarpins_note in
CMakeLists.txt says which one. tools\check_repo.py refuses a program that
has none.

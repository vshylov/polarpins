<#
What session.ps1 needs of Windows: the windows of the program, the mouse, and pictures of the
screen. Only for Windows Sandbox: it moves the pointer, clicks, and changes the wallpaper and the
font of the menus.

Windows PowerShell compiles the class with C# 5.
#>
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

public static class Desk {
    delegate bool EnumProc(IntPtr window, IntPtr data);

    [StructLayout(LayoutKind.Sequential)]
    struct Rect { public int Left, Top, Right, Bottom; }

    [StructLayout(LayoutKind.Sequential)]
    struct Place { public int X, Y; }

    // NOTIFYICONIDENTIFIER
    [StructLayout(LayoutKind.Sequential)]
    struct IconId {
        public int Size;
        public IntPtr Window;
        public int Id;
        public Guid Name;
    }

    // LOGFONTW
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    struct LogFont {
        public int Height, Width, Escapement, Orientation, Weight;
        public byte Italic, Underline, StrikeOut, Script, OutPrecision, ClipPrecision, Quality;
        public byte PitchAndFamily;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string Face;
    }

    // NONCLIENTMETRICSW
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    struct Metrics {
        public int Size, BorderWidth, ScrollWidth, ScrollHeight, CaptionWidth, CaptionHeight;
        public LogFont CaptionFont;
        public int SmallCaptionWidth, SmallCaptionHeight;
        public LogFont SmallCaptionFont;
        public int MenuWidth, MenuHeight;
        public LogFont MenuFont, StatusFont, MessageFont;
        public int PaddedBorderWidth;
    }

    const string User = "user32.dll";
    [DllImport(User)] static extern bool EnumWindows(EnumProc proc, IntPtr data);
    [DllImport(User, CharSet = CharSet.Unicode)]
    static extern int GetClassNameW(IntPtr window, StringBuilder name, int size);
    [DllImport(User, CharSet = CharSet.Unicode)]
    static extern IntPtr FindWindowW(string name, string title);
    [DllImport(User)] static extern bool IsWindowVisible(IntPtr window);
    [DllImport(User)] static extern bool GetWindowRect(IntPtr window, out Rect rect);
    [DllImport(User)]
    static extern uint GetWindowThreadProcessId(IntPtr window, out uint process);
    [DllImport(User)]
    static extern bool PostMessageW(IntPtr window, uint message, IntPtr w, IntPtr l);
    [DllImport(User, CharSet = CharSet.Unicode)]
    static extern IntPtr SendMessageTimeoutW(IntPtr window, uint message, IntPtr w, string l,
                                             uint flags, uint wait, out IntPtr result);
    [DllImport(User)] static extern IntPtr GetForegroundWindow();
    [DllImport(User)]
    static extern bool SetWindowPos(IntPtr window, IntPtr after, int x, int y, int width,
                                    int height, uint flags);
    [DllImport(User)] static extern bool ShowWindow(IntPtr window, int command);
    [DllImport("kernel32.dll")] static extern IntPtr GetConsoleWindow();
    [DllImport(User)] static extern bool SetProcessDPIAware();
    [DllImport(User)] static extern bool SetCursorPos(int x, int y);
    [DllImport(User)] static extern bool GetCursorPos(out Place place);
    [DllImport(User)]
    static extern void mouse_event(uint flags, int x, int y, uint data, UIntPtr extra);
    [DllImport(User)]
    static extern void keybd_event(byte key, byte scan, uint flags, UIntPtr extra);
    [DllImport(User)] static extern int GetSystemMetrics(int index);
    [DllImport(User)] static extern IntPtr GetDC(IntPtr window);
    [DllImport(User)] static extern int ReleaseDC(IntPtr window, IntPtr dc);
    [DllImport("gdi32.dll")]
    static extern bool BitBlt(IntPtr to, int x, int y, int width, int height, IntPtr from,
                              int fromX, int fromY, uint operation);
    [DllImport(User, CharSet = CharSet.Unicode)]
    static extern bool SystemParametersInfoW(uint action, uint size, string value, uint flags);
    [DllImport(User, CharSet = CharSet.Unicode, EntryPoint = "SystemParametersInfoW")]
    static extern bool MetricsInfo(uint action, int size, ref Metrics value, uint flags);
    [DllImport(User, CharSet = CharSet.Unicode)]
    static extern IntPtr LoadImageW(IntPtr module, string name, uint type, int width, int height,
                                    uint flags);
    [DllImport(User)]
    static extern bool DrawIconEx(IntPtr dc, int x, int y, IntPtr icon, int width, int height,
                                  uint step, IntPtr brush, uint flags);
    [DllImport("shell32.dll")]
    static extern int Shell_NotifyIconGetRect(ref IconId id, out Rect rect);

    const string MainWindow = "PolarPins.Main";
    const int PointerSide = 64;  // 32 logical pixels at 200%
    static Metrics usual;
    static IntPtr pointer;

    public static void Start() {
        SetProcessDPIAware();
        ShowWindow(GetConsoleWindow(), 0);
        usual.Size = Marshal.SizeOf(typeof(Metrics));
        MetricsInfo(0x29, usual.Size, ref usual, 0);  // SPI_GETNONCLIENTMETRICS
        string arrow = Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.Windows),
            @"Cursors\aero_arrow.cur");
        // IMAGE_CURSOR and LR_LOADFROMFILE
        pointer = LoadImageW(IntPtr.Zero, arrow, 2, PointerSide, PointerSide, 0x10);
    }

    static string ClassOf(IntPtr window) {
        var name = new StringBuilder(256);
        GetClassNameW(window, name, name.Capacity);
        return name.ToString();
    }

    static bool Wait(int milliseconds, Func<bool> done) {
        for (int waited = 0; waited < milliseconds; waited += 50) {
            if (done()) {
                return true;
            }
            Thread.Sleep(50);
        }
        return done();
    }

    // --- Windows itself

    public static bool SetWallpaper(string file) {
        return SystemParametersInfoW(20, 0, file, 3);  // SPI_SETDESKWALLPAPER
    }

    // Tells every window that the culture is another one, for the clock of the taskbar.
    public static void TellCulture() {
        IntPtr result;
        SendMessageTimeoutW((IntPtr)0xFFFF, 0x1A, IntPtr.Zero, "intl", 2, 3000, out result);
    }

    // The menus are in the font of Windows, which in the sandbox lacks the letters of some
    // languages: see MenuFonts in tools/help_shots/main.cpp. Without a font it is the usual one.
    public static bool SetMenuFont(string family) {
        Metrics metrics = usual;
        if (!string.IsNullOrEmpty(family)) {
            metrics.MenuFont.Face = family;
        }
        return MetricsInfo(0x2A, metrics.Size, ref metrics, 0);  // SPI_SETNONCLIENTMETRICS
    }

    // After Explorer has started anew, the Start menu can lie over everything.
    public static void CloseStartMenu() {
        if (ClassOf(GetForegroundWindow()) == "Windows.UI.Core.CoreWindow") {
            keybd_event(27, 0, 0, UIntPtr.Zero);
            keybd_event(27, 0, 2, UIntPtr.Zero);
        }
    }

    // --- The program

    static int CountPhotos(int process) {
        int count = 0;
        EnumWindows((window, data) => {
            uint owner;
            GetWindowThreadProcessId(window, out owner);
            if (owner == process && IsWindowVisible(window) &&
                ClassOf(window) == "PolarPins.Photo") {
                ++count;
            }
            return true;
        }, IntPtr.Zero);
        return count;
    }

    public static void WaitForPhotos(int process, int count) {
        if (!Wait(20000, () => CountPhotos(process) == count)) {
            throw new Exception(CountPhotos(process) + " photos of " + count);
        }
    }

    // The Photo Manager, the Crop Board or the properties.
    public static IntPtr WaitForWindow(int process) {
        IntPtr found = IntPtr.Zero;
        Func<bool> look = () => {
            EnumWindows((window, data) => {
                uint owner;
                GetWindowThreadProcessId(window, out owner);
                string name = ClassOf(window);
                if (owner != process || !IsWindowVisible(window) ||
                    (name != "PolarPins.Sdi" && name != "PolarPins.Dialog")) {
                    return true;
                }
                found = window;
                return false;
            }, IntPtr.Zero);
            return found != IntPtr.Zero;
        };
        if (!Wait(8000, look)) {
            throw new Exception("A window of the program did not open");
        }
        return found;
    }

    public static void Post(int message, int w, int l) {
        PostMessageW(FindWindowW(MainWindow, null), (uint)message, (IntPtr)w, (IntPtr)l);
    }

    public static void MoveWindow(IntPtr window, int x, int y, int width, int height) {
        SetWindowPos(window, IntPtr.Zero, x, y, width, height, 0x14);
    }

    // With a click on its title bar. A window that opens in the background has a red button in
    // the taskbar.
    public static void BringToFront(IntPtr window) {
        Rect rect;
        GetWindowRect(window, out rect);
        Click((rect.Left + rect.Right) / 2, rect.Top + 30);
        if (!Wait(3000, () => GetForegroundWindow() == window)) {
            throw new Exception("A window did not come to the front");
        }
    }

    // Opens the menu of the icon near the clock with the message that the taskbar sends for a
    // click, and puts the pointer on its command "Add photos". With a real click, the hint with
    // the name of the icon lies on the menu for as long as it is open.
    public static void OpenMenuOfIcon(int message) {
        var id = new IconId();
        id.Size = Marshal.SizeOf(typeof(IconId));
        id.Window = FindWindowW(MainWindow, null);
        id.Id = 1;
        var icon = new Rect();
        if (!Wait(5000, () => Shell_NotifyIconGetRect(ref id, out icon) == 0 &&
                              icon.Right > icon.Left)) {
            throw new Exception("The taskbar does not show the icon");
        }
        // The menu stands on this point: at the top of the icon, it leaves the icon free.
        int x = (icon.Left + icon.Right) / 2;
        int y = (icon.Top + icon.Bottom) / 2 - 18;
        Post(message, y << 16 | x, 0x7B);  // WM_CONTEXTMENU
        IntPtr menu = IntPtr.Zero;
        if (!Wait(5000, () => {
            menu = FindWindowW("#32768", null);
            return menu != IntPtr.Zero && IsWindowVisible(menu);
        })) {
            throw new Exception("The menu of the icon did not open");
        }
        Rect rect;
        GetWindowRect(menu, out rect);
        MoveTo(rect.Left + 80, rect.Top + 83);
        MoveTo(rect.Left + 90, rect.Top + 83);
    }

    public static void CloseMenu() {
        Post(0x1F, 0, 0);  // WM_CANCELMODE
    }

    // --- The mouse

    static void Mouse(uint flags) {
        mouse_event(flags, 0, 0, 0, UIntPtr.Zero);
    }

    static void MoveTo(int x, int y) {
        SetCursorPos(x, y);
        Mouse(1);
        Thread.Sleep(30);
    }

    // Where the pointer touches nothing.
    public static void Rest() {
        MoveTo(GetSystemMetrics(0) / 2, 4);
    }

    public static void Click(int x, int y) {
        MoveTo(x - 6, y);
        MoveTo(x, y);
        Thread.Sleep(250);
        Mouse(2);
        Thread.Sleep(60);
        Mouse(4);
    }

    public static void DoubleClick(int x, int y) {
        MoveTo(x - 6, y);
        MoveTo(x, y);
        Thread.Sleep(250);
        for (int i = 0; i < 2; ++i) {
            Mouse(2);
            Thread.Sleep(40);
            Mouse(4);
            Thread.Sleep(60);
        }
    }

    // Leaves the button down, so that a picture shows what is dragged.
    public static void Drag(int x, int y, int toX, int toY) {
        const int Steps = 25;
        MoveTo(x - 60, y);
        MoveTo(x, y);
        Thread.Sleep(400);
        Mouse(2);
        Thread.Sleep(100);
        for (int i = 1; i <= Steps; ++i) {
            MoveTo(x + (toX - x) * i / Steps, y + (toY - y) * i / Steps);
        }
    }

    public static void Release() {
        Mouse(4);
        Thread.Sleep(200);
    }

    // --- Pictures

    static Bitmap Screen() {
        int width = GetSystemMetrics(0);
        int height = GetSystemMetrics(1);
        var picture = new Bitmap(width, height, PixelFormat.Format24bppRgb);
        using (Graphics graphics = Graphics.FromImage(picture)) {
            IntPtr dc = graphics.GetHdc();
            IntPtr screen = GetDC(IntPtr.Zero);
            BitBlt(dc, 0, 0, width, height, screen, 0, 0, 0x40CC0020);  // SRCCOPY | CAPTUREBLT
            ReleaseDC(IntPtr.Zero, screen);
            graphics.ReleaseHdc(dc);
        }
        return picture;
    }

    static byte[] BytesOf(Bitmap picture) {
        var all = new Rectangle(0, 0, picture.Width, picture.Height);
        BitmapData data = picture.LockBits(all, ImageLockMode.ReadOnly, picture.PixelFormat);
        var bytes = new byte[data.Stride * data.Height];
        Marshal.Copy(data.Scan0, bytes, 0, bytes.Length);
        picture.UnlockBits(data);
        return bytes;
    }

    static bool Same(byte[] a, byte[] b) {
        if (a == null || a.Length != b.Length) {
            return false;
        }
        for (int i = 0; i < a.Length; ++i) {
            if (a[i] != b[i]) {
                return false;
            }
        }
        return true;
    }

    // No picture of the screen has the pointer in it.
    static void DrawPointer(Bitmap picture) {
        Place place;
        GetCursorPos(out place);
        using (Graphics graphics = Graphics.FromImage(picture)) {
            IntPtr dc = graphics.GetHdc();
            DrawIconEx(dc, place.X, place.Y, pointer, PointerSide, PointerSide, 0, IntPtr.Zero, 3);
            graphics.ReleaseHdc(dc);
        }
    }

    // Saves the screen once it has stopped changing.
    public static void Save(string file, bool withPointer) {
        byte[] before = null;
        for (int i = 0; i < 20; ++i) {
            using (Bitmap picture = Screen()) {
                byte[] now = BytesOf(picture);
                if (Same(before, now)) {
                    if (withPointer) {
                        DrawPointer(picture);
                    }
                    picture.Save(file, ImageFormat.Png);
                    return;
                }
                before = now;
            }
            Thread.Sleep(250);
        }
        throw new Exception("The screen keeps changing");
    }
}
'@

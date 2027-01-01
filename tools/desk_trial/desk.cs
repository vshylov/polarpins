// Finds the windows of Polar Pins on a desktop, clicks and types as a person does, and writes down
// how the windows lie and what the screen shows. Loaded with Add-Type by session.ps1, in the
// session of Windows Sandbox, and by tools\watch_windows.ps1, which only calls what looks. So it
// is C# 5, as Windows PowerShell 5.1 compiles it.
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;

public static class Native {
    public delegate bool EnumProc(IntPtr window, IntPtr parameter);
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
    [StructLayout(LayoutKind.Sequential)] public struct POINT { public int X, Y; }

    [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc callback, IntPtr parameter);
    [DllImport("user32.dll")] public static extern bool EnumChildWindows(IntPtr parent, EnumProc callback, IntPtr parameter);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetClassNameW(IntPtr window, StringBuilder text, int count);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetWindowTextW(IntPtr window, StringBuilder text, int count);
    [DllImport("user32.dll")] public static extern bool IsWindow(IntPtr window);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr window);
    [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr window);
    [DllImport("user32.dll")] public static extern bool IsZoomed(IntPtr window);
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr window, out uint process);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr window, out RECT rect);
    [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr window, int x, int y, int width, int height, bool repaint);
    [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
    [DllImport("user32.dll")] public static extern void mouse_event(uint flags, uint dx, uint dy, uint data, UIntPtr extra);
    [DllImport("user32.dll")] public static extern void keybd_event(byte key, byte scan, uint flags, UIntPtr extra);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern short VkKeyScanW(char character);
    [DllImport("user32.dll")] public static extern IntPtr WindowFromPoint(POINT point);
    [DllImport("user32.dll")] public static extern IntPtr GetAncestor(IntPtr window, uint flags);
    [DllImport("user32.dll")] public static extern IntPtr GetWindow(IntPtr window, uint which);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindowW(string className, string title);
    [DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr window, uint message, IntPtr wParam, IntPtr lParam);
    [DllImport("user32.dll")] public static extern IntPtr SendMessageTimeoutW(IntPtr window, uint message, IntPtr wParam, IntPtr lParam, uint flags, uint milliseconds, out IntPtr result);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    [DllImport("user32.dll")] public static extern uint GetDpiForSystem();
    [DllImport("user32.dll")] public static extern int GetSystemMetrics(int index);
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr window, int command);
    [DllImport("user32.dll")] public static extern IntPtr GetDC(IntPtr window);
    [DllImport("user32.dll")] public static extern int ReleaseDC(IntPtr window, IntPtr dc);
    [DllImport("user32.dll")] public static extern bool SystemParametersInfoW(uint action, uint parameter, out uint value, uint flags);
    [DllImport("user32.dll")] public static extern IntPtr GetMenu(IntPtr window);
    [DllImport("user32.dll")] public static extern IntPtr GetSubMenu(IntPtr menu, int position);
    [DllImport("user32.dll")] public static extern int GetMenuItemCount(IntPtr menu);
    [DllImport("user32.dll")] public static extern uint GetMenuItemID(IntPtr menu, int position);
    [DllImport("user32.dll")] public static extern uint GetMenuState(IntPtr menu, uint item, uint flags);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetMenuStringW(IntPtr menu, uint item, StringBuilder text, int count, uint flags);
    [DllImport("kernel32.dll")] public static extern IntPtr GetConsoleWindow();
    [DllImport("winmm.dll")] public static extern uint timeBeginPeriod(uint period);
    [DllImport("winmm.dll")] public static extern uint timeEndPeriod(uint period);

    public static string ClassOf(IntPtr window) {
        var text = new StringBuilder(256);
        GetClassNameW(window, text, 256);
        return text.ToString();
    }
    public static string TitleOf(IntPtr window) {
        var text = new StringBuilder(256);
        GetWindowTextW(window, text, 256);
        return text.ToString();
    }
    public static uint ProcessOf(IntPtr window) {
        uint process;
        GetWindowThreadProcessId(window, out process);
        return process;
    }
    // A null for the title, which PowerShell would pass as an empty text.
    public static IntPtr Find(string className) { return FindWindowW(className, null); }
    // A visible window of this class anywhere in the parent, or zero.
    public static IntPtr Inside(IntPtr parent, string className) {
        IntPtr result = IntPtr.Zero;
        EnumChildWindows(parent, delegate(IntPtr window, IntPtr parameter) {
            if (IsWindowVisible(window) && ClassOf(window) == className) {
                result = window;
                return false;
            }
            return true;
        }, IntPtr.Zero);
        return result;
    }

    // The visible top-level windows of a class, the highest first.
    public static List<IntPtr> Visible(string className) {
        var found = new List<IntPtr>();
        EnumWindows(delegate(IntPtr window, IntPtr parameter) {
            if (IsWindowVisible(window) && ClassOf(window) == className) {
                found.Add(window);
            }
            return true;
        }, IntPtr.Zero);
        return found;
    }
    public static IntPtr VisibleTitled(string title) {
        IntPtr result = IntPtr.Zero;
        EnumWindows(delegate(IntPtr window, IntPtr parameter) {
            if (IsWindowVisible(window) && TitleOf(window) == title) {
                result = window;
                return false;
            }
            return true;
        }, IntPtr.Zero);
        return result;
    }
    // Every visible top-level window, the highest first: its class, its title, its size and the
    // class of its owner.
    public static List<string> AllVisible() {
        var found = new List<string>();
        EnumWindows(delegate(IntPtr window, IntPtr parameter) {
            if (IsWindowVisible(window)) {
                RECT rect;
                GetWindowRect(window, out rect);
                found.Add(ClassOf(window) + " | " + TitleOf(window) + " | " + (rect.Right - rect.Left) + "x" + (rect.Bottom - rect.Top) +
                          " | owner " + ClassOf(GetWindow(window, 4)));
            }
            return true;
        }, IntPtr.Zero);
        return found;
    }
    // A child window with this text, an ampersand aside, or none.
    public static IntPtr ChildWithText(IntPtr parent, string wanted) {
        IntPtr result = IntPtr.Zero;
        EnumChildWindows(parent, delegate(IntPtr window, IntPtr parameter) {
            if (IsWindowVisible(window) && TitleOf(window).Replace("&", "") == wanted) {
                result = window;
                return false;
            }
            return true;
        }, IntPtr.Zero);
        return result;
    }
    public static string ChildrenOf(IntPtr parent) {
        var text = new StringBuilder();
        EnumChildWindows(parent, delegate(IntPtr window, IntPtr parameter) {
            text.Append(ClassOf(window)).Append(" '").Append(TitleOf(window)).Append("'; ");
            return true;
        }, IntPtr.Zero);
        return text.ToString();
    }

    // What a click at this place would go to.
    public static string At(int x, int y) {
        POINT point;
        point.X = x;
        point.Y = y;
        IntPtr window = WindowFromPoint(point);
        return ClassOf(window) + " in " + ClassOf(GetAncestor(window, 2));
    }
    public static IntPtr RootAt(int x, int y) {
        POINT point;
        point.X = x;
        point.Y = y;
        return GetAncestor(WindowFromPoint(point), 2);
    }
    static bool Hits(IntPtr window, int x, int y) {
        POINT point;
        point.X = x;
        point.Y = y;
        return WindowFromPoint(point) == window;
    }
    // A place of the window where a click goes to it, with some room around, or -1 for none.
    public static int[] PlaceOn(IntPtr window, int step, int room) {
        RECT rect;
        GetWindowRect(window, out rect);
        for (int y = rect.Top + room; y < rect.Bottom - room; y += step) {
            for (int x = rect.Left + room; x < rect.Right - room; x += step) {
                if (Hits(window, x, y) && Hits(window, x - room, y) && Hits(window, x + room, y) &&
                    Hits(window, x, y - room) && Hits(window, x, y + room)) {
                    return new int[] { x, y };
                }
            }
        }
        return new int[] { -1, -1 };
    }
    // The same for a window with controls in it, which take the click for it.
    public static int[] PlaceIn(IntPtr window) {
        RECT rect;
        GetWindowRect(window, out rect);
        for (int row = 1; row <= 11; ++row) {
            for (int column = 3; column <= 9; ++column) {
                int x = rect.Left + (rect.Right - rect.Left) * column / 12;
                int y = rect.Top + (rect.Bottom - rect.Top) * row / 12;
                if (RootAt(x, y) == window) {
                    return new int[] { x, y };
                }
            }
        }
        return new int[] { -1, -1 };
    }
    // A place in the title bar of the window that nothing covers, or -1 for none.
    public static int[] TitlePlace(IntPtr window) {
        RECT rect;
        GetWindowRect(window, out rect);
        int y = rect.Top + 16;
        int middle = (rect.Left + rect.Right) / 2;
        for (int offset = 0; offset < (rect.Right - rect.Left) / 2 - 150; offset += 20) {
            if (RootAt(middle - offset, y) == window) { return new int[] { middle - offset, y }; }
            if (RootAt(middle + offset, y) == window) { return new int[] { middle + offset, y }; }
        }
        return new int[] { -1, -1 };
    }

    public static void Click(int x, int y) {
        SetCursorPos(x, y);
        System.Threading.Thread.Sleep(60);
        mouse_event(2, 0, 0, 0, UIntPtr.Zero);
        System.Threading.Thread.Sleep(30);
        mouse_event(4, 0, 0, 0, UIntPtr.Zero);
    }
    public static void RightClick(int x, int y) {
        SetCursorPos(x, y);
        System.Threading.Thread.Sleep(60);
        mouse_event(8, 0, 0, 0, UIntPtr.Zero);
        System.Threading.Thread.Sleep(30);
        mouse_event(16, 0, 0, 0, UIntPtr.Zero);
    }
    public static void Key(byte key) {
        keybd_event(key, 0, 0, UIntPtr.Zero);
        System.Threading.Thread.Sleep(30);
        keybd_event(key, 0, 2, UIntPtr.Zero);
        System.Threading.Thread.Sleep(60);
    }
    // A key with another one held, such as Shift, or the Windows key with a letter.
    public static void KeyWith(byte held, byte key) {
        keybd_event(held, 0, 0, UIntPtr.Zero);
        System.Threading.Thread.Sleep(30);
        keybd_event(key, 0, 0, UIntPtr.Zero);
        System.Threading.Thread.Sleep(30);
        keybd_event(key, 0, 2, UIntPtr.Zero);
        System.Threading.Thread.Sleep(30);
        keybd_event(held, 0, 2, UIntPtr.Zero);
        System.Threading.Thread.Sleep(60);
    }
    // Types the text with the keys of the keyboard, with Shift where a character needs it.
    public static void Type(string text) {
        foreach (char character in text) {
            short key = VkKeyScanW(character);
            if (key == -1) {
                throw new InvalidOperationException("The keyboard of this session has no key for '" + character + "'");
            }
            bool shift = (key & 0x100) != 0;
            if (shift) { keybd_event(0x10, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(20); }
            Key((byte)(key & 0xFF));
            if (shift) { keybd_event(0x10, 0, 2, UIntPtr.Zero); System.Threading.Thread.Sleep(20); }
        }
    }
    // For how long Windows keeps the foreground from a program that no key or click went to.
    public static uint ForegroundLockMs() {
        uint value;
        SystemParametersInfoW(0x2000, 0, out value, 0);
        return value;
    }
}

// Reads a menu of another program: the items are found by their texts, so that a script need not
// know their numbers or how many there are.
public static class Menus {
    public class Item {
        public uint Id;
        public bool Checked;
        // How often Up has to be pressed in the open menu, with nothing chosen yet, to get here.
        public int Ups;
    }
    static string TextOf(IntPtr menu, int position) {
        var text = new StringBuilder(256);
        Native.GetMenuStringW(menu, (uint)position, text, 256, 0x400);
        return text.ToString().Replace("&", "");
    }
    // The item of this menu, or of a menu under it, whose text begins so, or null. An ampersand
    // in a text does not count.
    public static Item Find(IntPtr menu, string begins) {
        int count = Native.GetMenuItemCount(menu);
        for (int i = 0; i < count; ++i) {
            IntPtr under = Native.GetSubMenu(menu, i);
            if (under != IntPtr.Zero) {
                Item found = Find(under, begins);
                if (found != null) { return found; }
                continue;
            }
            if (!TextOf(menu, i).StartsWith(begins, StringComparison.Ordinal)) { continue; }
            var item = new Item();
            item.Id = Native.GetMenuItemID(menu, i);
            item.Checked = (Native.GetMenuState(menu, (uint)i, 0x400) & 0x8) != 0;
            // Up goes to the last item first, and passes over the lines between the items.
            for (int below = i; below < count; ++below) {
                if ((Native.GetMenuState(menu, (uint)below, 0x400) & 0x800) == 0) { ++item.Ups; }
            }
            return item;
        }
        return null;
    }
    public static string TextsOf(IntPtr menu) {
        var text = new StringBuilder();
        int count = Native.GetMenuItemCount(menu);
        for (int i = 0; i < count; ++i) {
            text.Append('\'').Append(TextOf(menu, i)).Append("' ");
        }
        return text.ToString();
    }
    // The menu that is open on the screen, or zero: its window says which one it shows.
    public static IntPtr Open() {
        List<IntPtr> windows = Native.Visible("#32768");
        if (windows.Count == 0) { return IntPtr.Zero; }
        IntPtr menu;
        Native.SendMessageTimeoutW(windows[0], 0x01E1, IntPtr.Zero, IntPtr.Zero, 2, 1000, out menu);
        return menu;
    }
}

// Writes down, every few milliseconds, how the windows lie, from the highest down, and the one in
// the foreground. Photos that lie one right under another are P with their number; a photo with a
// name of its own stands alone, with ~ before it while it is hidden. The dimming layer is WALL, or
// wall while hidden. Other visible windows are named in brackets if they are known, a window of
// the program by its title and any other by its class, and counted in parentheses if not.
// "descents" says how many photos without a name lie above one that was above them when the
// photos were ranked. A line with ? was read once, and not seen again in the same state: one walk
// through the windows can show an order that never was.
public static class Recorder {
    static readonly object gate = new object();
    static readonly List<string> events = new List<string>();
    static readonly Dictionary<IntPtr, int> ranks = new Dictionary<IntPtr, int>();
    static readonly Dictionary<IntPtr, string> names = new Dictionary<IntPtr, string>();
    static readonly Dictionary<IntPtr, string> classes = new Dictionary<IntPtr, string>();
    public static readonly System.Diagnostics.Stopwatch Clock = System.Diagnostics.Stopwatch.StartNew();
    // The pause between two walks through the windows, in milliseconds.
    public static int PauseMs = 1;
    static volatile bool running;
    static System.Threading.Thread walker;

    // The windows of the photos, the highest first.
    public static IntPtr[] RankPhotos() {
        List<IntPtr> list = Native.Visible("PolarPins.Photo");
        lock (gate) {
            ranks.Clear();
            for (int i = 0; i < list.Count; ++i) {
                ranks[list[i]] = i;
            }
        }
        return list.ToArray();
    }
    public static void Name(IntPtr window, string name) {
        lock (gate) {
            names[window] = name;
        }
    }
    // A window keeps its class, and asking for it is most of a walk.
    static string ClassOf(IntPtr window) {
        string name;
        lock (gate) {
            if (classes.TryGetValue(window, out name)) { return name; }
        }
        name = Native.ClassOf(window);
        lock (gate) {
            classes[window] = name;
        }
        return name;
    }
    static bool Known(string name) {
        return name == "Progman" || name == "WorkerW" || name == "#32768" || name == "Notepad" ||
               name == "CabinetWClass" || name == "PolarPins.Dialog" || name == "PolarPins.Sdi" ||
               name == "Shell_TrayWnd";
    }
    public static string Walk() {
        var text = new StringBuilder();
        int run = 0, others = 0, lastRank = -1, descents = 0, hidden = 0;
        Native.EnumWindows(delegate(IntPtr window, IntPtr parameter) {
            string name = ClassOf(window);
            bool visible = Native.IsWindowVisible(window);
            bool photo = name == "PolarPins.Photo";
            string own = null;
            if (photo) {
                lock (gate) {
                    names.TryGetValue(window, out own);
                }
            }
            bool plain = photo && own == null && visible;
            if (plain) {
                if (others > 0) { text.Append('(').Append(others).Append(") "); others = 0; }
                int rank;
                lock (gate) {
                    if (!ranks.TryGetValue(window, out rank)) { rank = -1; }
                }
                if (rank < lastRank) { ++descents; }
                lastRank = rank;
                ++run;
                return true;
            }
            if (photo && own == null) {
                ++hidden;
                return true;
            }
            bool wall = name == "PolarPins.ShadeWall";
            bool known = visible && Known(name);
            if (!photo && !wall && !known) {
                if (visible) {
                    if (run > 0) { text.Append('P').Append(run).Append(' '); run = 0; }
                    ++others;
                }
                return true;
            }
            if (run > 0) { text.Append('P').Append(run).Append(' '); run = 0; }
            if (others > 0) { text.Append('(').Append(others).Append(") "); others = 0; }
            if (photo) {
                text.Append(visible ? "" : "~").Append(own).Append(' ');
            } else if (wall) {
                text.Append(visible ? "WALL " : "wall ");
            } else {
                string title = name.StartsWith("PolarPins.") ? Native.TitleOf(window) : name;
                text.Append('[').Append(title).Append(Native.IsIconic(window) ? ", minimized] " : "] ");
            }
            return true;
        }, IntPtr.Zero);
        if (run > 0) { text.Append('P').Append(run).Append(' '); }
        if (others > 0) { text.Append('(').Append(others).Append(") "); }
        text.Append("| descents ").Append(descents);
        if (hidden > 0) { text.Append(", hidden photos ").Append(hidden); }
        IntPtr foreground = Native.GetForegroundWindow();
        text.Append(" | foreground: ");
        text.Append(foreground == IntPtr.Zero ? "none" : Native.ClassOf(foreground));
        return text.ToString();
    }
    // How the windows lie now: what two walks in a row agree on, or the last of many with ?.
    public static string Now() {
        string one = Walk();
        for (int i = 0; i < 50; ++i) {
            string two = Walk();
            if (one == two) { return one; }
            one = two;
        }
        return "? " + one;
    }
    public static void Add(string line) {
        lock (gate) {
            // The counter that all processes share, so that the lines can be laid beside the
            // notes of another program.
            double shared = System.Diagnostics.Stopwatch.GetTimestamp() * 1000.0 / System.Diagnostics.Stopwatch.Frequency;
            events.Add(shared.ToString("F3", System.Globalization.CultureInfo.InvariantCulture) + " " + Clock.ElapsedMilliseconds.ToString().PadLeft(7) + " ms  " + line);
        }
    }
    public static void Mark(string text) { Add("---- " + text); }
    public static void Start() {
        if (walker != null) { return; }
        Native.timeBeginPeriod(1);
        running = true;
        walker = new System.Threading.Thread(delegate() {
            string last = null;
            while (running) {
                string one = Walk();
                if (one != last) {
                    string two = Walk();
                    Add((one == two ? "order   " : "order?  ") + one);
                    last = one;
                }
                System.Threading.Thread.Sleep(PauseMs);
            }
        });
        walker.IsBackground = true;
        walker.Start();
    }
    // Ends the walks: in a console that stays open, the thread would go on after its script.
    public static void Stop() {
        running = false;
        if (walker != null) {
            walker.Join(2000);
            walker = null;
            Native.timeEndPeriod(1);
        }
    }
    public static string[] Take() {
        lock (gate) {
            string[] taken = events.ToArray();
            events.Clear();
            return taken;
        }
    }
}

// Looks at the screen itself, as often as it can. At one place of each photo, where nothing
// covered it at the start, it says whether the photo is there as it was then, dimmed, or
// something else is. While a film is taken, it also keeps each picture of its part of the screen
// that differs from the one before, half the size. It looks at a part of the screen only: the
// whole of it took an eighth of a second to read in a session of Remote Desktop.
public static class Screen {
    [DllImport("gdi32.dll")] static extern IntPtr CreateCompatibleDC(IntPtr dc);
    [DllImport("gdi32.dll")] static extern IntPtr CreateDIBSection(IntPtr dc, ref BITMAPINFO info, uint usage, out IntPtr bits, IntPtr section, uint offset);
    [DllImport("gdi32.dll")] static extern IntPtr SelectObject(IntPtr dc, IntPtr item);
    [DllImport("gdi32.dll")] static extern bool BitBlt(IntPtr target, int x, int y, int width, int height, IntPtr source, int sourceX, int sourceY, uint operation);
    [DllImport("gdi32.dll")] static extern bool StretchBlt(IntPtr target, int x, int y, int width, int height, IntPtr source, int sourceX, int sourceY, int sourceWidth, int sourceHeight, uint operation);
    [DllImport("gdi32.dll")] static extern int SetStretchBltMode(IntPtr dc, int mode);
    [StructLayout(LayoutKind.Sequential)] struct BITMAPINFO {
        public uint size; public int width, height; public ushort planes, bitCount; public uint compression, sizeImage;
        public int xPerMeter, yPerMeter; public uint used, important; public uint colors;
    }
    class Frame { public long At; public byte[] Bits; }
    // A film keeps no more pictures than this: each one is the part of the screen in memory.
    const int MostPictures = 90;

    static int left, top, width, height, smallWidth, smallHeight;
    static IntPtr memory, bits, small, smallBits;
    static int[] xs, ys, first;
    static volatile bool running;
    static volatile bool filming;
    static readonly object gate = new object();
    static readonly List<Frame> film = new List<Frame>();
    static long lastHash;
    public static int Looks;

    static IntPtr Section(IntPtr screen, int w, int h, out IntPtr dc) {
        dc = CreateCompatibleDC(screen);
        var info = new BITMAPINFO();
        info.size = 40; info.width = w; info.height = -h; info.planes = 1; info.bitCount = 32;
        IntPtr pixels;
        IntPtr bitmap = CreateDIBSection(screen, ref info, 0, out pixels, IntPtr.Zero, 0);
        SelectObject(dc, bitmap);
        return pixels;
    }
    static int[] Sample() {
        IntPtr screen = Native.GetDC(IntPtr.Zero);
        BitBlt(memory, 0, 0, width, height, screen, left, top, 0x00CC0020);
        Native.ReleaseDC(IntPtr.Zero, screen);
        var colors = new int[xs.Length];
        for (int i = 0; i < xs.Length; ++i) {
            colors[i] = xs[i] < 0 ? 0 : Marshal.ReadInt32(bits, ((ys[i] - top) * width + (xs[i] - left)) * 4) & 0xFFFFFF;
        }
        return colors;
    }
    static bool Near(int now, int then, int scale) {
        for (int shift = 0; shift < 24; shift += 8) {
            int a = (now >> shift) & 0xFF;
            int b = ((then >> shift) & 0xFF) * scale / 255;
            if (Math.Abs(a - b) > 14) {
                return false;
            }
        }
        return true;
    }
    static void Keep() {
        StretchBlt(small, 0, 0, smallWidth, smallHeight, memory, 0, 0, width, height, 0x00CC0020);
        long hash = 17;
        for (int y = 4; y < smallHeight; y += 9) {
            for (int x = 4; x < smallWidth; x += 9) {
                hash = hash * 31 + (Marshal.ReadInt32(smallBits, (y * smallWidth + x) * 4) & 0xF8F8F8);
            }
        }
        if (hash == lastHash) {
            return;
        }
        lastHash = hash;
        var frame = new Frame();
        frame.At = Recorder.Clock.ElapsedMilliseconds;
        frame.Bits = new byte[smallWidth * smallHeight * 4];
        Marshal.Copy(smallBits, frame.Bits, 0, frame.Bits.Length);
        // Not after the film has been stopped: the picture would be saved with the next one.
        lock (gate) {
            if (filming && film.Count < MostPictures) {
                film.Add(frame);
            }
        }
    }
    static string Look() {
        int[] now = Sample();
        int bright = 0, dimmed = 0, other = 0;
        for (int i = 0; i < now.Length; ++i) {
            if (xs[i] < 0) continue;
            if (Near(now[i], first[i], 255)) ++bright;
            else if (Near(now[i], first[i], 127)) ++dimmed;
            else ++other;
        }
        if (filming) {
            Keep();
        }
        return "as before " + bright + ", dimmed " + dimmed + ", something else " + other;
    }
    // The places, one for each photo, with -1 for a photo without one, and the part of the
    // screen to look at. A place outside that part is left out.
    public static void Start(int[] placesX, int[] placesY, int partLeft, int partTop, int partWidth, int partHeight) {
        xs = placesX;
        ys = placesY;
        left = partLeft;
        top = partTop;
        width = partWidth;
        height = partHeight;
        for (int i = 0; i < xs.Length; ++i) {
            if (xs[i] < left || xs[i] >= left + width || ys[i] < top || ys[i] >= top + height) {
                xs[i] = -1;
            }
        }
        smallWidth = width / 2;
        smallHeight = height / 2;
        IntPtr screen = Native.GetDC(IntPtr.Zero);
        bits = Section(screen, width, height, out memory);
        smallBits = Section(screen, smallWidth, smallHeight, out small);
        SetStretchBltMode(small, 3);
        Native.ReleaseDC(IntPtr.Zero, screen);
        first = Sample();
        running = true;
        var thread = new System.Threading.Thread(delegate() {
            string last = null;
            while (running) {
                string look = Look();
                ++Looks;
                if (look != last) {
                    last = look;
                    Recorder.Add("screen  " + look);
                }
                System.Threading.Thread.Sleep(1);
            }
        });
        thread.IsBackground = true;
        thread.Start();
    }
    // The places that are looked at.
    public static int Places() {
        int count = 0;
        for (int i = 0; i < xs.Length; ++i) {
            if (xs[i] >= 0) { ++count; }
        }
        return count;
    }
    public static void Film(bool on) {
        lock (gate) {
            if (on) {
                lastHash = 0;
            }
            filming = on;
        }
    }
    // Saves the pictures of the film under this name with the moment of each, and forgets them.
    public static int Save(string folder, string name) {
        Frame[] frames;
        lock (gate) {
            frames = film.ToArray();
            film.Clear();
        }
        System.IO.Directory.CreateDirectory(folder);
        foreach (Frame frame in frames) {
            using (var bitmap = new System.Drawing.Bitmap(smallWidth, smallHeight, System.Drawing.Imaging.PixelFormat.Format32bppRgb)) {
                var data = bitmap.LockBits(new System.Drawing.Rectangle(0, 0, smallWidth, smallHeight),
                                           System.Drawing.Imaging.ImageLockMode.WriteOnly, bitmap.PixelFormat);
                Marshal.Copy(frame.Bits, 0, data.Scan0, frame.Bits.Length);
                bitmap.UnlockBits(data);
                bitmap.Save(System.IO.Path.Combine(folder, name + "-" + frame.At.ToString("D7") + ".jpg"),
                            System.Drawing.Imaging.ImageFormat.Jpeg);
            }
        }
        return frames.Length;
    }
}

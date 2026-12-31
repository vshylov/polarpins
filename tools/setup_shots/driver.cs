// Drives the windows of Inno Setup in the session of Windows Sandbox and takes pictures of them.
// Loaded by session.ps1 with Add-Type, so it is C# 5, as Windows PowerShell 5.1 compiles it.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

public class Child {
    public IntPtr Handle;
    public IntPtr Parent;
    public string Class;
    public string Text;
    public int Id;
    public bool Visible;
    public bool Enabled;
    public int Left, Top, Right, Bottom;
    public override string ToString() {
        return String.Format("{0} id={1} vis={2} en={3} [{4},{5},{6},{7}] \"{8}\"",
            Class, Id, Visible ? 1 : 0, Enabled ? 1 : 0, Left, Top, Right, Bottom,
            (Text ?? "").Replace("\r", "\\r").Replace("\n", "\\n"));
    }
}

public static class Driver {
    [StructLayout(LayoutKind.Sequential)]
    public struct RECT { public int Left, Top, Right, Bottom; }

    delegate bool EnumProc(IntPtr hwnd, IntPtr lParam);
    [DllImport("user32.dll")] static extern IntPtr SetThreadDpiAwarenessContext(IntPtr value);
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc proc, IntPtr lParam);
    [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr parent, EnumProc proc, IntPtr lParam);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr hwnd);
    [DllImport("user32.dll")] static extern bool IsWindowEnabled(IntPtr hwnd);
    [DllImport("user32.dll")] static extern bool IsWindow(IntPtr hwnd);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr hwnd, StringBuilder name, int max);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr hwnd, out uint pid);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr hwnd, out RECT rect);
    [DllImport("user32.dll")] static extern IntPtr GetParent(IntPtr hwnd);
    [DllImport("user32.dll")] static extern int GetDlgCtrlID(IntPtr hwnd);
    [DllImport("user32.dll")] static extern bool PostMessageW(IntPtr hwnd, uint msg, IntPtr w, IntPtr l);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr SendMessageTimeoutW(IntPtr hwnd, uint msg, IntPtr w, StringBuilder l, uint flags, uint timeout, out IntPtr result);
    [DllImport("user32.dll")] static extern IntPtr SendMessageTimeoutW(IntPtr hwnd, uint msg, IntPtr w, IntPtr l, uint flags, uint timeout, out IntPtr result);
    [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr hwnd, IntPtr dc, uint flags);
    [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr hwnd);
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] static extern uint GetDpiForWindow(IntPtr hwnd);
    [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr hwnd, int cmd);
    [DllImport("kernel32.dll")] static extern IntPtr GetConsoleWindow();
    [DllImport("dwmapi.dll")] static extern int DwmGetWindowAttribute(IntPtr hwnd, int attr, out RECT rect, int size);

    const uint WM_COMMAND = 0x0111;
    const uint WM_GETTEXT = 0x000D;
    const uint WM_GETTEXTLENGTH = 0x000E;
    const uint BM_CLICK = 0x00F5;
    const uint CB_SHOWDROPDOWN = 0x014F;
    const uint TDM_CLICK_BUTTON = 0x0400 + 102;
    const uint SMTO_ABORTIFHUNG = 2;
    const int DWMWA_EXTENDED_FRAME_BOUNDS = 9;
    static readonly IntPtr PerMonitorAwareV2 = new IntPtr(-4);

    static void Aware() { SetThreadDpiAwarenessContext(PerMonitorAwareV2); }

    public static void HideConsole() { ShowWindow(GetConsoleWindow(), 0); }

    static string ClassOf(IntPtr hwnd) {
        StringBuilder name = new StringBuilder(256);
        GetClassNameW(hwnd, name, name.Capacity);
        return name.ToString();
    }

    public static string TextOf(IntPtr hwnd) {
        IntPtr length;
        if (SendMessageTimeoutW(hwnd, WM_GETTEXTLENGTH, IntPtr.Zero, IntPtr.Zero, SMTO_ABORTIFHUNG, 2000, out length) == IntPtr.Zero) {
            return "";
        }
        StringBuilder text = new StringBuilder(length.ToInt32() + 2);
        IntPtr copied;
        SendMessageTimeoutW(hwnd, WM_GETTEXT, new IntPtr(text.Capacity), text, SMTO_ABORTIFHUNG, 2000, out copied);
        return text.ToString();
    }

    static Child Describe(IntPtr hwnd) {
        Child child = new Child();
        child.Handle = hwnd;
        child.Parent = GetParent(hwnd);
        child.Class = ClassOf(hwnd);
        child.Text = TextOf(hwnd);
        child.Id = GetDlgCtrlID(hwnd);
        child.Visible = IsWindowVisible(hwnd);
        child.Enabled = IsWindowEnabled(hwnd);
        RECT rect;
        GetWindowRect(hwnd, out rect);
        child.Left = rect.Left; child.Top = rect.Top; child.Right = rect.Right; child.Bottom = rect.Bottom;
        return child;
    }

    // The top-level windows that Setup or the uninstaller may show.
    public static List<Child> SetupWindows() {
        Aware();
        List<Child> found = new List<Child>();
        EnumWindows(delegate (IntPtr hwnd, IntPtr unused) {
            if (!IsWindowVisible(hwnd)) return true;
            string name = ClassOf(hwnd);
            bool vcl = name.StartsWith("T") && !name.StartsWith("TopLevelWindow") &&
                       !name.StartsWith("TaskList") && !name.StartsWith("TaskManager");
            if (!vcl && name != "#32770") return true;
            RECT rect;
            GetWindowRect(hwnd, out rect);
            if (rect.Right - rect.Left < 50 || rect.Bottom - rect.Top < 50) return true;
            found.Add(Describe(hwnd));
            return true;
        }, IntPtr.Zero);
        return found;
    }

    public static List<Child> Children(IntPtr top) {
        Aware();
        List<Child> found = new List<Child>();
        EnumChildWindows(top, delegate (IntPtr hwnd, IntPtr unused) {
            found.Add(Describe(hwnd));
            return true;
        }, IntPtr.Zero);
        return found;
    }

    // What the visible texts of a window say: it changes with the page.
    public static string Signature(IntPtr top) {
        StringBuilder all = new StringBuilder();
        foreach (Child child in Children(top)) {
            if (!child.Visible) continue;
            if (child.Class.Contains("Memo") || child.Class.Contains("RichEdit")) continue;
            all.Append(child.Class).Append(':').Append(child.Text).Append(child.Enabled ? "+" : "-").Append('|');
        }
        return all.ToString();
    }

    public static bool Alive(IntPtr hwnd) { return IsWindow(hwnd) && IsWindowVisible(hwnd); }

    // Inno Setup 7 shows "&Next >" of the messages as "Next", without the arrow.
    static string Plain(string text) {
        return (text ?? "").Replace("&", "").Replace(">", "").Replace("<", "").Trim();
    }

    // A visible and enabled button whose text is one of these.
    public static Child FindButton(IntPtr top, string[] texts) {
        foreach (Child child in Children(top)) {
            if (!child.Visible || !child.Enabled) continue;
            if (!child.Class.Contains("Button")) continue;
            foreach (string text in texts) {
                if (Plain(child.Text) == Plain(text)) return child;
            }
        }
        return null;
    }

    // Clicks as the button itself would tell its parent, without the mouse or the keyboard.
    public static bool Click(IntPtr top, string[] texts) {
        Child button = FindButton(top, texts);
        if (button == null) return false;
        IntPtr parent = button.Parent;
        IntPtr wParam = new IntPtr((button.Id & 0xFFFF));  // BN_CLICKED is 0
        return PostMessageW(parent, WM_COMMAND, wParam, button.Handle);
    }

    // A message box of Windows, or a task dialog. A message box with OK alone gives it the id of
    // Cancel, so a box with one button gets that one.
    public static void ClickDialog(IntPtr dialog, int id) {
        List<Child> buttons = new List<Child>();
        foreach (Child child in Children(dialog)) {
            if (child.Class == "DirectUIHWND") {
                PostMessageW(dialog, TDM_CLICK_BUTTON, new IntPtr(id), IntPtr.Zero);
                return;
            }
            if (child.Class == "Button" && child.Visible) buttons.Add(child);
        }
        if (ClassOf(dialog) != "#32770") {
            // In a dark theme Inno Setup draws its message boxes itself, with buttons of its own:
            // Yes is the first of them, No and OK the last.
            buttons.Clear();
            foreach (Child child in Children(dialog)) {
                if (child.Visible && child.Enabled && child.Class.Contains("Button")) buttons.Add(child);
            }
            if (buttons.Count == 0) return;
            buttons.Sort(delegate (Child a, Child b) { return a.Left.CompareTo(b.Left); });
            Child chosen = id == 6 ? buttons[0] : buttons[buttons.Count - 1];
            PostMessageW(chosen.Parent, WM_COMMAND, new IntPtr(chosen.Id & 0xFFFF), chosen.Handle);
            return;
        }
        if (buttons.Count == 1) id = buttons[0].Id;
        PostMessageW(dialog, WM_COMMAND, new IntPtr(id), IntPtr.Zero);
    }

    public static void DropDown(IntPtr combo, bool show) {
        IntPtr result;
        SendMessageTimeoutW(combo, CB_SHOWDROPDOWN, new IntPtr(show ? 1 : 0), IntPtr.Zero, SMTO_ABORTIFHUNG, 2000, out result);
    }

    public static uint Dpi(IntPtr hwnd) { Aware(); return GetDpiForWindow(hwnd); }

    public static RECT Frame(IntPtr hwnd) {
        Aware();
        RECT frame;
        if (DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, out frame, Marshal.SizeOf(typeof(RECT))) != 0) {
            GetWindowRect(hwnd, out frame);
        }
        return frame;
    }

    // What the window draws of itself, whatever lies over it: at the first sign-in Windows opens
    // the Start menu over everything. Cut to the frame that is seen.
    static Bitmap Print(IntPtr hwnd) {
        Aware();
        RECT outer;
        GetWindowRect(hwnd, out outer);
        RECT frame = Frame(hwnd);
        using (Bitmap all = new Bitmap(outer.Right - outer.Left, outer.Bottom - outer.Top, PixelFormat.Format32bppArgb)) {
            using (Graphics graphics = Graphics.FromImage(all)) {
                graphics.Clear(Color.Magenta);
                IntPtr dc = graphics.GetHdc();
                PrintWindow(hwnd, dc, 2);  // PW_RENDERFULLCONTENT
                graphics.ReleaseHdc(dc);
            }
            Rectangle part = new Rectangle(frame.Left - outer.Left, frame.Top - outer.Top,
                                           frame.Right - frame.Left, frame.Bottom - frame.Top);
            return all.Clone(part, PixelFormat.Format32bppArgb);
        }
    }

    // Several windows where they are on the screen, the first one at the bottom.
    static Bitmap Grab(IntPtr[] windows) {
        RECT area = Frame(windows[0]);
        foreach (IntPtr hwnd in windows) {
            RECT frame = Frame(hwnd);
            area.Left = Math.Min(area.Left, frame.Left); area.Top = Math.Min(area.Top, frame.Top);
            area.Right = Math.Max(area.Right, frame.Right); area.Bottom = Math.Max(area.Bottom, frame.Bottom);
        }
        Bitmap image = new Bitmap(area.Right - area.Left, area.Bottom - area.Top, PixelFormat.Format32bppArgb);
        using (Graphics graphics = Graphics.FromImage(image)) {
            graphics.Clear(Color.Gray);
            foreach (IntPtr hwnd in windows) {
                RECT frame = Frame(hwnd);
                using (Bitmap one = Print(hwnd)) {
                    graphics.DrawImageUnscaled(one, frame.Left - area.Left, frame.Top - area.Top);
                }
            }
        }
        return image;
    }

    static bool Same(Bitmap a, Bitmap b) {
        if (a.Width != b.Width || a.Height != b.Height) return false;
        Rectangle all = new Rectangle(0, 0, a.Width, a.Height);
        BitmapData da = a.LockBits(all, ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
        BitmapData db = b.LockBits(all, ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
        try {
            int bytes = da.Stride * a.Height;
            byte[] ba = new byte[bytes];
            byte[] bb = new byte[bytes];
            Marshal.Copy(da.Scan0, ba, 0, bytes);
            Marshal.Copy(db.Scan0, bb, 0, bytes);
            for (int i = 0; i < bytes; ++i) if (ba[i] != bb[i]) return false;
            return true;
        } finally {
            a.UnlockBits(da);
            b.UnlockBits(db);
        }
    }

    // Saves what the screen shows of the area once it stops changing. Returns false if it kept
    // changing (a progress bar, a caret).
    static bool SaveStable(IntPtr[] windows, string path) {
        Bitmap previous = Grab(windows);
        for (int tries = 0; tries < 12; ++tries) {
            Thread.Sleep(250);
            Bitmap next = Grab(windows);
            if (Same(previous, next)) {
                next.Save(path, ImageFormat.Png);
                previous.Dispose();
                next.Dispose();
                return true;
            }
            previous.Dispose();
            previous = next;
        }
        previous.Save(path, ImageFormat.Png);
        previous.Dispose();
        return false;
    }

    public static bool Save(IntPtr hwnd, string path) {
        return SaveStable(new IntPtr[] { hwnd }, path);
    }

    // The window together with another one, such as an open drop-down list.
    public static bool SaveWith(IntPtr hwnd, IntPtr other, string path) {
        return SaveStable(new IntPtr[] { hwnd, other }, path);
    }

    public static IntPtr Foreground() { return GetForegroundWindow(); }

    // Top-level windows of a class, including those that are not visible, such as a drop-down list.
    public static List<IntPtr> AllOfClass(string name) {
        Aware();
        List<IntPtr> found = new List<IntPtr>();
        EnumWindows(delegate (IntPtr hwnd, IntPtr unused) {
            if (IsWindowVisible(hwnd) && ClassOf(hwnd) == name) found.Add(hwnd);
            return true;
        }, IntPtr.Zero);
        return found;
    }
}

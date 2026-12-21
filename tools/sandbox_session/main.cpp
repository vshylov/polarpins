// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

// Signs in to another computer by Remote Desktop, at a display scale of its own, and stays until
// the other side ends the session. tools\make_screenshots.ps1 makes the pictures of the help so,
// in Windows Sandbox: a session that begins at 200% draws its menus as Windows does at 200%,
// whatever the scale of the screen here (docs/lessons.md). It holds the control of Remote Desktop
// Connection in a window that DWM keeps out of sight, and needs no file of settings, which Remote
// Desktop Connection would warn about. On a hidden desktop the control does not connect: Connect
// fails with E_OUTOFMEMORY.
//
//     polarpins_sandbox_session <address> <user> [--scale 200] [--size 2560x1600]
//                               [--timeout 600] [--visible]
//                               [--disconnect-file PATH --reconnect-file PATH]
//
// The password comes on the standard input. Exit code 0: the session began, and was signed out of
// on the other side.
//
// With the two files, the connection is closed without a sign-out once the first file is there,
// and opened again to the same session once the second one is: the session then has nobody
// connected to it for a while. tools\tests_in_sandbox.ps1 -Disconnected runs the tests so. The
// other side writes the files, into a folder that both sides share.

#include <windows.h>
#include <dwmapi.h>
#include <ole2.h>
#include <olectl.h>
#include <wrl/client.h>

#include <array>
#include <cstdio>
#include <format>
#include <iostream>
#include <new>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

using Microsoft::WRL::ComPtr;

namespace {

// From the type library in mstscax.dll: the Windows SDK has no header for it.
// MsRdpClient9NotSafeForScripting. Only a control that is not safe for scripting takes a password.
constexpr CLSID kRemoteDesktopControl = {
    0x8b918b82, 0x7985, 0x4c24, {0x89, 0xdf, 0xc3, 0x3a, 0xd2, 0xbb, 0xfb, 0xcd}};
// IMsTscAxEvents, and the numbers of the events that matter here.
constexpr IID kRemoteDesktopEvents = {
    0x336d5562, 0xefa8, 0x482e, {0x8c, 0xb3, 0xc5, 0xc0, 0xfc, 0x7a, 0x7d, 0xb6}};
constexpr DISPID kOnConnected = 2;
constexpr DISPID kOnLoginComplete = 3;
constexpr DISPID kOnDisconnected = 4;
constexpr DISPID kOnFatalError = 10;
constexpr DISPID kOnWarning = 11;
constexpr DISPID kOnLogonError = 22;
// What OnLogonError reports when Winlogon goes on with the sign-in.
constexpr LONG kSignInGoesOn = -2;

// IMsRdpExtendedSettings, which takes the display scale of the session.
MIDL_INTERFACE("302d8188-0052-4807-806a-362b628f9ac5")
IMsRdpExtendedSettings : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE put_Property(BSTR name, VARIANT * value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Property(BSTR name, VARIANT * value) = 0;

protected:
    // Release frees the object, nobody deletes it through this interface. A virtual destructor
    // would add a method to the table that the object does not have.
    ~IMsRdpExtendedSettings() = default;
};

// ExtendedDisconnectReasonCode when the session was signed out of, by a program or by its user.
constexpr LONG kSignedOutByProgram = 2;
constexpr LONG kSignedOutByUser = 12;
// AudioRedirectionMode: play the sound neither there nor here.
constexpr LONG kNoSound = 2;

constexpr UINT_PTR kTimeoutTimer = 1;
// Looks for the files that ask for the connection to be closed and opened again.
constexpr UINT_PTR kFilesTimer = 2;
constexpr UINT kFilesMilliseconds = 500;

struct Options {
    std::wstring address;
    std::wstring user;
    ULONG scale = 200;
    LONG width = 2560;
    LONG height = 1600;
    UINT timeoutSeconds = 600;
    bool visible = false;
    std::wstring disconnectFile;
    std::wstring reconnectFile;
};

std::string Narrow(std::wstring_view text) {
    const int length = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                                           nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(),
                        length, nullptr, nullptr);
    return result;
}

std::wstring Widen(std::string_view text) {
    const int length =
        MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring result(static_cast<size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(),
                        length);
    return result;
}

// What ends the program: wmain prints it.
class Failure : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

void Check(HRESULT result, std::string_view what) {
    if (FAILED(result)) {
        throw Failure(
            std::format("{} failed with 0x{:08X}", what, static_cast<unsigned long>(result)));
    }
}

void Say(std::string_view text) {
    std::printf("%.*s\n", static_cast<int>(text.size()), text.data());
    std::fflush(stdout);
}

class Variant {
public:
    Variant() noexcept { VariantInit(&value_); }
    ~Variant() { VariantClear(&value_); }
    Variant(const Variant&) = delete;
    Variant& operator=(const Variant&) = delete;
    Variant(Variant&& other) noexcept : value_(other.value_) { VariantInit(&other.value_); }
    Variant& operator=(Variant&&) = delete;

    static Variant Text(std::wstring_view text) {
        Variant result;
        result.value_.bstrVal = SysAllocStringLen(text.data(), static_cast<UINT>(text.size()));
        if (!result.value_.bstrVal) {
            throw std::bad_alloc();
        }
        result.value_.vt = VT_BSTR;
        return result;
    }
    static Variant Number(LONG number) noexcept {
        Variant result;
        result.value_.vt = VT_I4;
        result.value_.lVal = number;
        return result;
    }
    static Variant Unsigned(ULONG number) noexcept {
        Variant result;
        result.value_.vt = VT_UI4;
        result.value_.ulVal = number;
        return result;
    }
    static Variant Flag(bool flag) noexcept {
        Variant result;
        result.value_.vt = VT_BOOL;
        result.value_.boolVal = flag ? VARIANT_TRUE : VARIANT_FALSE;
        return result;
    }

    VARIANT* get() noexcept { return &value_; }
    const VARIANT& value() const noexcept { return value_; }

    LONG AsNumber() const {
        VARIANT number;
        VariantInit(&number);
        Check(VariantChangeType(&number, &value_, 0, VT_I4), "Reading a number");
        return number.lVal;
    }

private:
    VARIANT value_;
};

DISPID IdOf(IDispatch* object, const wchar_t* name) {
    DISPID id = DISPID_UNKNOWN;
    // GetIDsOfNames takes the names as text it could change, though it does not.
    std::wstring copy(name);
    LPOLESTR names = copy.data();
    Check(object->GetIDsOfNames(IID_NULL, &names, 1, LOCALE_USER_DEFAULT, &id), Narrow(name));
    return id;
}

void Put(IDispatch* object, const wchar_t* name, Variant value) {
    DISPID named = DISPID_PROPERTYPUT;
    DISPPARAMS parameters{value.get(), &named, 1, 1};
    Check(object->Invoke(IdOf(object, name), IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_PROPERTYPUT,
                         &parameters, nullptr, nullptr, nullptr),
          "Setting " + Narrow(name));
}

// The arguments go in reverse order, as IDispatch takes them.
Variant Call(IDispatch* object, const wchar_t* name, WORD kind,
             std::span<VARIANT> reversedArguments = {}) {
    DISPPARAMS parameters{reversedArguments.data(), nullptr,
                          static_cast<UINT>(reversedArguments.size()), 0};
    Variant result;
    EXCEPINFO exception{};
    const HRESULT outcome = object->Invoke(IdOf(object, name), IID_NULL, LOCALE_USER_DEFAULT, kind,
                                           &parameters, result.get(), &exception, nullptr);
    std::string what = Narrow(name);
    if (outcome == DISP_E_EXCEPTION) {
        const std::string description =
            exception.bstrDescription ? ": " + Narrow(exception.bstrDescription) : "";
        what = std::format("{} (0x{:08X}{})", what, static_cast<unsigned long>(exception.scode),
                           description);
    }
    SysFreeString(exception.bstrSource);
    SysFreeString(exception.bstrDescription);
    SysFreeString(exception.bstrHelpFile);
    Check(outcome, what);
    return result;
}

// What the control needs from its container to be active in a window: no menus, no toolbars.
class Site final : public IOleClientSite, public IOleInPlaceSite, public IOleInPlaceFrame {
public:
    explicit Site(HWND window) noexcept : window_(window) {}

    STDMETHODIMP QueryInterface(REFIID id, void** object) override {
        if (!object) {
            return E_POINTER;
        }
        if (id == IID_IUnknown || id == IID_IOleClientSite) {
            *object = static_cast<IOleClientSite*>(this);
        } else if (id == IID_IOleWindow || id == IID_IOleInPlaceSite) {
            *object = static_cast<IOleInPlaceSite*>(this);
        } else if (id == IID_IOleInPlaceUIWindow || id == IID_IOleInPlaceFrame) {
            *object = static_cast<IOleInPlaceFrame*>(this);
        } else {
            *object = nullptr;
            return E_NOINTERFACE;
        }
        AddRef();
        return S_OK;
    }
    // The site lives on the stack of Run, longer than the control.
    STDMETHODIMP_(ULONG) AddRef() override { return ++references_; }
    STDMETHODIMP_(ULONG) Release() override { return --references_; }

    // IOleClientSite
    STDMETHODIMP SaveObject() override { return S_OK; }
    STDMETHODIMP GetMoniker(DWORD, DWORD, IMoniker** moniker) override {
        *moniker = nullptr;
        return E_NOTIMPL;
    }
    STDMETHODIMP GetContainer(IOleContainer** container) override {
        *container = nullptr;
        return E_NOINTERFACE;
    }
    STDMETHODIMP ShowObject() override { return S_OK; }
    STDMETHODIMP OnShowWindow(BOOL) override { return S_OK; }
    STDMETHODIMP RequestNewObjectLayout() override { return E_NOTIMPL; }

    // IOleWindow, for both the site and the frame
    STDMETHODIMP GetWindow(HWND* window) override {
        *window = window_;
        return S_OK;
    }
    STDMETHODIMP ContextSensitiveHelp(BOOL) override { return E_NOTIMPL; }

    // IOleInPlaceSite
    STDMETHODIMP CanInPlaceActivate() override { return S_OK; }
    STDMETHODIMP OnInPlaceActivate() override { return S_OK; }
    STDMETHODIMP OnUIActivate() override { return S_OK; }
    STDMETHODIMP GetWindowContext(IOleInPlaceFrame** frame, IOleInPlaceUIWindow** document,
                                  LPRECT position, LPRECT clip,
                                  LPOLEINPLACEFRAMEINFO info) override {
        *frame = this;
        AddRef();
        *document = nullptr;
        GetClientRect(window_, position);
        *clip = *position;
        info->fMDIApp = FALSE;
        info->hwndFrame = window_;
        info->haccel = nullptr;
        info->cAccelEntries = 0;
        return S_OK;
    }
    STDMETHODIMP Scroll(SIZE) override { return E_NOTIMPL; }
    STDMETHODIMP OnUIDeactivate(BOOL) override { return S_OK; }
    STDMETHODIMP OnInPlaceDeactivate() override { return S_OK; }
    STDMETHODIMP DiscardUndoState() override { return S_OK; }
    STDMETHODIMP DeactivateAndUndo() override { return S_OK; }
    STDMETHODIMP OnPosRectChange(LPCRECT) override { return S_OK; }

    // IOleInPlaceUIWindow and IOleInPlaceFrame
    STDMETHODIMP GetBorder(LPRECT) override { return INPLACE_E_NOTOOLSPACE; }
    STDMETHODIMP RequestBorderSpace(LPCBORDERWIDTHS) override { return INPLACE_E_NOTOOLSPACE; }
    STDMETHODIMP SetBorderSpace(LPCBORDERWIDTHS) override { return S_OK; }
    STDMETHODIMP SetActiveObject(IOleInPlaceActiveObject*, LPCOLESTR) override { return S_OK; }
    STDMETHODIMP InsertMenus(HMENU, LPOLEMENUGROUPWIDTHS) override { return E_NOTIMPL; }
    STDMETHODIMP SetMenu(HMENU, HOLEMENU, HWND) override { return S_OK; }
    STDMETHODIMP RemoveMenus(HMENU) override { return E_NOTIMPL; }
    STDMETHODIMP SetStatusText(LPCOLESTR) override { return S_OK; }
    STDMETHODIMP EnableModeless(BOOL) override { return S_OK; }
    STDMETHODIMP TranslateAccelerator(LPMSG, WORD) override { return S_FALSE; }

private:
    HWND window_;
    ULONG references_ = 1;
};

// Tells what happens to the connection, and ends the message loop when it is over.
class Events final : public IDispatch {
public:
    STDMETHODIMP QueryInterface(REFIID id, void** object) override {
        if (!object) {
            return E_POINTER;
        }
        if (id == IID_IUnknown || id == IID_IDispatch || id == kRemoteDesktopEvents) {
            *object = static_cast<IDispatch*>(this);
            AddRef();
            return S_OK;
        }
        *object = nullptr;
        return E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return ++references_; }
    STDMETHODIMP_(ULONG) Release() override { return --references_; }

    STDMETHODIMP GetTypeInfoCount(UINT* count) override {
        *count = 0;
        return S_OK;
    }
    STDMETHODIMP GetTypeInfo(UINT, LCID, ITypeInfo** info) override {
        *info = nullptr;
        return E_NOTIMPL;
    }
    STDMETHODIMP GetIDsOfNames(REFIID, LPOLESTR*, UINT, LCID, DISPID*) override {
        return E_NOTIMPL;
    }
    STDMETHODIMP Invoke(DISPID id, REFIID, LCID, WORD, DISPPARAMS* parameters, VARIANT*, EXCEPINFO*,
                        UINT*) override {
        switch (id) {
            case kOnConnected:
                Say("Connected");
                break;
            case kOnLoginComplete:
                signedIn_ = true;
                Say("Signed in");
                break;
            case kOnDisconnected:
                if (leaving_) {
                    // Closed as asked: the session goes on, with nobody connected to it.
                    leaving_ = false;
                    away_ = true;
                    Say(std::format("Disconnected, as asked ({})", FirstNumber(parameters)));
                    break;
                }
                ended_ = true;
                reason_ = FirstNumber(parameters);
                PostQuitMessage(0);
                break;
            case kOnFatalError:
                Say(std::format("Fatal error {}", FirstNumber(parameters)));
                break;
            case kOnWarning:
                Say(std::format("Warning {}", FirstNumber(parameters)));
                break;
            case kOnLogonError:
                // Not always an error: the sessions that began well reported that the sign-in goes
                // on.
                if (const LONG message = FirstNumber(parameters); message != kSignInGoesOn) {
                    Say(std::format("Sign-in message {}", message));
                }
                break;
            default:
                break;
        }
        return S_OK;
    }

    bool signedIn() const noexcept { return signedIn_; }
    bool ended() const noexcept { return ended_; }
    LONG reason() const noexcept { return reason_; }

    // The next disconnection is the one asked for, and does not end the program.
    void ExpectDisconnect() noexcept { leaving_ = true; }
    // Whether the connection was closed as asked and has not been opened again.
    bool away() const noexcept { return away_; }
    void ComeBack() noexcept { away_ = false; }

private:
    static LONG FirstNumber(const DISPPARAMS* parameters) {
        if (!parameters || parameters->cArgs < 1) {
            return 0;
        }
        VARIANT number;
        VariantInit(&number);
        if (FAILED(
                VariantChangeType(&number, &parameters->rgvarg[parameters->cArgs - 1], 0, VT_I4))) {
            return 0;
        }
        return number.lVal;
    }

    ULONG references_ = 1;
    bool signedIn_ = false;
    bool ended_ = false;
    LONG reason_ = 0;
    bool leaving_ = false;
    bool away_ = false;
};

bool FileExists(const std::wstring& path) noexcept {
    return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

LRESULT CALLBACK HostProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_CLOSE) {
        PostQuitMessage(0);  // someone closed the window that --visible shows
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

HWND CreateHost(const Options& options) {
    WNDCLASSW host{};
    host.lpfnWndProc = HostProc;
    host.hInstance = GetModuleHandleW(nullptr);
    host.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    host.lpszClassName = L"PolarPinsSandboxSession";
    RegisterClassW(&host);
    const std::wstring title = L"Polar Pins: " + options.user + L" on " + options.address;
    // Out of sight unless asked for: not in the taskbar, never active, beyond the right edge of
    // the screen, and cloaked, so that DWM does not draw it at all. Half the size of the remote
    // desktop, which the control scales down to it.
    const DWORD style = options.visible ? 0 : WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    const int left = options.visible ? CW_USEDEFAULT
                                     : GetSystemMetrics(SM_XVIRTUALSCREEN) +
                                           GetSystemMetrics(SM_CXVIRTUALSCREEN);
    const HWND window = CreateWindowExW(
        style, host.lpszClassName, title.c_str(), WS_OVERLAPPEDWINDOW, left, 0, options.width / 2,
        options.height / 2, nullptr, nullptr, host.hInstance, nullptr);
    if (!window) {
        throw Failure("Cannot create the window for the control");
    }
    if (!options.visible) {
        const BOOL cloak = TRUE;
        Check(DwmSetWindowAttribute(window, DWMWA_CLOAK, &cloak, sizeof cloak),
              "Cloaking the window");
    }
    ShowWindow(window, options.visible ? SW_SHOWNORMAL : SW_SHOWNOACTIVATE);
    return window;
}

// The settings that do not name the computer and its screen.
void Configure(const ComPtr<IOleObject>& control, IDispatch* advanced, const Options& options,
               const std::wstring& password) {
    Put(advanced, L"ClearTextPassword", Variant::Text(password));
    Put(advanced, L"EnableCredSspSupport", Variant::Flag(true));
    // The computer has a certificate of its own, which nobody here could confirm.
    Put(advanced, L"AuthenticationLevel", Variant::Number(0));
    Put(advanced, L"SmartSizing", Variant::Flag(true));
    // Nothing of this computer goes into the session. An image on the clipboard here enabled
    // Paste on the Crop Board in a picture made there.
    for (const wchar_t* name :
         {L"RedirectClipboard", L"RedirectDrives", L"RedirectPrinters", L"RedirectPorts",
          L"RedirectSmartCards", L"RedirectDevices", L"RedirectPOSDevices",
          L"AudioCaptureRedirectionMode", L"GrabFocusOnConnect", L"EnableAutoReconnect"}) {
        Put(advanced, name, Variant::Flag(false));
    }
    Put(advanced, L"AudioRedirectionMode", Variant::Number(kNoSound));

    ComPtr<IMsRdpExtendedSettings> extended;
    Check(control.As(&extended), "Asking for the display scale");
    for (const auto& [name, value] : {std::pair{L"DesktopScaleFactor", options.scale},
                                      std::pair{L"DeviceScaleFactor", 100UL}}) {
        Variant number = Variant::Unsigned(value);
        Check(extended->put_Property(Variant::Text(name).value().bstrVal, number.get()),
              "Setting " + Narrow(name));
    }
}

// Closes the connection once the first file is there, and opens it again to the same session
// once the second one is and the control has told that the connection is closed. Each happens
// once. Nothing happens without the files.
class Cycle {
public:
    Cycle(const Options& options, HWND window, IDispatch* client, IDispatch* advanced,
          Events& events, const std::wstring& password) noexcept
        : options_(options),
          window_(window),
          client_(client),
          advanced_(advanced),
          events_(events),
          password_(password) {}

    bool asked() const noexcept { return !options_.disconnectFile.empty(); }
    // Whether the connection has been opened again.
    bool done() const noexcept { return reconnected_; }

    void Start() const {
        if (asked()) {
            SetTimer(window_, kFilesTimer, kFilesMilliseconds, nullptr);
        }
    }

    // Looks for the files, at every tick of the timer.
    void Follow() {
        if (!closing_) {
            if (events_.signedIn() && FileExists(options_.disconnectFile)) {
                closing_ = true;
                events_.ExpectDisconnect();
                Say("Closing the connection, as asked");
                Call(client_, L"Disconnect", DISPATCH_METHOD);
            }
        } else if (events_.away() && FileExists(options_.reconnectFile)) {
            KillTimer(window_, kFilesTimer);
            events_.ComeBack();
            reconnected_ = true;
            // Connecting again needs the password set again (docs/lessons.md).
            Put(advanced_, L"ClearTextPassword", Variant::Text(password_));
            Say("Connecting again to the same session");
            Call(client_, L"Connect", DISPATCH_METHOD);
        }
    }

private:
    const Options& options_;
    HWND window_;
    IDispatch* client_;
    IDispatch* advanced_;
    Events& events_;
    const std::wstring& password_;
    bool closing_ = false;
    bool reconnected_ = false;
};

// Says how the session ended. Whether it was signed out of on the other side.
bool ReportTheEnd(IDispatch* client, const Events& events, bool timedOut, UINT timeoutSeconds) {
    if (!events.ended()) {
        Say(timedOut ? std::format("The session has not ended in {} seconds", timeoutSeconds)
                     : std::string("The window was closed"));
        return false;
    }
    const LONG extendedReason =
        Call(client, L"ExtendedDisconnectReason", DISPATCH_PROPERTYGET).AsNumber();
    const bool signedOut =
        extendedReason == kSignedOutByProgram || extendedReason == kSignedOutByUser;
    std::string text = "signed out";
    // The control calls a sign-out an internal error.
    if (!signedOut) {
        std::array<VARIANT, 2> reasons{};  // in reverse order
        reasons[0].vt = VT_I4;
        reasons[0].lVal = extendedReason;
        reasons[1].vt = VT_UI4;
        reasons[1].ulVal = static_cast<ULONG>(events.reason());
        const Variant description = Call(client, L"GetErrorDescription", DISPATCH_METHOD, reasons);
        if (description.value().vt == VT_BSTR && description.value().bstrVal) {
            text = Narrow(description.value().bstrVal);
        }
    }
    Say(std::format("The session has ended: {} ({}, {})", text, events.reason(), extendedReason));
    return signedOut;
}

int Run(const Options& options, const std::wstring& password) {
    const HWND window = CreateHost(options);
    Site site(window);
    Events events;

    ComPtr<IOleObject> control;
    Check(CoCreateInstance(kRemoteDesktopControl, nullptr, CLSCTX_INPROC_SERVER,
                           IID_PPV_ARGS(&control)),
          "Creating the control of Remote Desktop");
    Check(control->SetClientSite(&site), "Giving the control its site");
    if (ComPtr<IPersistStreamInit> persist; SUCCEEDED(control.As(&persist))) {
        persist->InitNew();
    }
    RECT area{};
    GetClientRect(window, &area);
    Check(control->DoVerb(OLEIVERB_INPLACEACTIVATE, nullptr, &site, 0, window, &area),
          "Activating the control");

    ComPtr<IConnectionPointContainer> points;
    Check(control.As(&points), "Asking for the events");
    ComPtr<IConnectionPoint> point;
    Check(points->FindConnectionPoint(kRemoteDesktopEvents, &point), "Finding the events");
    DWORD cookie = 0;
    Check(point->Advise(&events, &cookie), "Listening to the events");

    ComPtr<IDispatch> client;
    Check(control.As(&client), "Asking for the settings");
    Put(client.Get(), L"Server", Variant::Text(options.address));
    Put(client.Get(), L"UserName", Variant::Text(options.user));
    Put(client.Get(), L"DesktopWidth", Variant::Number(options.width));
    Put(client.Get(), L"DesktopHeight", Variant::Number(options.height));

    const Variant advancedValue = Call(client.Get(), L"AdvancedSettings9", DISPATCH_PROPERTYGET);
    if (advancedValue.value().vt != VT_DISPATCH || !advancedValue.value().pdispVal) {
        throw Failure("The control has no advanced settings");
    }
    IDispatch* advanced = advancedValue.value().pdispVal;
    Configure(control, advanced, options, password);

    Say(std::format("Connecting to {} as {} at {}%", Narrow(options.address), Narrow(options.user),
                    options.scale));
    Call(client.Get(), L"Connect", DISPATCH_METHOD);
    SetTimer(window, kTimeoutTimer, options.timeoutSeconds * 1000, nullptr);
    Cycle cycle(options, window, client.Get(), advanced, events, password);
    cycle.Start();

    // Until the session ends, the window is closed or the time is over. Other windows of this
    // thread, such as those of the control, may have timers with the same numbers.
    bool timedOut = false;
    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        const bool tick = message.message == WM_TIMER && message.hwnd == window;
        if (tick && message.wParam == kTimeoutTimer) {
            timedOut = true;
            break;
        }
        if (tick && message.wParam == kFilesTimer) {
            cycle.Follow();
            continue;
        }
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    const bool signedOut = ReportTheEnd(client.Get(), events, timedOut, options.timeoutSeconds);
    const bool cycled = cycle.done() || !cycle.asked();
    if (!cycled) {
        Say("The connection was not closed and opened again");
    }

    point->Unadvise(cookie);
    control->Close(OLECLOSE_NOSAVE);
    control->SetClientSite(nullptr);
    control.Reset();
    DestroyWindow(window);
    return events.signedIn() && signedOut && cycled ? 0 : 1;
}

ULONG ParseNumber(const wchar_t* text) {
    wchar_t* end = nullptr;
    const unsigned long value = std::wcstoul(text, &end, 10);
    if (end == text || *end != L'\0' || value == 0) {
        throw std::invalid_argument("not a number");
    }
    return value;
}

Options ParseOptions(int argc, wchar_t** argv) {
    if (argc < 3) {
        throw std::invalid_argument("too few arguments");
    }
    Options options;
    options.address = argv[1];
    options.user = argv[2];
    int next = 3;
    while (next < argc) {
        const std::wstring_view option = argv[next++];
        if (option == L"--visible") {
            options.visible = true;
            continue;
        }
        if (next >= argc) {
            throw std::invalid_argument("an option without its value");
        }
        const wchar_t* value = argv[next++];
        if (option == L"--scale") {
            options.scale = ParseNumber(value);
        } else if (option == L"--timeout") {
            options.timeoutSeconds = static_cast<UINT>(ParseNumber(value));
        } else if (option == L"--size") {
            const std::wstring_view size = value;
            const size_t cross = size.find(L'x');
            if (cross == std::wstring_view::npos) {
                throw std::invalid_argument("a size without x");
            }
            const std::wstring width(size.substr(0, cross));
            const std::wstring height(size.substr(cross + 1));
            options.width = static_cast<LONG>(ParseNumber(width.c_str()));
            options.height = static_cast<LONG>(ParseNumber(height.c_str()));
        } else if (option == L"--disconnect-file") {
            options.disconnectFile = value;
        } else if (option == L"--reconnect-file") {
            options.reconnectFile = value;
        } else {
            throw std::invalid_argument("an unknown option");
        }
    }
    // A connection closed and never opened again would leave the program waiting until its time
    // is over.
    if (options.disconnectFile.empty() != options.reconnectFile.empty()) {
        throw std::invalid_argument("one of the two files");
    }
    return options;
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    Options options;
    try {
        options = ParseOptions(argc, argv);
    } catch (const std::invalid_argument&) {
        std::fprintf(stderr,
                     "Usage: polarpins_sandbox_session <address> <user> [--scale 200] "
                     "[--size 2560x1600] [--timeout 600] [--visible]\n"
                     "                                 "
                     "[--disconnect-file PATH --reconnect-file PATH]\n"
                     "The password comes on the standard input.\n");
        return 2;
    }
    std::string line;
    std::getline(std::cin, line);
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    std::wstring password = Widen(line);
    SecureZeroMemory(line.data(), line.size());

    int result = 1;
    const HRESULT ole = OleInitialize(nullptr);
    try {
        Check(ole, "Starting OLE");
        result = Run(options, password);
    } catch (const std::exception& failure) {
        std::fprintf(stderr, "%s\n", failure.what());
    }
    SecureZeroMemory(password.data(), password.size() * sizeof(wchar_t));
    if (SUCCEEDED(ole)) {
        OleUninitialize();
    }
    return result;
}

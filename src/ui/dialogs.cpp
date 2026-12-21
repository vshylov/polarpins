// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/dialogs.hpp"

#include <dlgs.h>
#include <objbase.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <wrl/client.h>
#include <wrl/implements.h>

#include <utility>

#include "core/pixel_buffer.hpp"
#include "ui/sounds.hpp"
#include "ui/strings.hpp"
#include "win/handles.hpp"

using Microsoft::WRL::ClassicCom;
using Microsoft::WRL::ComPtr;
using Microsoft::WRL::RuntimeClass;
using Microsoft::WRL::RuntimeClassFlags;

namespace polarpins::ui {
namespace {

// Windows remembers the last folder of the dialogs with this id, which is that
// of the backups, apart from the folder of the pictures.
constexpr GUID kBackupDialogs = {
    0xd6ce2a79, 0xc5bc, 0x4ccd, {0xbc, 0x7b, 0x5c, 0x58, 0xe0, 0x3d, 0x91, 0x0a}};

// Keeps the filter of all supported formats free of its long list of patterns.
// The dialog fills its file type box before it first shows a folder.
class AllPicturesNameKeeper
    : public RuntimeClass<RuntimeClassFlags<ClassicCom>, IFileDialogEvents> {
public:
    AllPicturesNameKeeper(std::wstring name, std::wstring patterns)
        : name_(std::move(name)), patterns_(std::move(patterns)) {}

    IFACEMETHODIMP OnFolderChange(IFileDialog* dialog) override {
        ComPtr<IOleWindow> window;
        HWND frame = nullptr;
        if (SUCCEEDED(dialog->QueryInterface(IID_PPV_ARGS(&window))) &&
            SUCCEEDED(window->GetWindow(&frame))) {
            if (const HWND fileTypes = GetDlgItem(frame, cmb1)) {
                ShowFilterNameOnly(fileTypes, name_, patterns_);
            }
        }
        return S_OK;
    }
    IFACEMETHODIMP OnFileOk(IFileDialog*) override { return E_NOTIMPL; }
    IFACEMETHODIMP OnFolderChanging(IFileDialog*, IShellItem*) override { return E_NOTIMPL; }
    IFACEMETHODIMP OnSelectionChange(IFileDialog*) override { return E_NOTIMPL; }
    IFACEMETHODIMP OnShareViolation(IFileDialog*, IShellItem*,
                                    FDE_SHAREVIOLATION_RESPONSE*) override {
        return E_NOTIMPL;
    }
    IFACEMETHODIMP OnTypeChange(IFileDialog*) override { return E_NOTIMPL; }
    IFACEMETHODIMP OnOverwrite(IFileDialog*, IShellItem*, FDE_OVERWRITE_RESPONSE*) override {
        return E_NOTIMPL;
    }

private:
    std::wstring name_;
    std::wstring patterns_;
};

std::optional<std::wstring> FileSystemPath(IShellItem* item) {
    PWSTR rawName = nullptr;
    if (FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &rawName))) {
        return std::nullopt;
    }
    const win::UniqueCoTaskMem<wchar_t> name(rawName);
    return std::wstring(name.get());
}

// Both kinds of dialogs: those that open files, and the one that saves them.
template <typename Dialog>
ComPtr<Dialog> CreateFileDialog(const CLSID& kind, const wchar_t* title,
                                FILEOPENDIALOGOPTIONS extraOptions) {
    ComPtr<Dialog> dialog;
    if (FAILED(CoCreateInstance(kind, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) {
        return nullptr;
    }
    FILEOPENDIALOGOPTIONS options = 0;
    dialog->GetOptions(&options);
    dialog->SetOptions(options | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST | extraOptions);
    dialog->SetTitle(title);
    return dialog;
}

ComPtr<IFileOpenDialog> CreateOpenDialog(const wchar_t* title, FILEOPENDIALOGOPTIONS extraOptions) {
    return CreateFileDialog<IFileOpenDialog>(CLSID_FileOpenDialog, title, extraOptions);
}

std::optional<std::wstring> ShowBackupDialog(IFileDialog* dialog, HWND owner) {
    if (!dialog) {
        return std::nullopt;
    }
    const COMDLG_FILTERSPEC filter{strings::kBackupFilter, L"*.zip"};
    dialog->SetFileTypes(1, &filter);
    dialog->SetDefaultExtension(L"zip");
    dialog->SetClientGuid(kBackupDialogs);
    ComPtr<IShellItem> documents;
    if (SUCCEEDED(SHGetKnownFolderItem(FOLDERID_Documents, KF_FLAG_DEFAULT, nullptr,
                                       IID_PPV_ARGS(&documents)))) {
        dialog->SetDefaultFolder(documents.Get());
    }
    SetForegroundWindow(owner);
    ComPtr<IShellItem> result;
    if (FAILED(dialog->Show(owner)) || FAILED(dialog->GetResult(&result))) {
        return std::nullopt;
    }
    return FileSystemPath(result.Get());
}

// A message box with the icon of an error. Windows makes the sound of an error for MB_ICONERROR,
// and none for an icon that the program names, which can be the same one.
int ShowErrorBox(HWND owner, const std::wstring& text, UINT style) {
    const std::wstring title = strings::kError.str();
    MSGBOXPARAMSW box{sizeof(box)};
    box.hwndOwner = owner;
    box.lpszText = text.c_str();
    box.lpszCaption = title.c_str();
    box.dwStyle = style | MB_SETFOREGROUND | (sounds::AreMuted() ? MB_USERICON : MB_ICONERROR);
    box.lpszIcon = IDI_ERROR;
    return MessageBoxIndirectW(&box);
}

}  // namespace

std::vector<std::wstring> ShowOpenPicturesDialog(HWND owner) {
    std::vector<std::wstring> files;
    const ComPtr<IFileOpenDialog> dialog =
        CreateOpenDialog(strings::kOpenDialogTitle, FOS_ALLOWMULTISELECT | FOS_FILEMUSTEXIST);
    if (!dialog) {
        return files;
    }
    // The dialog keeps pointers to these strings, so they live as long as it does.
    const std::wstring allPictures = strings::kFilterAllPictures.str();
    const std::wstring allPatterns = core::AllPicturePatterns();
    std::vector<std::pair<std::wstring, std::wstring>> texts;
    texts.emplace_back(allPictures, allPatterns);
    for (const core::PictureFormat& format : core::PictureFormats()) {
        texts.emplace_back(format.name, format.patterns);
    }
    texts.emplace_back(strings::kFilterAllFiles.str(), L"*.*");
    std::vector<COMDLG_FILTERSPEC> filters;
    filters.reserve(texts.size());
    for (const auto& [name, patterns] : texts) {
        filters.push_back({name.c_str(), patterns.c_str()});
    }
    dialog->SetFileTypes(static_cast<UINT>(filters.size()), filters.data());

    const ComPtr<IFileDialogEvents> events =
        Microsoft::WRL::Make<AllPicturesNameKeeper>(allPictures, allPatterns);
    DWORD cookie = 0;
    const bool advised = events && SUCCEEDED(dialog->Advise(events.Get(), &cookie));

    SetForegroundWindow(owner);
    ComPtr<IShellItemArray> results;
    const HRESULT shown = dialog->Show(owner);
    if (advised) {
        dialog->Unadvise(cookie);
    }
    if (FAILED(shown) || FAILED(dialog->GetResults(&results))) {
        return files;
    }
    DWORD count = 0;
    results->GetCount(&count);
    for (DWORD i = 0; i < count; ++i) {
        ComPtr<IShellItem> item;
        if (SUCCEEDED(results->GetItemAt(i, &item))) {
            if (auto path = FileSystemPath(item.Get())) {
                files.push_back(std::move(*path));
            }
        }
    }
    return files;
}

void ShowFilterNameOnly(HWND fileTypes, std::wstring_view name, std::wstring_view patterns) {
    const std::wstring plain(name);
    const std::wstring added = plain + L" (" + std::wstring(patterns) + L")";
    const int count = static_cast<int>(SendMessageW(fileTypes, CB_GETCOUNT, 0, 0));
    for (int item = 0; item < count; ++item) {
        const LRESULT length = SendMessageW(fileTypes, CB_GETLBTEXTLEN, item, 0);
        if (length != static_cast<LRESULT>(added.size())) {
            continue;
        }
        std::vector<wchar_t> text(added.size() + 1);
        SendMessageW(fileTypes, CB_GETLBTEXT, item, reinterpret_cast<LPARAM>(text.data()));
        if (added != text.data()) {
            continue;
        }
        const LRESULT data = SendMessageW(fileTypes, CB_GETITEMDATA, item, 0);
        const LRESULT selected = SendMessageW(fileTypes, CB_GETCURSEL, 0, 0);
        SendMessageW(fileTypes, CB_DELETESTRING, item, 0);
        SendMessageW(fileTypes, CB_INSERTSTRING, item, reinterpret_cast<LPARAM>(plain.c_str()));
        SendMessageW(fileTypes, CB_SETITEMDATA, item, data);
        SendMessageW(fileTypes, CB_SETCURSEL, selected, 0);
        return;
    }
}

std::optional<std::wstring> ShowSaveBackupDialog(HWND owner, const std::wstring& fileName) {
    const ComPtr<IFileSaveDialog> dialog = CreateFileDialog<IFileSaveDialog>(
        CLSID_FileSaveDialog, strings::kBackupDialogTitle, FOS_OVERWRITEPROMPT);
    if (dialog) {
        dialog->SetFileName(fileName.c_str());
    }
    return ShowBackupDialog(dialog.Get(), owner);
}

std::optional<std::wstring> ShowOpenBackupDialog(HWND owner) {
    const ComPtr<IFileOpenDialog> dialog =
        CreateOpenDialog(strings::kRestoreDialogTitle, FOS_FILEMUSTEXIST);
    return ShowBackupDialog(dialog.Get(), owner);
}

void ShowErrorMessage(HWND owner, const std::wstring& text) {
    ShowErrorBox(owner, text, MB_OK);
}

bool AskToRetry(const std::wstring& text) {
    return ShowErrorBox(nullptr, text, MB_RETRYCANCEL | MB_TASKMODAL) == IDRETRY;
}

}  // namespace polarpins::ui

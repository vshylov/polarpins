// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <unknwn.h>

#include <initializer_list>
#include <tuple>

namespace polarpins::win {

// A COM object of the program with the interfaces given: what it answers to QueryInterface, and
// the count of its references, which begins at one for whoever made it, to be taken over with
// ComPtr::Attach. WRL's RuntimeClass does the same through a hierarchy of seven classes and
// more, which analyzers count against every class made with it.
template <typename... Interfaces>
class ComObject : public Interfaces... {
public:
    ComObject() = default;
    ComObject(const ComObject&) = delete;
    ComObject& operator=(const ComObject&) = delete;

    IFACEMETHODIMP QueryInterface(REFIID iid, void** object) override {
        if (!object) {
            return E_POINTER;
        }
        // Each interface has an IUnknown of its own: the first one is the object's.
        IUnknown* found = iid == __uuidof(IUnknown) ? static_cast<First*>(this) : nullptr;
        for (IUnknown* offered : {Offered<Interfaces>(iid)...}) {
            found = found ? found : offered;
        }
        *object = found;
        if (!found) {
            return E_NOINTERFACE;
        }
        AddRef();
        return S_OK;
    }

    IFACEMETHODIMP_(ULONG) AddRef() override {
        return static_cast<ULONG>(InterlockedIncrement(&references_));
    }

    IFACEMETHODIMP_(ULONG) Release() override {
        const LONG left = InterlockedDecrement(&references_);
        if (left == 0) {
            delete this;  // as COM has it: the last reference that goes takes the object along
        }
        return static_cast<ULONG>(left);
    }

protected:
    virtual ~ComObject() = default;

private:
    using First = std::tuple_element_t<0, std::tuple<Interfaces...>>;

    // The object as the interface, if that is the one asked for.
    template <typename Interface>
    IUnknown* Offered(REFIID iid) {
        return iid == __uuidof(Interface) ? static_cast<Interface*>(this) : nullptr;
    }

    LONG references_ = 1;
};

}  // namespace polarpins::win

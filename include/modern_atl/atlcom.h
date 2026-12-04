// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Minimal cleanroom COM object/map shim for event sink classes.
#pragma once

#include "atlbase.h"
#include <new>

extern ATL::CComModule _Module;

namespace ATL {

class CComObjectRoot {
public:
    LONG m_dwRef = 0;

    ULONG InternalAddRef() noexcept { return InterlockedIncrement(&m_dwRef); }
    ULONG InternalRelease() noexcept { return InterlockedDecrement(&m_dwRef); }
};

template <class Base>
class CComObject : public Base {
public:
    CComObject(void * = nullptr) { _Module.Lock(); }
    virtual ~CComObject() {
        this->m_dwRef = 1;
        _Module.Unlock();
    }

    STDMETHOD_(ULONG, AddRef)() override { return this->InternalAddRef(); }
    STDMETHOD_(ULONG, Release)() override {
        ULONG l = this->InternalRelease();
        if (l == 0) {
            delete this;
        }
        return l;
    }
    STDMETHOD(QueryInterface)(REFIID iid, void ** ppvObject) override {
        if (ppvObject == nullptr) return E_POINTER;
        IUnknown * result = this->FindInterface(iid);
        *ppvObject = result;
        if (result == nullptr) return E_NOINTERFACE;
        result->AddRef();
        return S_OK;
    }

    static HRESULT WINAPI CreateInstance(CComObject<Base> ** pp) {
        if (pp == nullptr) {
            return E_POINTER;
        }
        *pp = new (std::nothrow) CComObject<Base>();
        return (*pp != nullptr) ? S_OK : E_OUTOFMEMORY;
    }
};

} // namespace ATL

#define BEGIN_COM_MAP(cls) \
    IUnknown * GetUnknown() noexcept { return FindInterface(IID_IUnknown); } \
    IUnknown * FindInterface(REFIID iid) noexcept { \
        bool want_unknown = InlineIsEqualGUID(iid, IID_IUnknown) != 0;

#define COM_INTERFACE_ENTRY(iface) \
        if (want_unknown || InlineIsEqualGUID(iid, __uuidof(iface))) return static_cast<iface *>(this);

#define END_COM_MAP() \
        return nullptr; \
    }

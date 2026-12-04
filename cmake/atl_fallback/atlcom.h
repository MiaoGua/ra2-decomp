// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Minimal cleanroom COM object/map shim for event sink classes when ATL is not installed.
#pragma once

#include <atlbase.h>

extern ATL::CComModule _Module;

namespace ATL {

class CComObjectRoot {
public:
    ULONG m_dwRef = 0;

    ULONG InternalAddRef() noexcept { return InterlockedIncrement(reinterpret_cast<LONG *>(&m_dwRef)); }
    ULONG InternalRelease() noexcept { return InterlockedDecrement(reinterpret_cast<LONG *>(&m_dwRef)); }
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
        return this->_InternalQueryInterface(iid, ppvObject);
    }

    static HRESULT WINAPI CreateInstance(CComObject<Base> ** pp) {
        if (pp == nullptr) {
            return E_POINTER;
        }
        *pp = new CComObject<Base>();
        return (*pp != nullptr) ? S_OK : E_OUTOFMEMORY;
    }
};

} // namespace ATL

#define BEGIN_COM_MAP(cls) \
    IUnknown * GetUnknown() noexcept { return _GetRawUnknown(); } \
    HRESULT _InternalQueryInterface(REFIID iid, void ** ppvObject) { \
        if (ppvObject == nullptr) return E_POINTER; \
        *ppvObject = nullptr; \
        if (InlineIsEqualGUID(iid, IID_IUnknown)) { \
            IUnknown * unk = _GetRawUnknown(); \
            unk->AddRef(); \
            *ppvObject = unk; \
            return S_OK; \
        }

#define COM_INTERFACE_ENTRY(iface) \
        if (InlineIsEqualGUID(iid, __uuidof(iface))) { \
            iface * pIface = static_cast<iface *>(this); \
            pIface->AddRef(); \
            *ppvObject = pIface; \
            return S_OK; \
        } \
        auto _GetRawUnknown_Helper_##__LINE__ = [this]() -> IUnknown * { return static_cast<iface *>(this); }; \
        IUnknown * _first_unk = _GetRawUnknown_Helper_##__LINE__(); \
        (void)_first_unk;

// Helper overloaded for single-interface sinks used in wonline.cpp:
// Re-define BEGIN_COM_MAP / COM_INTERFACE_ENTRY / END_COM_MAP cleanly without line lambdas.
#undef BEGIN_COM_MAP
#undef COM_INTERFACE_ENTRY

#define BEGIN_COM_MAP(cls) \
    IUnknown * GetUnknown() noexcept { \
        IUnknown * pUnk = nullptr; \
        _InternalQueryInterface(IID_IUnknown, reinterpret_cast<void **>(&pUnk)); \
        if (pUnk != nullptr) pUnk->Release(); \
        return pUnk; \
    } \
    HRESULT _InternalQueryInterface(REFIID iid, void ** ppvObject) { \
        if (ppvObject == nullptr) return E_POINTER; \
        *ppvObject = nullptr; \
        bool _want_unk = InlineIsEqualGUID(iid, IID_IUnknown) != 0;

#define COM_INTERFACE_ENTRY(iface) \
        if (_want_unk || InlineIsEqualGUID(iid, __uuidof(iface))) { \
            iface * pIface = static_cast<iface *>(this); \
            pIface->AddRef(); \
            *ppvObject = pIface; \
            return S_OK; \
        }

#define END_COM_MAP() \
        return E_NOINTERFACE; \
    }

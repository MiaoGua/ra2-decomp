// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Minimal cleanroom COM smart-pointer and module shim when optional ATL is absent.
#pragma once

#include <windows.h>
#include <objbase.h>
#include <ocidl.h>

#ifndef ATLASSERT
#define ATLASSERT(expr) ((void)0)
#endif

namespace ATL {

template <class T>
class CComPtr {
public:
    T * p;

    CComPtr() noexcept : p(nullptr) {}
    CComPtr(T * lp) noexcept : p(lp) {
        if (p != nullptr) {
            p->AddRef();
        }
    }
    CComPtr(const CComPtr<T> & lp) noexcept : p(lp.p) {
        if (p != nullptr) {
            p->AddRef();
        }
    }
    ~CComPtr() {
        if (p != nullptr) {
            p->Release();
        }
    }
    void Release() noexcept {
        T * tmp = p;
        if (tmp != nullptr) {
            p = nullptr;
            tmp->Release();
        }
    }
    operator T *() const noexcept { return p; }
    T & operator*() const noexcept { return *p; }
    T ** operator&() noexcept { return &p; }
    T * operator->() const noexcept { return p; }
    bool operator!() const noexcept { return p == nullptr; }
    T * operator=(T * lp) noexcept {
        if (lp != nullptr) {
            lp->AddRef();
        }
        if (p != nullptr) {
            p->Release();
        }
        p = lp;
        return p;
    }
    T * operator=(const CComPtr<T> & lp) noexcept {
        return (*this = lp.p);
    }
};

class CComModule {
public:
    HINSTANCE m_hInst = nullptr;
    LONG m_nLockCnt = 0;

    HRESULT Init(void *, HINSTANCE h, const GUID * = nullptr) noexcept {
        m_hInst = h;
        m_nLockCnt = 0;
        return S_OK;
    }
    void Term() noexcept {}
    LONG Lock() noexcept { return InterlockedIncrement(&m_nLockCnt); }
    LONG Unlock() noexcept { return InterlockedDecrement(&m_nLockCnt); }
};

inline HRESULT AtlAdvise(IUnknown * pUnkCP, IUnknown * pUnk, const IID & iid, LPDWORD pdw) {
    if (pUnkCP == nullptr) {
        return E_INVALIDARG;
    }
    CComPtr<IConnectionPointContainer> pCPC;
    CComPtr<IConnectionPoint> pCP;
    HRESULT hRes = pUnkCP->QueryInterface(IID_IConnectionPointContainer, reinterpret_cast<void **>(&pCPC));
    if (SUCCEEDED(hRes)) {
        hRes = pCPC->FindConnectionPoint(iid, &pCP);
    }
    if (SUCCEEDED(hRes)) {
        hRes = pCP->Advise(pUnk, pdw);
    }
    return hRes;
}

inline HRESULT AtlUnadvise(IUnknown * pUnkCP, const IID & iid, DWORD dw) {
    if (pUnkCP == nullptr) {
        return E_INVALIDARG;
    }
    CComPtr<IConnectionPointContainer> pCPC;
    CComPtr<IConnectionPoint> pCP;
    HRESULT hRes = pUnkCP->QueryInterface(IID_IConnectionPointContainer, reinterpret_cast<void **>(&pCPC));
    if (SUCCEEDED(hRes)) {
        hRes = pCPC->FindConnectionPoint(iid, &pCP);
    }
    if (SUCCEEDED(hRes)) {
        hRes = pCP->Unadvise(dw);
    }
    return hRes;
}

} // namespace ATL

using ATL::CComModule;
using ATL::CComPtr;
using ATL::AtlAdvise;
using ATL::AtlUnadvise;

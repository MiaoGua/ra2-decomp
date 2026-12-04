/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "iswizzle.h"
#include "vector.h"
#include "win.h"
#ifdef RA2_MODERN_BUILD
#include <cstdint>
#ifdef _WIN64
#include <unordered_map>
#endif
#endif

class SwizzlePointerClass
{
	public:
#ifdef RA2_MODERN_BUILD
		SwizzlePointerClass(uintptr_t id = 0, void *pointer = NULL) : ID(id), Pointer(pointer) {}
#else
		SwizzlePointerClass(LONG id = 0, void *pointer = NULL) : ID(id), Pointer(pointer) {}
#endif

#if defined(RA2_MODERN_BUILD) && defined(_WIN64)
		bool Compact = false;

		bool operator==(const SwizzlePointerClass &that) const { return ID == that.ID && Compact == that.Compact; }
		bool operator!=(const SwizzlePointerClass &that) const { return !(*this == that); }
		bool operator<(const SwizzlePointerClass &that) const {
			return ID < that.ID || (ID == that.ID && Compact < that.Compact);
		}
		bool operator>(const SwizzlePointerClass &that) const { return that < *this; }
#else
		bool operator==(const SwizzlePointerClass &that) const { return(ID == that.ID); }
		bool operator!=(const SwizzlePointerClass &that) const { return(ID != that.ID); }
		bool operator<(const SwizzlePointerClass &that) const { return(ID < that.ID); }
		bool operator>(const SwizzlePointerClass &that) const { return(ID > that.ID); }
#endif
	public:
		/*
		 * This is the swizzle ID this entry is keyed by -- the address the object occupied
		 * when the game was saved. Both of the swizzler's tables are sorted on it so that
		 * they can be walked in step.
		 */
#ifdef RA2_MODERN_BUILD
		uintptr_t ID;
#else
		LONG ID;
#endif

		/*
		 * This is the address this entry carries. In a request it is the pointer that needs
		 * fixing up; in an announcement it is where the object was loaded to.
		 */
		void *Pointer;
};


class SwizzleManagerClass : public ISwizzle
{
	public:
		SwizzleManagerClass(void);
		~SwizzleManagerClass(void);

		virtual LONG STDMETHODCALLTYPE QueryInterface(REFIID riid, LPVOID * ppvObject) override;
		virtual ULONG STDMETHODCALLTYPE AddRef(void) override { return(1); }
		virtual ULONG STDMETHODCALLTYPE Release(void) override { return(1); }

		virtual HRESULT STDMETHODCALLTYPE Reset(void) override;

		virtual HRESULT STDMETHODCALLTYPE Swizzle(void **pointer);
		virtual HRESULT STDMETHODCALLTYPE Fetch_Swizzle_ID(void *pointer, LONG *id) override;
		virtual HRESULT STDMETHODCALLTYPE Here_I_Am(LONG id, void *pointer) override;
		virtual HRESULT STDMETHODCALLTYPE Save_Interface(IStream *stream, IUnknown *pointer) override { return(E_NOTIMPL); }
		virtual HRESULT STDMETHODCALLTYPE Load_Interface(IStream *stream, CLSID *riid, void **pointer) { return(E_NOTIMPL); }
		virtual HRESULT STDMETHODCALLTYPE Get_Save_Size(int *size) override;

#ifdef RA2_MODERN_BUILD
		void Discard();
#ifdef _WIN64
		HRESULT Swizzle_Native(void **pointer);
		HRESULT Announce_INI(const char *name, void *pointer);
		HRESULT Announce_Native(uintptr_t saved_address, void *pointer);
#endif
#endif

	private:
#ifdef RA2_MODERN_BUILD
#ifdef _WIN64
		HRESULT Queue_Request(uintptr_t id, void **pointer, bool compact);
		bool FailedRequest = false;
		std::unordered_map<void *, LONG> CompactIDs;
#endif
#endif
#ifdef RA2_MODERN_BUILD
		HRESULT Process_Tables(void);
#else
		void Process_Tables(void);
#endif

		/*
		 * These are the pointers read back from the save file that still hold a swizzle ID
		 * instead of a real address. They are filled in and the list emptied when the
		 * tables are processed.
		 */
		DynamicVectorClass<SwizzlePointerClass> RequestTable;

		/*
		 * These are the addresses the loaded objects have announced themselves at. Every
		 * request is matched against this list to discover what its swizzle ID now stands
		 * for.
		 */
		DynamicVectorClass<SwizzlePointerClass> PointerTable;
};


extern SwizzleManagerClass Swizzler;

template<class T>
inline void Swizzle_Pointer(T **ptr)
{
#if defined(RA2_MODERN_BUILD) && defined(_WIN64)
	Swizzler.Swizzle_Native(static_cast<void **>(static_cast<void *>(ptr)));
#else
	Swizzler.Swizzle((void**)ptr);
#endif
}

template<class T>
inline void Swizzle_Here_I_Am(LONG id, T *ptr)
{
	Swizzler.Here_I_Am(id, (void*)ptr);
}

#ifdef RA2_MODERN_BUILD
#ifdef _WIN64
HRESULT Write_Native_Object(IStream *stream, const void *object, ULONG size);
HRESULT Read_Native_Object(IStream *stream, void *object, ULONG size, void *first_member);
#endif
#endif

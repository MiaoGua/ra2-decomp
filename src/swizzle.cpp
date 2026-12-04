// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "swizzle.h"
#include "vector.h"
#ifdef RA2_MODERN_BUILD
#include <cstdint>
#ifdef _WIN64
#include <charconv>
#include <memory>
#endif
#endif

SwizzleManagerClass Swizzler;

// SYNTHETIC: GAMEMD 0x006CF070 SYMBOL
// _$E4

// SYNTHETIC: GAMEMD 0x006CF0F0 SYMBOL
// _$E2

// FUNCTION: GAMEMD 0x006CF180
SwizzleManagerClass::SwizzleManagerClass(void)
{
	RequestTable.Set_Growth_Step(1000);
	PointerTable.Set_Growth_Step(1000);
}

// FUNCTION: GAMEMD 0x006CF1D0
SwizzleManagerClass::~SwizzleManagerClass(void)
{
	Process_Tables();
}

// FUNCTION: GAMEMD 0x006CF230
HRESULT STDMETHODCALLTYPE SwizzleManagerClass::Reset(void)
{
#ifdef RA2_MODERN_BUILD
#ifdef _WIN64
	CompactIDs.clear();
#endif
	return Process_Tables();
#else
	Process_Tables();

	return(S_OK);
#endif
}

// FUNCTION: GAMEMD 0x006CF240
HRESULT STDMETHODCALLTYPE SwizzleManagerClass::Swizzle(void **pointer)
{
	if (pointer == NULL) {
		return(E_POINTER);
	}

#ifdef RA2_MODERN_BUILD
	uintptr_t id = reinterpret_cast<uintptr_t>(*pointer);
#ifdef _WIN64
	// A COM slot holds a serialized LONG. Native object images use Swizzle_Native for all addresses.
	if (id <= UINT32_MAX) return Queue_Request(id, pointer, true);
	if (static_cast<intptr_t>(id) == static_cast<LONG>(id)) {
		return Queue_Request(static_cast<DWORD>(id), pointer, true);
	}
	return Swizzle_Native(pointer);
#endif
#else
	LONG id = LONG(*pointer);
#endif
	if (!id) {
		return(S_OK);
	}

	SwizzlePointerClass pair(id, pointer);
#ifdef RA2_MODERN_BUILD
	if (!RequestTable.Add(pair)) return E_OUTOFMEMORY;
#else
	RequestTable.Add(pair);
#endif

	*pointer = NULL;

	return(S_OK);
}

// FUNCTION: GAMEMD 0x006CF2C0
HRESULT STDMETHODCALLTYPE SwizzleManagerClass::Here_I_Am(LONG id, void *pointer)
{
#ifdef RA2_MODERN_BUILD
	SwizzlePointerClass pair(static_cast<DWORD>(id), pointer);
#ifdef _WIN64
	pair.Compact = true;
#endif
	return PointerTable.Add(pair) ? S_OK : E_OUTOFMEMORY;
#else
	SwizzlePointerClass pair;
	pair.Pointer = pointer;
	pair.ID = id;
	PointerTable.Add(pair);

	return(S_OK);
#endif
}

#ifdef RA2_MODERN_BUILD
void SwizzleManagerClass::Discard()
{
	RequestTable.Clear();
	PointerTable.Clear();
#ifdef _WIN64
	CompactIDs.clear();
	FailedRequest = false;
#endif
}

#ifdef _WIN64
HRESULT SwizzleManagerClass::Queue_Request(uintptr_t id, void **pointer, bool compact)
{
	if (!id) return S_OK;
	SwizzlePointerClass request(id, pointer);
	request.Compact = compact;
	*pointer = nullptr;
	if (RequestTable.Add(request)) return S_OK;
	FailedRequest = true;
	return E_OUTOFMEMORY;
}

HRESULT SwizzleManagerClass::Swizzle_Native(void **pointer)
{
	if (!pointer) return E_POINTER;
	return Queue_Request(reinterpret_cast<uintptr_t>(*pointer), pointer, false);
}

HRESULT SwizzleManagerClass::Announce_INI(const char *name, void *pointer)
{
	uintptr_t id = 0;
	auto result = std::from_chars(name, name + strlen(name), id, 16);
	if (result.ec == std::errc::result_out_of_range) return E_INVALIDARG;
	return id ? Announce_Native(id, pointer) : S_OK;
}

HRESULT SwizzleManagerClass::Announce_Native(uintptr_t saved_address, void *pointer)
{
	SwizzlePointerClass pair(saved_address, pointer);
	return PointerTable.Add(pair) ? S_OK : E_OUTOFMEMORY;
}
#endif
#endif

// FUNCTION: GAMEMD 0x006CF320
int __cdecl ptr_compare_func(const void *ptr1, const void *ptr2)
{
	const SwizzlePointerClass *p1 = static_cast<const SwizzlePointerClass *>(ptr1);
	const SwizzlePointerClass *p2 = static_cast<const SwizzlePointerClass *>(ptr2);

#ifdef RA2_MODERN_BUILD
	if (*p1 == *p2) {
		return(0);
	}
	if (*p1 < *p2) {
		return(-1);
	}
	return(1);
#else
	if (p1->ID == p2->ID) {
		return(0);
	}
	if (p1->ID < p2->ID) {
		return(-1);
	}
	return(1);
#endif
}

// FUNCTION: GAMEMD 0x006CF350
#ifdef RA2_MODERN_BUILD
HRESULT SwizzleManagerClass::Process_Tables(void)
{
	if (PointerTable.Count() > 1) {
		qsort(&PointerTable[0], PointerTable.Count(), sizeof(SwizzlePointerClass), ptr_compare_func);
	}
	if (RequestTable.Count() > 1) {
		qsort(&RequestTable[0], RequestTable.Count(), sizeof(SwizzlePointerClass), ptr_compare_func);
	}

	HRESULT result = S_OK;
#ifdef _WIN64
	if (FailedRequest) result = E_OUTOFMEMORY;
	FailedRequest = false;
#endif
	int index = 0;
	for (int i = 0; i < RequestTable.Count(); ++i) {
		const SwizzlePointerClass &request = RequestTable[i];
		while (index < PointerTable.Count() && PointerTable[index] < request) {
			++index;
		}
		if (index < PointerTable.Count() && PointerTable[index] == request) {
			*static_cast<void **>(request.Pointer) = PointerTable[index].Pointer;
		} else {
			result = E_FAIL;
		}
	}

	RequestTable.Clear();
	PointerTable.Clear();
	return result;
}
#else
void SwizzleManagerClass::Process_Tables(void)
{
	if (RequestTable.Count() != 0) {
		if (PointerTable.Count() > 0) {
			qsort(&PointerTable[0], PointerTable.Count(), sizeof(SwizzlePointerClass), ptr_compare_func);
		}
		if (RequestTable.Count() > 0) {
			qsort(&RequestTable[0], RequestTable.Count(), sizeof(SwizzlePointerClass), ptr_compare_func);
		}

		int pointer_count = PointerTable.Count();
		SwizzlePointerClass *pointer_entry = &PointerTable[0];

		int request_count = RequestTable.Count();
		SwizzlePointerClass *request_entry = &RequestTable[0];

		while (request_count > 0) {
			LONG req_id = request_entry->ID;
			LONG ptr_id = pointer_entry->ID;

			if (req_id == ptr_id) {
				LONG *ptr = (LONG *)request_entry->Pointer;
				*ptr = (LONG)pointer_entry->Pointer;

				request_entry++;
				request_count--;
				continue;
			}

			while (req_id > ptr_id) {
				pointer_entry++;
				pointer_count--;
				ptr_id = pointer_entry->ID;
			}

			ptr_id = pointer_entry->ID;

			if (req_id != ptr_id) {
				volatile int div_zero = 0;
				div_zero = 1 / div_zero;
			}
		}

		RequestTable.Clear();
		PointerTable.Clear();
	}
}
#endif

// FUNCTION: GAMEMD 0x006CF410
HRESULT STDMETHODCALLTYPE SwizzleManagerClass::Get_Save_Size(int *size)
{
	if (size == NULL) {
		return(E_POINTER);
	}

	*size = sizeof(int);
	return(S_OK);
}

// FUNCTION: GAMEMD 0x006CF430
LONG STDMETHODCALLTYPE SwizzleManagerClass::QueryInterface(REFIID riid, LPVOID * ppvObject)
{
	if (ppvObject == NULL) {
		return(E_POINTER);
	}

	if ( riid != IID_ISwizzle && riid != IID_IUnknown) {
		return(E_NOINTERFACE);
	}

	*ppvObject = reinterpret_cast<ISwizzle *>(this);

	reinterpret_cast<IUnknown *>(*ppvObject)->AddRef();
	return(S_OK);
}

// FUNCTION: GAMEMD 0x006CF490
HRESULT STDMETHODCALLTYPE SwizzleManagerClass::Fetch_Swizzle_ID(void *pointer, LONG *id)
{
	if (pointer != NULL && id != 0) {
#ifdef RA2_MODERN_BUILD
#ifdef _WIN64
		auto found = CompactIDs.find(pointer);
		if (found != CompactIDs.end()) {
			*id = found->second;
			return S_OK;
		}
		if (CompactIDs.size() >= LONG_MAX) return E_OUTOFMEMORY;
		LONG next = static_cast<LONG>(CompactIDs.size() + 1);
		try {
			CompactIDs.emplace(pointer, next);
		} catch (const std::bad_alloc &) {
			return E_OUTOFMEMORY;
		}
		*id = next;
#else
		*id = static_cast<LONG>(reinterpret_cast<uintptr_t>(pointer));
#endif
#else
		*id = (LONG)pointer;
#endif
		return(S_OK);
	}

	return(E_POINTER);
}

#ifdef RA2_MODERN_BUILD
#ifdef _WIN64
HRESULT Write_Native_Object(IStream *stream, const void *object, ULONG size)
{
	uintptr_t key = reinterpret_cast<uintptr_t>(object);
	ULONG count;
	HRESULT result = stream->Write(&key, sizeof(key), &count);
	if (FAILED(result)) return result;
	if (count != sizeof(key)) return STG_E_WRITEFAULT;
	result = stream->Write(object, size, &count);
	if (FAILED(result)) return result;
	return count == size ? S_OK : STG_E_WRITEFAULT;
}

HRESULT Read_Native_Object(IStream *stream, void *object, ULONG size, void *first_member)
{
	uintptr_t saved_address;
	ULONG count;
	HRESULT result = stream->Read(&saved_address, sizeof(saved_address), &count);
	if (FAILED(result)) return result;
	if (count != sizeof(saved_address)) return STG_E_READFAULT;

	std::unique_ptr<unsigned char[]> image(new(std::nothrow) unsigned char[size]);
	if (!image) return E_OUTOFMEMORY;
	result = stream->Read(image.get(), size, &count);
	if (FAILED(result)) return result;
	if (count != size) return STG_E_READFAULT;

	size_t prefix = static_cast<unsigned char *>(first_member) - static_cast<unsigned char *>(object);
	if (prefix > size) return E_UNEXPECTED;
	result = Swizzler.Announce_Native(saved_address, object);
	if (SUCCEEDED(result)) {
		// Keep the live base-interface vptrs until the derived no-init constructor restores its own.
		memcpy(first_member, image.get() + prefix, size - prefix);
	}
	return result;
}
#endif
#endif

// FUNCTION: GAMEMD 0x006CF4B0
// SwizzleManagerClass::AddRef
// FUNCTION: GAMEMD 0x006CF4C0
// SwizzleManagerClass::Release
// FUNCTION: GAMEMD 0x006CF4D0
// SwizzleManagerClass::Save_Interface
// FUNCTION: GAMEMD 0x006CF4E0
// SwizzleManagerClass::Load_Interface

// TEMPLATE: GAMEMD 0x006CF4F0
// ?Clear@?$DynamicVectorClass@VSwizzlePointerClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x006CF520
// ?ID@?$DynamicVectorClass@VSwizzlePointerClass@@@@UAEHPBVSwizzlePointerClass@@@Z
// TEMPLATE: GAMEMD 0x006CF540
// ?GetItem@?$VectorClass@VSwizzlePointerClass@@@@UBE?AVSwizzlePointerClass@@H@Z
// TEMPLATE: GAMEMD 0x006CF720
// ?Resize@?$DynamicVectorClass@VSwizzlePointerClass@@@@UAE_NHPBVSwizzlePointerClass@@@Z
// TEMPLATE: GAMEMD 0x006CF820
// ?ID@?$DynamicVectorClass@VSwizzlePointerClass@@@@UAEHABVSwizzlePointerClass@@@Z
// SYNTHETIC: GAMEMD 0x006CF8A0
// ??_G?$DynamicVectorClass@VSwizzlePointerClass@@@@UAEPAXI@Z
template class DynamicVectorClass<SwizzlePointerClass>;

// TEMPLATE: GAMEMD 0x006CF560
// ??8?$VectorClass@VSwizzlePointerClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x006CF5A0
// ?Resize@?$VectorClass@VSwizzlePointerClass@@@@UAE_NHPBVSwizzlePointerClass@@@Z
// TEMPLATE: GAMEMD 0x006CF690
// ?Clear@?$VectorClass@VSwizzlePointerClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x006CF6C0
// ?ID@?$VectorClass@VSwizzlePointerClass@@@@UAEHABVSwizzlePointerClass@@@Z
// TEMPLATE: GAMEMD 0x006CF700
// ?ID@?$VectorClass@VSwizzlePointerClass@@@@UAEHPBVSwizzlePointerClass@@@Z
// SYNTHETIC: GAMEMD 0x006CF850
// ??_G?$VectorClass@VSwizzlePointerClass@@@@UAEPAXI@Z
// TEMPLATE: GAMEMD 0x006CF8F0
// ??0?$VectorClass@VSwizzlePointerClass@@@@QAE@HPBVSwizzlePointerClass@@@Z
template class VectorClass<SwizzlePointerClass>;

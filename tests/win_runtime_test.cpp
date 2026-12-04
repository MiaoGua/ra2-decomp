// SPDX-License-Identifier: MIT
// Copyright 2026 ra2-decomp contributors

#include "always.h"
#include "auddev.h"
#include "audlock.h"
#include "audplay.h"
#include "audtimer.h"
#include "blowfish.h"
#if defined(RA2_MODERN_BUILD) && defined(_WIN64)
#include "abuffer.h"
#include "zbuffer.h"
#include "event.h"
#include "fly.h"
LRESULT CALLBACK Windows_Procedure(HWND, UINT, WPARAM, LPARAM);
#endif
#include "cd.h"
#include "cdfile.h"
#include "gametime.h"
#include "globals.h"
#include "milsectmr.h"
#include "movies.h"
#include "modern_atl/atlcom.h"
#include "mstimer.h"
#include "swizzle.h"
#include "volinfo.h"
#ifdef RA2_MODERN_BUILD
#include "_map.h"
#include "auddsnd.h"
#include "audbag.h"
#include "audevent.h"
#include "ccfile.h"
#include "ramfile.h"
#include "voc.h"
#include "vox.h"
#include "_rect.h"
#include "_rules.h"
#include "classfactory.h"
#include "cstream.h"
#include "house.h"
#include "houstype.h"
#include "isun.h"
#include "layer.h"
#include "rules.h"
#include "saveload.h"
#include "savever.h"
#include "scenario.h"
#include "session.h"
#include "tactical.h"
#include "vein.h"
#include "wstring.h"
#include "widewstring.h"
#include <algorithm>
#include <crtdbg.h>
#include <cwchar>
#include <malloc.h>
#include <memory>
bool Put_All(IStream * stream, int save_net);
extern ListHead Voc_StaticSoundListHead;
AudioEventClass * __fastcall Audio_Event_Type_Find(char const * name);
void AudioServiceAllEvents();
void AudioKillAllEvents();
void AudioEventCloseDown();
extern int AudioEventsCount;
extern ListHead Vox_CriticalSpeechQueue;
extern int Vox_NextSpeechId;
void __fastcall Speech_Enqueue(VoxClass * vox, int type, int priority);
#endif

#include <atomic>
#include <cfloat>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>

namespace CopyProtection {
bool IsLauncherRunning(void);
bool NotifyLauncher(void);
bool CheckProtectedData(void);
void ShutDown(void);
}

void Audio_Update(void);
bool RA2_Bink_Is_Available(void);
bool RA2_Bink_Probe_Module(char const * dll_name);

namespace {

#define TEST_CHECK(cond, msg)                                                                  \
	do {                                                                                       \
		if (!(cond)) {                                                                         \
			std::fprintf(stderr, "[FAIL] %s (%s:%d)\n", (msg), __FILE__, __LINE__);            \
			return false;                                                                      \
		}                                                                                      \
	} while (0)

bool Test_Blowfish_Builtin(void)
{
	std::printf("[TEST 1] Built-in C++ Blowfish (no COM/blowfish.dll)...\n");

	// Standard Bruce Schneier Blowfish ECB test vectors.
	struct Vector {
		unsigned char Key[32];
		int KeyLen;
		unsigned char Plain[8];
		unsigned char Cipher[8];
	};
	static const Vector vectors[] = {
		{
			{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, 8,
			{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
			{0x4E, 0xF9, 0x97, 0x45, 0x61, 0x98, 0xDD, 0x78}
		},
		{
			{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}, 8,
			{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},
			{0x51, 0x86, 0x6F, 0xD5, 0xB8, 0x5E, 0xCB, 0x8A}
		},
		{
			{0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF}, 8,
			{0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11},
			{0x61, 0xF9, 0xC3, 0x80, 0x22, 0x81, 0xB0, 0x96}
		},
		{
			{'a','b','c','d','e','f','g','h','i','j','k','l','m',
			 'n','o','p','q','r','s','t','u','v','w','x','y','z'}, 26,
			{'B','L','O','W','F','I','S','H'},
			{0x32, 0x4E, 0xD0, 0xFE, 0xF4, 0x13, 0xA2, 0x03}
		},
	};

	BlowfishEngine bf;
	for (size_t i = 0; i < sizeof(vectors) / sizeof(vectors[0]); ++i) {
		bf.Submit_Key(vectors[i].Key, vectors[i].KeyLen);
		unsigned char enc[8] = {};
		unsigned char dec[8] = {};
		TEST_CHECK(bf.Encrypt(vectors[i].Plain, 8, enc) == 8, "Encrypt returned 8");
		TEST_CHECK(std::memcmp(enc, vectors[i].Cipher, 8) == 0, "Blowfish vector ciphertext mismatch");
		TEST_CHECK(bf.Decrypt(enc, 8, dec) == 8, "Decrypt returned 8");
		TEST_CHECK(std::memcmp(dec, vectors[i].Plain, 8) == 0, "Blowfish vector plaintext round-trip mismatch");
	}

	// Test 56-byte max key, multi-block + trailing tail bytes, and in-place operation.
	unsigned char max_key[56];
	for (int i = 0; i < 56; ++i) {
		max_key[i] = static_cast<unsigned char>(i * 7 + 3);
	}
	bf.Submit_Key(max_key, 56);

	unsigned char src[67];
	for (int i = 0; i < 67; ++i) {
		src[i] = static_cast<unsigned char>((i * 13 + 5) & 0xFF);
	}
	unsigned char buf[67];
	std::memcpy(buf, src, sizeof(src));
	TEST_CHECK(bf.Encrypt(buf, sizeof(buf), buf) == static_cast<int>(sizeof(buf)), "In-place encrypt failed");
	TEST_CHECK(std::memcmp(buf, src, 64) != 0, "Encrypted blocks unexpectedly equal plaintext");
	TEST_CHECK(std::memcmp(buf + 64, src + 64, 3) == 0, "Trailing partial block altered");
	TEST_CHECK(bf.Decrypt(buf, sizeof(buf), buf) == static_cast<int>(sizeof(buf)), "In-place decrypt failed");
	TEST_CHECK(std::memcmp(buf, src, sizeof(src)) == 0, "Multi-block round-trip mismatch");

	// Test NULL output pointer (in-place mode).
	TEST_CHECK(bf.Encrypt(buf, 16, NULL) == 16, "NULL-dst in-place encrypt failed");
	TEST_CHECK(std::memcmp(buf, src, 16) != 0, "NULL-dst encrypt did not transform data");
	TEST_CHECK(bf.Decrypt(buf, 16, NULL) == 16, "NULL-dst in-place decrypt failed");
	TEST_CHECK(std::memcmp(buf, src, 16) == 0, "NULL-dst decrypt round-trip mismatch");

	// Unkeyed passthrough and null/zero guards.
	bf.Submit_Key(NULL, 0);
	unsigned char pass[16] = {};
	TEST_CHECK(bf.Encrypt(src, 16, pass) == 16, "Unkeyed encrypt failed");
	TEST_CHECK(std::memcmp(pass, src, 16) == 0, "Unkeyed encrypt modified payload");
	TEST_CHECK(bf.Encrypt(NULL, 16, pass) == 0, "Null encrypt guard failed");
	TEST_CHECK(bf.Decrypt(NULL, 16, pass) == 0, "Null decrypt guard failed");
	TEST_CHECK(bf.Encrypt(src, 0, pass) == 0, "Zero-length encrypt guard failed");

	std::printf("  PASS\n");
	return true;
}

bool Test_AudLock_And_Channel_Safety(void)
{
	std::printf("[TEST 2] Atomic audlock.h stress & channel list safety...\n");
	TEST_CHECK(sizeof(Lock) == 4, "Lock ABI size must remain 4 bytes");

	Lock shared_lock;
	LockInit(&shared_lock);
	TEST_CHECK(NotLocked(&shared_lock), "Fresh lock must be NotLocked");
	TEST_CHECK(!Locked(&shared_lock), "Fresh lock must not be Locked");
	TEST_CHECK(LockAcquire(&shared_lock) == 0, "First LockAcquire must match post-increment return (0)");
	TEST_CHECK(LockAcquire(&shared_lock) == 1, "Second LockAcquire must match post-increment return (1)");
	LockRelease(&shared_lock);
	LockRelease(&shared_lock);
	TEST_CHECK(NotLocked(&shared_lock), "Lock must return to NotLocked after paired releases");

	const int kThreads = 4;
	const int kIters = 50000;
	std::atomic<bool> start_flag{false};
	std::vector<std::thread> workers;
	workers.reserve(kThreads);
	for (int t = 0; t < kThreads; ++t) {
		workers.emplace_back([&]() {
			while (!start_flag.load(std::memory_order_acquire)) {
			}
			for (int i = 0; i < kIters; ++i) {
				LockAcquire(&shared_lock);
				LockRelease(&shared_lock);
			}
		});
	}
	start_flag.store(true, std::memory_order_release);
	for (auto & th : workers) {
		th.join();
	}
	TEST_CHECK(NotLocked(&shared_lock) && shared_lock.count == 0, "Paired atomic acquire/release lost updates");

	// Stress underflow clamping under contention so count never turns negative.
	std::atomic<bool> saw_negative{false};
	start_flag.store(false, std::memory_order_relaxed);
	workers.clear();
	for (int t = 0; t < kThreads; ++t) {
		workers.emplace_back([&, t]() {
			while (!start_flag.load(std::memory_order_acquire)) {
			}
			for (int i = 0; i < 20000; ++i) {
				if ((i + t) & 1) {
					LockAcquire(&shared_lock);
				} else {
					LockRelease(&shared_lock);
				}
				if (shared_lock.count < 0) {
					saw_negative.store(true, std::memory_order_relaxed);
				}
			}
		});
	}
	start_flag.store(true, std::memory_order_release);
	for (auto & th : workers) {
		th.join();
	}
	TEST_CHECK(!saw_negative.load(std::memory_order_relaxed), "Lock count became negative under contention");
	while (Locked(&shared_lock)) {
		LockRelease(&shared_lock);
	}
	TEST_CHECK(NotLocked(&shared_lock), "Lock failed to drain to zero");

	// Verify audioAddChannel + idempotent audioRemoveChannel acquire driver lock in order.
	static int drv_lock_depth = 0;
	static int drv_lock_calls = 0;
	static int drv_unlock_calls = 0;
	static int drv_order_bad = 0;
	static AudioDevice * locked_dev = NULL;
	drv_lock_depth = 0;
	drv_lock_calls = 0;
	drv_unlock_calls = 0;
	drv_order_bad = 0;

	AudioChannelDriver mock_drv = {};
	mock_drv.lock = [](AudioChannel *) {
		if (locked_dev && Locked(&locked_dev->channelAccess)) {
			drv_order_bad = 1;
		}
		++drv_lock_depth;
		++drv_lock_calls;
#ifdef RA2_MODERN_BUILD
		return 0;
#endif
	};
	mock_drv.unlock = [](AudioChannel *) {
		if (locked_dev && Locked(&locked_dev->channelAccess)) {
			drv_order_bad = 1;
		}
		--drv_lock_depth;
		++drv_unlock_calls;
#ifdef RA2_MODERN_BUILD
		return 0;
#endif
	};

	AudioDevice dev;
	std::memset(&dev, 0, sizeof(dev));
	ListInit(&dev.channelList);
	LockInit(&dev.channelAccess);
	dev.driver = &mock_drv;
	locked_dev = &dev;

	AudioChannel ch1, ch2;
	std::memset(&ch1, 0, sizeof(ch1));
	std::memset(&ch2, 0, sizeof(ch2));
	ListNodeInit(&ch1.nd);
	ListNodeInit(&ch2.nd);

	audioAddChannel(&dev, &ch1);
	audioAddChannel(&dev, &ch2);
	TEST_CHECK(dev.channels == 2 && NotLocked(&dev.channelAccess), "Channel add count/lock mismatch");
	TEST_CHECK(drv_lock_depth == 0 && drv_lock_calls == 2 && drv_unlock_calls == 2 && !drv_order_bad,
		"audioAddChannel driver lock ordering mismatch");

	audioRemoveChannel(&ch1);
	TEST_CHECK(dev.channels == 1 && ch1.Device == NULL && NotLocked(&dev.channelAccess), "Channel remove mismatch");
	audioRemoveChannel(&ch1);
	TEST_CHECK(dev.channels == 1, "Idempotent second audioRemoveChannel decremented count");
	audioRemoveChannel(&ch2);
	TEST_CHECK(dev.channels == 0 && NotLocked(&dev.channelAccess), "Final channel count must be 0");
	TEST_CHECK(drv_lock_depth == 0 && drv_lock_calls == 4 && drv_unlock_calls == 4 && !drv_order_bad,
		"audioRemoveChannel driver lock ordering mismatch");
	locked_dev = NULL;

#ifdef RA2_MODERN_BUILD
	dev.driver = AudioSystemDSD->driver;
	dev.DefaultFormat.Rate = 22050;
	AudioChannel * channel = audioChannelCreate(&dev);
	TEST_CHECK(channel && channel->drvData && channel->current_format.Rate == dev.DefaultFormat.Rate &&
		channel->frameTime && channel->bufferTime == channel->frameTime * 4,
		"DirectSound channel ownership, format and streamer timing");
	audioChannelDestroy(channel);
	AudioSetUp();
	if (AudioSystem *system = AudioLoadSystem(AudioSystemDSD)) {
		TEST_CHECK(system->master == AudioSystemDSD && system->numUnits == 1 && AudioNumberOfDevices() == 1,
			"DirectSound enumeration must preserve the system's driver pointer");
	}
	AudioCloseDown();
#endif

	std::printf("  PASS\n");
	return true;
}

bool Test_Timers_Monotonic_And_No_Tick0_Wrap(void)
{
	std::printf("[TEST 3] Monotonic timers & GameTime tick-0/64-bit safety...\n");

	GameTimeClass gt;
	unsigned int t0 = gt.Get_Time();
	TEST_CHECK(t0 < 1000U, "GameTimeClass tick-0 wrapped to MAX_ULONG");
	Sleep(20);
	unsigned int t1 = gt.Get_Time();
	TEST_CHECK(t1 >= t0 && (t1 - t0) >= 5U && (t1 - t0) < 5000U, "GameTimeClass did not advance monotonically");

	unsigned int gt50_a = Get_Game_Time_50();
	Sleep(20);
	unsigned int gt50_b = Get_Game_Time_50();
	TEST_CHECK(gt50_b >= gt50_a, "Get_Game_Time_50 was not monotonic");

	{
		MillisecondTimerClass mt;
		double prev = static_cast<double>(mt);
		double first = prev;
		for (int i = 0; i < 500; ++i) {
			double cur = static_cast<double>(mt);
			TEST_CHECK(cur >= prev, "MillisecondTimerClass went backwards");
			prev = cur;
		}
		Sleep(20);
		double after = static_cast<double>(mt);
		TEST_CHECK(after >= prev && (after - first) >= 5.0 && (after - first) < 5000.0,
			"MillisecondTimerClass failed to advance cleanly");
	}

	{
		MillisecondSystemTimerClass mst;
		int m0 = mst();
		Sleep(20);
		int m1 = static_cast<int>(mst);
		int delta = m1 - m0;
		TEST_CHECK(delta >= 5 && delta < 5000, "MillisecondSystemTimerClass failed to advance");
	}

	InitAudioTimer();
	TimeStamp a0 = AudioGetTime();
	Sleep(20);
	TimeStamp a1 = AudioGetTime();
	TEST_CHECK(a1 >= a0 && (a1 - a0) >= 5 && (a1 - a0) < 5000, "AudioGetTime failed to advance monotonically");

	std::printf("  PASS\n");
	return true;
}

bool Test_Bink_Missing_Graceful_Skip(void)
{
	std::printf("[TEST 4] Dynamic Bink missing-DLL & partial-export probe...\n");

	TEST_CHECK(RA2_Bink_Probe_Module("nonexistent_bink_probe_999.dll") == false,
		"Missing DLL probe must return false");
	TEST_CHECK(RA2_Bink_Probe_Module("kernel32.dll") == false,
		"Partial/non-Bink DLL probe must return false and unload cleanly");

	BinkHandle bink("definitely_missing_test_movie.bik");
	TEST_CHECK(bink.Bink == NULL, "Missing movie/DLL must leave Bink NULL");
	TEST_CHECK(bink.Is_Complete() == true, "Missing Bink must report complete");
	TEST_CHECK(bink.Render_Frame() == false, "Missing Bink Render_Frame must return false");
	TEST_CHECK(bink.Frame_Time() == 0, "Missing Bink Frame_Time must return 0");
	TEST_CHECK(bink.Current_Time() == 0, "Missing Bink Current_Time must return 0");
	bink.Set_Position(10, 20);
	bink.Seek_To_Frame(0);
	bink.Pause(true);
	bink.Check_Frame_Ready();
	bink.Redraw();
	bink.Update_Focus();
	bink.Play();
	bink.Close();

	BinkMovieHandle mh(new BinkHandle("definitely_missing_test_movie.bik"));
	TEST_CHECK(mh.Width == 0 && mh.Height == 0, "BinkMovieHandle width/height must be 0 when unopened");
	TEST_CHECK(mh.FramesLeft() == true, "BinkMovieHandle must report complete when unopened");
	TEST_CHECK(mh.AdvanceFrame() == false, "BinkMovieHandle AdvanceFrame must return false");
	TEST_CHECK(mh.Timing() == 0, "BinkMovieHandle Timing must return 0");
	mh.Pause(true);
	mh.Waiting();
	mh.SetPosition(0, 0);
	mh.SeekToFrame(0);
	mh.Blit();
	mh.Stop();

	std::printf("  PASS\n");
	return true;
}

bool Test_CopyProtection_And_FPU(void)
{
	std::printf("[TEST 5] CopyProtection non-destruct & _control87 FPU chop parity...\n");

	TEST_CHECK(CopyProtection::IsLauncherRunning() == true, "IsLauncherRunning must pass in modern build");
	TEST_CHECK(CopyProtection::NotifyLauncher() == true, "NotifyLauncher must pass in modern build");
	TEST_CHECK(CopyProtection::CheckProtectedData() == true, "CheckProtectedData must pass in modern build");
	CopyProtection::ShutDown();

	// Verify local CD-ROM fallback succeeds without an optical drive.
	int prev_drive = CDFileClass::Get_CD_Drive();
	CDFileClass::Set_CD_Drive(-1);
	CD::Set_Required_Disk(DISK_ANY);
	TEST_CHECK(CD::Get_Required_Disk() == DISK_LOCAL, "No-optical-drive fallback must select DISK_LOCAL");
	TEST_CHECK(CD().Force_Available(DISK_ANY) == true, "CD::Force_Available must succeed without optical drive");
	TEST_CHECK(VolumeCheck() == true, "VolumeCheck must succeed in DISK_LOCAL mode");
	CDFileClass::Set_CD_Drive(prev_drive);

	// Verify 64-bit GlobalMemoryStatusEx reporting avoids 4 GB wrap to 0 MB.
	MEMORYSTATUSEX mem_ex = {};
	mem_ex.dwLength = sizeof(mem_ex);
	TEST_CHECK(GlobalMemoryStatusEx(&mem_ex) != FALSE, "GlobalMemoryStatusEx failed");
	unsigned __int64 ram_mb = (mem_ex.ullTotalPhys + 0xA0000ULL) >> 20;
	TEST_CHECK(ram_mb >= 256ULL, "GlobalMemoryStatusEx reported implausibly small RAM");

	// Verify _control87(_RC_CHOP, _MCW_RC) matches startup FPU rounding setup.
	unsigned int prev_cw = _control87(0, 0);
	_control87(_RC_CHOP, _MCW_RC);
	unsigned int cur_cw = _control87(0, 0);
	TEST_CHECK((cur_cw & _MCW_RC) == _RC_CHOP, "_control87 did not select _RC_CHOP");
	TEST_CHECK(FPU_FLAG == 0x0E7F, "Default FPU_FLAG x87 chop word changed unexpectedly");
	_control87(prev_cw, _MCW_RC);

	std::printf("  PASS\n");
	return true;
}

bool Test_LAA_HighBit_Pointer_Safety(void)
{
	std::printf("[TEST 6] /LARGEADDRESSAWARE >2 GB pointer/swizzle safety...\n");

	// Verify SwizzleManagerClass resolves mixed <2GB and >=2GB IDs cleanly.
	SwizzleManagerClass swizzler;
	int targets[6] = {10, 20, 30, 40, 50, 60};
	const uintptr_t old_ids[6] = {
		0xFFFFF000U,
		0x00100010U,
		0x80000000U,
		0x7FFFFFF8U,
		0xC0DE1234U,
		0x80000004U,
	};
	void * ptrs[7];
	for (int i = 0; i < 6; ++i) {
		ptrs[i] = reinterpret_cast<void *>(old_ids[i]);
		TEST_CHECK(swizzler.Swizzle(&ptrs[i]) == S_OK, "Swizzle() failed");
		TEST_CHECK(ptrs[i] == NULL, "Swizzle() must zero pointer slot");
	}
	// Add a duplicate request for a high-bit ID to verify multi-reference fixup.
	ptrs[6] = reinterpret_cast<void *>(old_ids[0]);
	TEST_CHECK(swizzler.Swizzle(&ptrs[6]) == S_OK, "Duplicate Swizzle() failed");
	// Announce in reverse order to force qsort across signed/unsigned boundary.
	for (int i = 5; i >= 0; --i) {
		TEST_CHECK(swizzler.Here_I_Am(static_cast<LONG>(old_ids[i]), &targets[i]) == S_OK, "Here_I_Am() failed");
	}
	TEST_CHECK(swizzler.Reset() == S_OK, "Swizzle Reset() failed");
	for (int i = 0; i < 6; ++i) {
		TEST_CHECK(ptrs[i] == &targets[i], "High-bit swizzle ID resolved to wrong target");
	}
	TEST_CHECK(ptrs[6] == &targets[0], "Duplicate high-bit swizzle ID resolved to wrong target");

	LONG fetched_id = 0;
	void * high_ptr = reinterpret_cast<void *>(static_cast<uintptr_t>(0x9ABCDEF0U));
	TEST_CHECK(swizzler.Fetch_Swizzle_ID(high_ptr, &fetched_id) == S_OK, "Fetch_Swizzle_ID failed");
#ifdef _WIN64
	TEST_CHECK(fetched_id != 0, "Fetch_Swizzle_ID returned the null ID");
#else
	TEST_CHECK(static_cast<DWORD>(fetched_id) == 0x9ABCDEF0U, "Fetch_Swizzle_ID mangled high-bit address");
#endif

	// Verify unsigned HWND > 1 check passes for high-bit handles.
	HWND high_hwnd = reinterpret_cast<HWND>(static_cast<uintptr_t>(0x80012340U));
	TEST_CHECK(reinterpret_cast<uintptr_t>(high_hwnd) > 1U, "High-bit HWND check failed");

	std::printf("  PASS\n");
	return true;
}

#if defined(RA2_MODERN_BUILD) && defined(_WIN64)
struct ReleasePage {
	void operator()(void *page) const { VirtualFree(page, 0, MEM_RELEASE); }
};

template<class Ring>
bool Check_High_Ring()
{
	Ring ring(Rect(0, 0, 8, 4));
	uintptr_t start = ring.Get_Buffer_Offset(Point2D(0, 0));
	uintptr_t end = ring.Get_Buffer_End();
	TEST_CHECK(start > 0x100000000ULL && end - start == 64, "Ring allocation must be above 4 GiB");
	TEST_CHECK(ring.Wrap_Overflow(end + 2) == start + 2 && ring.Wrap_Underflow(start - 2) == end - 2,
		"Ring address wrap lost high bits");
	ring.Set(end - 4, 2, 0x35da);
	TEST_CHECK(*reinterpret_cast<unsigned short *>(end - 4) == 0x35da &&
		*reinterpret_cast<unsigned short *>(end - 2) == 0x35da, "Ring write lost address or width");
	ring.Pan(0, -1, 0x4617);
	TEST_CHECK(ring.Get_Buffer_Offset(Point2D(0, 0)) == end - 16 &&
		*reinterpret_cast<unsigned short *>(end - 2) == 0x4617, "Ring negative pan failed");
	return true;
}

bool Test_Native64_Pointers()
{
	std::printf("[TEST 10] Native x64 >4 GiB swizzle, ring buffers, WNDPROC and wire layout...\n");

	using Page = std::unique_ptr<void, ReleasePage>;
	Page first(VirtualAlloc(nullptr, 4096, MEM_RESERVE | MEM_COMMIT | MEM_TOP_DOWN, PAGE_READWRITE));
	uintptr_t high = reinterpret_cast<uintptr_t>(first.get());
	constexpr uintptr_t step = 0x100000000ULL;
	TEST_CHECK(high > step, "Allocate a real page above 4 GiB");
	Page second;
	for (uintptr_t i = 1; i <= 64 && high > (i + 1) * step && !second; ++i) {
		second.reset(VirtualAlloc(reinterpret_cast<void *>(high - i * step), 4096,
			MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
	}
	TEST_CHECK(second && static_cast<DWORD>(high) == static_cast<DWORD>(reinterpret_cast<uintptr_t>(second.get())),
		"Allocate two pages above 4 GiB with identical low 32 bits");

	SwizzleManagerClass writer;
	LONG first_id, second_id, repeated;
	TEST_CHECK(writer.Fetch_Swizzle_ID(first.get(), &first_id) == S_OK &&
		writer.Fetch_Swizzle_ID(second.get(), &second_id) == S_OK &&
		writer.Fetch_Swizzle_ID(first.get(), &repeated) == S_OK &&
		first_id && second_id && first_id != second_id && repeated == first_id, "Stable distinct COM save IDs");
	SwizzleManagerClass reader;
	void *slots[] = { first.get(), second.get(), first.get(),
		reinterpret_cast<void *>(static_cast<uintptr_t>(first_id)),
		reinterpret_cast<void *>(static_cast<uintptr_t>(second_id)) };
	for (void *&slot : slots) {
		TEST_CHECK(reader.Swizzle(&slot) == S_OK && slot == nullptr, "Queue a native or compact fixup");
	}
	TEST_CHECK(reader.Announce_Native(reinterpret_cast<uintptr_t>(second.get()), first.get()) == S_OK &&
		reader.Announce_Native(high, second.get()) == S_OK &&
		reader.Here_I_Am(second_id, first.get()) == S_OK && reader.Here_I_Am(first_id, second.get()) == S_OK,
		"Announce native and compact IDs in reverse order");
	TEST_CHECK(reader.Reset() == S_OK && slots[0] == second.get() && slots[1] == first.get() &&
		slots[2] == second.get() && slots[3] == second.get() && slots[4] == first.get(), "Full-width fixups");

	Page low;
	for (uintptr_t address = 0x10000000; address < 0x11000000 && !low; address += 0x10000) {
		low.reset(VirtualAlloc(reinterpret_cast<void *>(address), 4096, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
	}
	TEST_CHECK(low, "Allocate a low-VA native page in the COM ID range");
	uintptr_t low_address = reinterpret_cast<uintptr_t>(low.get());
	void *native = low.get();
	void *compact = low.get();
	void *ini = first.get();
	char hex_id[17];
	std::snprintf(hex_id, sizeof(hex_id), "%p", first.get());
	TEST_CHECK(reader.Swizzle_Native(&native) == S_OK && reader.Swizzle(&compact) == S_OK &&
		reader.Swizzle_Native(&ini) == S_OK && reader.Announce_INI(hex_id, low.get()) == S_OK &&
		reader.Here_I_Am(static_cast<LONG>(low_address), second.get()) == S_OK &&
		reader.Announce_Native(low_address, first.get()) == S_OK && reader.Reset() == S_OK &&
		native == first.get() && compact == second.get() && ini == low.get(),
		"Overlapping compact and native IDs and full-width INI keys stay independent");
	void *missing = second.get();
	TEST_CHECK(reader.Swizzle_Native(&missing) == S_OK && FAILED(reader.Reset()) && missing == nullptr,
		"Missing native IDs fail without applying stale fixups");
	void *discarded = first.get();
	TEST_CHECK(reader.Swizzle_Native(&discarded) == S_OK, "Queue a fixup for an abandoned load");
	reader.Discard();
	TEST_CHECK(reader.Announce_Native(high, second.get()) == S_OK && reader.Reset() == S_OK && discarded == nullptr,
		"Abandoned loads discard all pending references");

	TEST_CHECK(Check_High_Ring<ABuffer>() && Check_High_Ring<ZBuffer>(), "Both high-address pixel rings");
	HWND window = CreateWindowExA(0, "STATIC", "native64", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
	TEST_CHECK(window, "Create message-only callback test window");
	LONG_PTR previous = SetWindowLongPtrA(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&Windows_Procedure));
	LRESULT copied = previous ? SendMessageA(window, WM_GETTEXT, 32, reinterpret_cast<LPARAM>(first.get())) : 0;
	if (previous) SetWindowLongPtrA(window, GWLP_WNDPROC, previous);
	DestroyWindow(window);
	TEST_CHECK(copied == 8 && std::strcmp(static_cast<char *>(first.get()), "native64") == 0,
		"Game WNDPROC forwarded the full LPARAM buffer to DefWindowProc");

	EventClass event;
	event.Type = EventClass::ADDPLAYER;
	event.Data.Variable.Size = 0x01020304;
	event.Data.Variable.Pointer = first.get();
	EventClass wire = event.Wire_Image();
	const unsigned char expected[] = {0, 0, 0, 0, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0};
	TEST_CHECK(std::memcmp(wire.Data.DataBuffer, expected, sizeof(expected)) == 0 &&
		event.Data.Variable.Pointer == first.get(), "ADDPLAYER keeps the x86 wire size field and omits native addresses");

	std::printf("  PASS (pages %p and %p)\n", first.get(), second.get());
	return true;
}

bool Test_Native64_Object_Stream()
{
	std::printf("[TEST 11] Native x64 object stream and reference fixup...\n");
	auto source = std::make_unique<FlyLocomotionClass>();
	auto loaded = std::make_unique<FlyLocomotionClass>();
	IStreamPtr stream;
	TEST_CHECK(CreateStreamOnHGlobal(nullptr, TRUE, &stream) == S_OK, "Create object stream");
	TEST_CHECK(source->Save(stream, TRUE) == S_OK && source->IsDirty() == S_FALSE, "Save native object");
	ULARGE_INTEGER size;
	STATSTG stat = {};
	TEST_CHECK(source->GetSizeMax(&size) == S_OK && stream->Stat(&stat, STATFLAG_NONAME) == S_OK &&
		size.QuadPart == stat.cbSize.QuadPart && size.QuadPart == sizeof(uintptr_t) + sizeof(*source),
		"Object size includes its full-width key");
	LARGE_INTEGER start = {};
	uintptr_t key = 0;
	TEST_CHECK(stream->Seek(start, STREAM_SEEK_SET, nullptr) == S_OK &&
		stream->Read(&key, sizeof(key), nullptr) == S_OK && key == reinterpret_cast<uintptr_t>(source.get()) &&
		key > 0x100000000ULL, "Read high-address object key");
	void *vptrs[2] = {};
	TEST_CHECK(stream->Write(vptrs, sizeof(vptrs), nullptr) == S_OK, "Simulate unusable saved vptrs");
	void *reference = source.get();
	TEST_CHECK(Swizzler.Swizzle(&reference) == S_OK && stream->Seek(start, STREAM_SEEK_SET, nullptr) == S_OK &&
		loaded->Load(stream) == S_OK && Swizzler.Reset() == S_OK && reference == loaded.get(),
		"Load and resolve to a new real object");
	IPersistStream *persist = loaded.get();
	ILocomotion *locomotion = loaded.get();
	TEST_CHECK(persist->IsDirty() == S_OK && locomotion->Is_Powered(), "Both live interface vptrs survived load");
	--size.QuadPart;
	TEST_CHECK(stream->SetSize(size) == S_OK && stream->Seek(start, STREAM_SEEK_SET, nullptr) == S_OK &&
		FAILED(loaded->Load(stream)) && persist->IsDirty() == S_OK, "Reject short native image before mutating object");
	std::printf("  PASS\n");
	return true;
}
#endif

#ifdef RA2_MODERN_BUILD
bool Test_Speech_Queue_Allocation()
{
	VoxClass voice("RuntimeTestSpeechQueue");
	int const voiceIndex = Vox_From_Name(voice.Name);
	TEST_CHECK(voiceIndex >= 0, "Register speech queue fixture");

	ListHead savedQueue = Vox_CriticalSpeechQueue;
	int const savedId = Vox_NextSpeechId;
	ListInit(&Vox_CriticalSpeechQueue);
	Speech_Enqueue(&voice, 0, 3);
	ListNode * node = ListFirstItem(&Vox_CriticalSpeechQueue);
	// The queued record contains its list links, voice pointer and four integer fields.
	size_t const recordBytes = sizeof(ListNode) + sizeof(VoxClass *) + 4 * sizeof(int);
	bool const queued = voice.State == 1 && node && _msize(node) >= recordBytes;
	bool const heapValid = _CrtCheckMemory() != 0;
	VoxClass::SilenceIndex(voiceIndex);
	bool const released = !ListFirstItem(&Vox_CriticalSpeechQueue) && voice.State == 2;
	Vox_CriticalSpeechQueue = savedQueue;
	Vox_NextSpeechId = savedId;

	TEST_CHECK(queued, "Speech allocation fits the native queue record");
	TEST_CHECK(heapValid && released && _CrtCheckMemory(), "Speech enqueue and cancellation preserve the CRT heap");
	std::puts("  PASS speech queue allocation and cancellation");
	return true;
}

bool Test_Combat_Audio()
{
	std::atomic<bool> passed{true};
	std::vector<std::thread> decoders;
	for (int worker = 0; worker < 8; ++worker) {
		decoders.emplace_back([&, worker] {
			unsigned char mono[] = {0, 0, 0, 0, 0x91, 0xa2, 0xb3};
			unsigned char stereo[] = {0, 0, 0, 0, 0, 0, 0, 0, 0x11, 0x11, 0x11, 0x11, 0xaa, 0xaa, 0xaa, 0xaa};
			short pcm[20];
			for (int i = 0; i < 1000; ++i) {
				short first = static_cast<short>(worker * 1000 + i);
				short second = -first;
				std::memcpy(mono, &first, 2);
				std::memcpy(stereo, &first, 2);
				std::memcpy(stereo + 4, &second, 2);
				std::fill_n(pcm, 20, short(0x5555));
				if (AudioDecodeIMABlock(mono, sizeof(mono), 1, pcm + 1, 7) != 7) passed = false;
				int deltas[] = {0, 1, 0, 3, 0, 4, 0};
				for (int j = 0; j < 7; ++j) if (pcm[1 + j] != first + deltas[j]) passed = false;
				if (pcm[0] != 0x5555 || pcm[8] != 0x5555) passed = false;
				if (AudioDecodeIMABlock(stereo, sizeof(stereo), 2, pcm + 1, 18) != 18) passed = false;
				for (int j = 0; j < 9; ++j) {
					if (pcm[1 + j * 2] != first + j || pcm[2 + j * 2] != second - 3 * j) passed = false;
				}
				if (pcm[0] != 0x5555 || pcm[19] != 0x5555) passed = false;
			}
		});
	}
	for (auto & thread : decoders) thread.join();
	TEST_CHECK(passed && _CrtCheckMemory(), "Concurrent short mono/stereo IMA blocks match PCM and retain buffer guards");
	std::puts("  PASS 16000 IMA blocks on 8 decoding threads, exact PCM and guard samples");
	return true;
}

bool Test_Wave_Formats()
{
	struct {
		char riff[4];
		uint32_t riffSize;
		char wave[4], fmt[4];
		uint32_t fmtSize;
		uint16_t tag, channels;
		uint32_t rate, bytesPerSecond;
		uint16_t blockAlign, bits;
		char data[4];
		uint32_t dataSize;
		char pcm[6];
	} wav = {{'R','I','F','F'}, 42, {'W','A','V','E'}, {'f','m','t',' '}, 16,
		1, 2, 200000, 1200000, 6, 24, {'d','a','t','a'}, 6, {}};
	static_assert(offsetof(decltype(wav), pcm) == 44);
	RAMFileClass file(&wav, 44 + sizeof(wav.pcm));
	TEST_CHECK(file.Open(FileClass::READ), "Open in-memory WAV");
	AudioFormat format{};
	int bytes = -1;
	auto read = [&] { return AudioFormatReadWaveFile(&file, &format, &bytes); };
	TEST_CHECK(read() && bytes == 6 && format.Compression == AUDIO_COMPRESS_NONE && format.Rate == 200000 &&
		format.SampleWidth == 3 && format.Channels == 2 && format.BytesPerSecond == 1200000,
		"Read aligned stereo 24-bit PCM at the DirectSound rate limit");
	wav.blockAlign = 3;
	TEST_CHECK(!read() && !bytes, "Reject a stereo 24-bit WAV with mono block alignment");
	wav.channels = 1;
	wav.bytesPerSecond = wav.rate * wav.blockAlign;
	TEST_CHECK(read() && format.Channels == 1 && format.BytesPerSecond == 600000, "Read aligned mono 24-bit PCM");
	for (uint32_t rate : {0u, 200001u, 100000000u}) {
		wav.rate = rate;
		wav.bytesPerSecond = rate * wav.blockAlign;
		TEST_CHECK(!read() && !bytes, "Reject out-of-range WAV rates before sizing the music ring");
	}
	std::puts("  PASS WAV rate boundaries and 24-bit PCM block alignment");
	return true;
}

bool Test_Event_Channel_Reuse(AudioDevice * device)
{
	struct TempBag {
		char name[MAX_PATH]{};
		~TempBag() { if (*name) DeleteFileA(name); }
	} file;
	TEST_CHECK(GetTempFileNameA(".", "aud", 0, file.name), "Reserve combat sample fixture");
	CCFileClass samples(file.name);
	std::vector<unsigned char> blocks(32768, 0);
	TEST_CHECK(samples.Open(FileClass::WRITE) && samples.Write(blocks.data(), blocks.size()) == blocks.size(), "Write IMA audio frames");
	samples.Close();
	TEST_CHECK(samples.Open(FileClass::READ), "Open combat sample fixture");
	AudioIDXEntry entry{"effect", 0, static_cast<int>(blocks.size()), 22050, 8, 256};
	AudioIDXData index{};
	index.SampleCount = 1;
	index.Samples = &entry;
	index.BagFile = &samples;
	TEST_CHECK(AudioEventSetUp(device, &index), "Create audio event/cache pools");
	struct EventScope { ~EventScope() { AudioEventCloseDown(); } } scope;
	auto * effect = Audio_Event_Type_Find("Combat");
	TEST_CHECK(effect && effect->Audio_Event_Type_Add_Sample("effect"), "Register cached combat effect");
	effect->Audio_Event_Type_Set_Limit(4);
	std::atomic<bool> done{false};
	std::thread service([&] {
		while (!done.load()) {
			AudioServiceAllEvents();
			Sleep(1);
		}
	});
	int created = 0;
	for (int burst = 0; burst < 64; ++burst) {
		for (int i = 0; i < 64; ++i) if (AudioEventCreate(effect)) ++created;
		AudioServiceAllEvents();
		if (burst % 4 == 0) AudioKillAllEvents();
	}
	done = true;
	service.join();
	AudioKillAllEvents();
	TEST_CHECK(created == 4096 && !AudioEventsCount && _CrtCheckMemory(), "Recycle 4096 events while callbacks and service run");
	auto * last = AudioEventCreate(effect);
	AudioServiceAllEvents();
	TEST_CHECK(last && last->channel && last->numItems == 1 && last->state == AUDIO_EVENT_PLAYING, "Cached multi-frame sample starts after pool reuse");
	std::puts("  PASS 4096 cached combat events with concurrent service, channel reuse and kill-all");
	AudioKillAllEvents();
	effect->Audio_Event_Type_Set_Delay(100, 100);
	for (int phase : {AUDIO_EVENT_CTRL_ATTACK, AUDIO_EVENT_CTRL_DECAY}) {
		effect->Audio_Event_Type_Set_Flags(AUDIO_EVENT_CTRL_ALL | phase);
		AudioServiceGuard guard;
		AudioEvent * event = AudioEventCreate(effect);
		AudioServiceAllEvents();
		TEST_CHECK(AudioEventsCount == 1 && event && event->numItems == 1 && event->state == AUDIO_EVENT_PLAYING,
			"Play a delayed ALL event whose sole sample is its attack or decay");
		AudioKillAllEvents();
	}
	effect->Audio_Event_Type_Set_Flags(AUDIO_EVENT_CTRL_ALL | AUDIO_EVENT_CTRL_ATTACK | AUDIO_EVENT_CTRL_DECAY);
	TEST_CHECK(AudioEventCreate(effect), "Queue overlapping attack and decay counts");
	AudioServiceAllEvents();
	TEST_CHECK(AudioEventsCount == 0, "Reject attack and decay counts exceeding the sample list");
	std::puts("  PASS delayed single-sample ALL ATTACK and ALL DECAY");
	return true;
}

bool Test_DirectSound_Channels()
{
	LPDIRECTSOUND endpoint = nullptr;
	HRESULT probe = DirectSoundCreate(nullptr, &endpoint, nullptr);
	if (probe == DSERR_NODRIVER) {
		std::puts("  SKIP DirectSound channel playback: no audio endpoint");
		AudioChannelDriver driver{};
		driver.start = driver.lock = driver.unlock = [](AudioChannel *) { return vNO_ERROR; };
		driver.stop = [](AudioChannel * ch) { ch->Control.Status &= ~mAUDIO_CTRL_PLAYING; return vNO_ERROR; };
		AudioDevice device{};
		device.driver = &driver;
		ListInit(&device.channelList);
		AudioAttribsInit(&device.Attribs);
		AudioChannel channel{};
		channel.driver = &driver;
		audioChannelMakeStandard(&channel);
		audioAddChannel(&device, &channel);
		return Test_Event_Channel_Reuse(&device);
	}
	TEST_CHECK(SUCCEEDED(probe) && endpoint, "Probe DirectSound playback endpoint");
	endpoint->Release();
	InitAudioTimer();
	TEST_CHECK(AudioSetUp() == vNO_ERROR, "Initialize audio system");
	struct AudioScope {
		AudioAttribs ** groups[8] = {&Audio_Global_Levels, &AudioSoundAttribs, &AudioScoreAttribs, &AudioVoiceAttribs,
			&AudioFadeAttribs, &AudioGroupAttribs1, &AudioGroupAttribs2, &Audio_CompressionAttribs};
		AudioAttribs attributes[8]{};
		AudioAttribs * saved[8]{};
		AudioScope() {
			for (int i = 0; i < 8; ++i) {
				saved[i] = *groups[i];
				AudioAttribsInit(&attributes[i]);
				*groups[i] = &attributes[i];
			}
		}
		~AudioScope() {
			AudioCloseDown();
			for (int i = 0; i < 8; ++i) *groups[i] = saved[i];
		}
	} scope;
	TEST_CHECK(AudioLoadSystem(AudioSystemDSD), "Load DirectSound driver");
	AudioFormat format{};
	format.Flags = mAUDIO_FORMAT_PCM;
	format.Channels = format.SampleWidth = 2;
	format.Rate = 22050;
	AudioFormatUpdate(&format);
	auto * device = AudioOpenDevice(AUDIO_DEVICE_DEFAULT, &format);
	TEST_CHECK(device, "Open default DirectSound device");
	AudioChannel * channels[4];
	for (auto & channel : channels) {
		channel = AudioDeviceCreateChannel(device);
		TEST_CHECK(channel, "Create independent DirectSound effect channel");
	}
	std::vector<std::thread> players;
	std::atomic<bool> passed{true};
	for (auto channel : channels) {
		players.emplace_back([&, channel] {
			AudioFormat sound = format;
			sound.Compression = AUDIO_COMPRESS_IMA_ADPCM;
			sound.BlockSize = 256;
			unsigned char blocks[256 * 8]{};
			AudioSample sample{};
			AudioSampleInit(&sample);
			sample.Format = &sound;
			sample.Data = reinterpret_cast<char *>(blocks);
			for (int i = 0; i < 32; ++i) {
				sound.Channels = 1 + (i % 2);
				AudioFormatUpdate(&sound);
				sample.Bytes = sizeof(blocks) - 256 + (sound.Channels == 1 ? 7 : 16);
				AudioChannelLock(channel);
				AudioChannelSetSample(channel, &sample);
				int err = AudioChannelStart(channel);
				AudioChannelUnlock(channel);
				if (err != vNO_ERROR) passed = false;
				Sleep(i % 8 == 0 ? 40 : 1);
				AudioChannelLock(channel);
				AudioChannelStop(channel);
				AudioChannelUnlock(channel);
			}
		});
	}
	for (auto & thread : players) thread.join();
	TEST_CHECK(passed && _CrtCheckMemory(), "DirectSound concurrent play/stop/reuse and heap integrity");
	std::puts("  PASS DirectSound endpoint: 128 plays/stops on four reusable concurrent channels");
	{
		AudioServiceGuard guard;
		format.SampleWidth = 3;
		AudioFormatUpdate(&format);
		char pcm[6 * 256]{};
		AudioSample sample{};
		AudioSampleInit(&sample);
		sample.Data = pcm;
		sample.Bytes = sizeof(pcm);
		sample.Format = &format;
		AudioChannelSetSample(channels[0], &sample);
		int err = AudioChannelStart(channels[0]);
		AudioChannelStop(channels[0]);
		TEST_CHECK(err == vNO_ERROR, "Start an aligned 24-bit stereo DirectSound buffer");
	}
	return Test_Event_Channel_Reuse(device);
}
#endif

bool Test_Audio_Streamer_Lifecycle(void)
{
	std::printf("[TEST 7] Audio streamer clean shutdown & no-device Audio_Update...\n");

	Audio_Update();
	InitAudioTimer();
	TEST_CHECK(AudioStreamerInit() == 1, "AudioStreamerInit failed");
	Sleep(20);
	TimeStamp t0 = AudioGetTime();
	AudioStreamerDeinit();
	TimeStamp elapsed = AudioGetTime() - t0;
	TEST_CHECK(elapsed < 500, "AudioStreamerDeinit stalled longer than 500 ms");

	std::printf("  PASS\n");
	return true;
}

class ComMapProbe : public ATL::CComObjectRoot, public ISupportErrorInfo, public IPersist {
public:
	BEGIN_COM_MAP(ComMapProbe)
		COM_INTERFACE_ENTRY(IPersist)
		COM_INTERFACE_ENTRY(ISupportErrorInfo)
	END_COM_MAP()

	STDMETHOD(GetClassID)(CLSID *) override { return E_NOTIMPL; }
	STDMETHOD(InterfaceSupportsErrorInfo)(REFIID) override { return S_FALSE; }

	inline static int destructions = 0;
	~ComMapProbe() { ++destructions; }
};

bool Test_Com_Map_Identity_And_Lifetime(void)
{
	std::printf("[TEST 8] COM map identity and reference ownership...\n");
	using Object = ATL::CComObject<ComMapProbe>;
	LONG initial_locks = _Module.m_nLockCnt;
	int initial_destructions = ComMapProbe::destructions;
	Object * object = nullptr;
	TEST_CHECK(Object::CreateInstance(&object) == S_OK && object, "CreateInstance failed");
	TEST_CHECK(_Module.m_nLockCnt == initial_locks + 1, "New object must lock the module");

	IPersist * first = object;
	ISupportErrorInfo * second = object;
	IUnknown * identity = object->GetUnknown();
	TEST_CHECK(ComMapProbe::destructions == initial_destructions && identity == first,
		"GetUnknown must borrow the first mapped interface");
	TEST_CHECK(identity->AddRef() == 1, "GetUnknown must leave the initial reference count at zero");

	void * result = nullptr;
	TEST_CHECK(identity->QueryInterface(IID_ISupportErrorInfo, &result) == S_OK && result == second,
		"QueryInterface must adjust the pointer to the second interface");
	TEST_CHECK(second->QueryInterface(IID_IUnknown, &result) == S_OK && result == identity,
		"IUnknown identity must match through both interfaces");
	TEST_CHECK(identity->QueryInterface(IID_IStream, &result) == E_NOINTERFACE && result == nullptr,
		"Unsupported interface must clear the output");
	TEST_CHECK(second->QueryInterface(IID_IPersist, nullptr) == E_POINTER, "Null output must return E_POINTER");

	TEST_CHECK(identity->Release() == 2, "IUnknown query must own one reference");
	TEST_CHECK(second->Release() == 1, "Second interface must share the reference count");
	TEST_CHECK(identity->Release() == 0 && ComMapProbe::destructions == initial_destructions + 1,
		"Final release must destroy the object");
	TEST_CHECK(_Module.m_nLockCnt == initial_locks, "Destroying the object must release its module lock");
	std::printf("  PASS\n");
	return true;
}


#ifdef RA2_MODERN_BUILD
bool Test_Sidebar_Rows()
{
	std::printf("[TEST 12] Sidebar visible rows and button ownership...\n");
	auto scenario = std::make_unique<ScenarioClass>();
	Scen = scenario.get();
	const Rect saved = SidebarRect;
	struct Layout { int width, height, rows; };
	for (const auto layout : {Layout{800, 600, 6}, {3840, 2160, 29}, {6144, 2560, 29}, {640, 180, 0}}) {
		SidebarRect = Rect(layout.width - 168, 158, 168, layout.height - 158);
		for (int side = 0; side < 3; ++side) {
			Scen->PlayerSideIndex = side;
			Map.SetControlSpacing();
			TEST_CHECK(Map.Max_Visible() == layout.rows && Map.GetVisibleCameoCount() == 2 * layout.rows,
				"Visible row and button counts fit the tab");
			for (int tab = 0; tab < SidebarClass::STRIPS; ++tab) {
				auto &buttons = SidebarClass::StripClass::SelectButton;
				auto &strip = Map.Column[tab];
				strip.Init_IO(tab);
				for (int i = 0; i < 2 * layout.rows; ++i) {
					const auto &button = buttons[60 * tab + i];
					TEST_CHECK(button.Strip == &strip && button.Index == i, "Button belongs to its tab and slot");
				}
				TEST_CHECK(!buttons[60 * tab + 58].Strip && !buttons[60 * tab + 59].Strip,
					"The scrolling row remains outside the clickable slots");
			}
		}
	}
	SidebarRect = saved;
	Scen = nullptr;
	return true;
}

bool Test_Save_Compression()
{
	std::printf("[TEST 13] Save compression across full blocks and a short final block...\n");
	std::vector<unsigned char> bytes(2 * CStreamClass::BUFFER_SIZE + 37);
	uint32_t state = 1;
	for (auto &b : bytes) {
		state = state * 1664525u + 1013904223u;
		b = static_cast<unsigned char>(state >> 24);
	}
	IStreamPtr backing;
	TEST_CHECK(CreateStreamOnHGlobal(nullptr, TRUE, &backing) == S_OK, "Create compression backing stream");
	{
		CStreamClass writer;
		TEST_CHECK(writer.Link_Stream(backing) == S_OK && writer.Write(bytes.data(), 17, nullptr) == S_OK &&
			writer.Write(bytes.data() + 17, static_cast<ULONG>(bytes.size() - 17), nullptr) == S_OK &&
			writer.Unlink_Stream(nullptr) == S_OK, "Write and flush incompressible blocks");
	}
	TEST_CHECK(_CrtCheckMemory(), "Heap after compressor destruction");
	TEST_CHECK(backing->Seek({}, STREAM_SEEK_SET, nullptr) == S_OK, "Rewind compressed data");
	CStreamClass reader;
	std::vector<unsigned char> decoded(bytes.size());
	ULONG count = 0;
	TEST_CHECK(reader.Link_Stream(backing) == S_OK &&
		reader.Read(decoded.data(), static_cast<ULONG>(decoded.size()), &count) == S_OK &&
		count == decoded.size() && decoded == bytes, "Decode full blocks and the exact tail");
	unsigned char past_end = 0;
	TEST_CHECK(reader.Read(&past_end, 1, &count) != S_OK && count == 0, "No padding after the final byte");
	TEST_CHECK(reader.Unlink_Stream(nullptr) == S_OK && backing->Seek({}, STREAM_SEEK_SET, nullptr) == S_OK,
		"Rewind to the first block header");
	for (int i = 0; i < 2; ++i) {
		ULONG header[2] = {};
		TEST_CHECK(backing->Read(header, sizeof(header), &count) == S_OK && count == sizeof(header) &&
			header[0] > CStreamClass::BUFFER_SIZE && header[1] == CStreamClass::BUFFER_SIZE, "Full blocks expanded");
		LARGE_INTEGER distance = {};
		distance.QuadPart = header[0];
		TEST_CHECK(backing->Seek(distance, STREAM_SEEK_CUR, nullptr) == S_OK, "Advance to next block");
	}
	ULONG compressed = 0, legacy_size = CStreamClass::BUFFER_SIZE;
	TEST_CHECK(backing->Read(&compressed, sizeof(compressed), &count) == S_OK &&
		backing->Write(&legacy_size, sizeof(legacy_size), &count) == S_OK && backing->Seek({}, STREAM_SEEK_SET, nullptr) == S_OK,
		"Use the older full-size header on the short final block");
	TEST_CHECK(reader.Link_Stream(backing) == S_OK && reader.Read(decoded.data(), static_cast<ULONG>(decoded.size()), &count) == S_OK &&
		decoded == bytes && reader.Read(&past_end, 1, &count) != S_OK, "Legacy tail header decodes to its real length");
	return _CrtCheckMemory() != 0;
}

bool Test_Campaign_Save()
{
	std::printf("[TEST 14] Campaign Save_Game, Put_All and structured storage...\n");
	LayerClass layer;
	IStreamPtr layer_stream;
	STATSTG layer_size = {};
	TEST_CHECK(layer.Add(nullptr) && layer.Add(nullptr) && CreateStreamOnHGlobal(nullptr, TRUE, &layer_stream) == S_OK &&
		layer.Save(layer_stream) == S_OK && layer_stream->Stat(&layer_size, STATFLAG_NONAME) == S_OK &&
		layer_size.cbSize.QuadPart == sizeof(int) + 2 * sizeof(ObjectClass *), "Layer slots use native pointer width");
	LayerClass restored;
	TEST_CHECK(layer_stream->Seek({}, STREAM_SEEK_SET, nullptr) == S_OK && restored.Load(layer_stream) == S_OK &&
		restored.Count() == 2 && !restored[0] && !restored[1], "Read native layer slots");
	struct SaveFile {
		char path[MAX_PATH] = {};
		DWORD cookie = 0;
		HRESULT com = CoInitialize(nullptr);
		~SaveFile() {
			if (cookie) CoRevokeClassObject(cookie);
			if (*path) {
				SetFileAttributesA(path, FILE_ATTRIBUTE_NORMAL);
				DeleteFileA(path);
			}
			if (SUCCEEDED(com)) CoUninitialize();
		}
	} file;
	TEST_CHECK(SUCCEEDED(file.com) && GetTempFileNameA(".", "ra2", 0, file.path), "Reserve a unique save file");
	IClassFactoryPtr factory(new TClassFactory<CStreamClass>);
	TEST_CHECK(CoRegisterClassObject(CLSID_CompressStream, factory, CLSCTX_INPROC_SERVER,
		REGCLS_MULTIPLEUSE, &file.cookie) == S_OK, "Register the game compression stream");

	auto scenario = std::make_unique<ScenarioClass>();
	Scen = scenario.get();
	auto rules = std::make_unique<RulesClass>();
	Rule = rules.get();
	auto tactical = std::make_unique<Tactical>();
	auto country = std::make_unique<HouseTypeClass>("TestCountry");
	auto house = std::make_unique<HouseClass>(country.get());
	PlayerPtr = house.get();
	Session.Type = GAME_NORMAL;
	Frame = 0;
	Map.PlayRect = Rect(0, 0, 2, 2);
	TEST_CHECK(Map.Array.Resize(MAP_CELL_W * MAP_CELL_H), "Allocate the cell lookup table");
	std::fill_n(&Map.Array[0], Map.Array.Length(), nullptr);
	Map.CellZoneCount = Map.ZoneCount = 1;
	Map.CellZones = new CellZoneStruct[1]{};
	for (auto &zone : Map.Zones) zone = new unsigned short[1]{};
	VeinholeMonsterClass::Init_Vein_Growth_System(true);
	ListInit(&Voc_StaticSoundListHead);

	IStreamPtr raw;
	STATSTG size = {};
	TEST_CHECK(CreateStreamOnHGlobal(nullptr, TRUE, &raw) == S_OK && Put_All(raw, 0) &&
		raw->Stat(&size, STATFLAG_NONAME) == S_OK && size.cbSize.QuadPart > CStreamClass::BUFFER_SIZE,
		"Write the uncompressed campaign object graph");
	TEST_CHECK(_CrtCheckMemory(), "Heap after Put_All");
	TEST_CHECK(Save_Game(file.path, L"Frame zero", false), "Save a frame-zero campaign");
	TEST_CHECK(_CrtCheckMemory(), "Heap after Save_Game and storage commit");
	CellZoneStruct *zones = Map.CellZones;
	Map.CellZones = nullptr;
	bool overwritten = Save_Game(file.path, L"Incomplete", false);
	Map.CellZones = zones;
	TEST_CHECK(!overwritten, "An unwritable map rejects the replacement save");
	SaveVersionInfo info;
	TEST_CHECK(SetFileAttributesA(file.path, FILE_ATTRIBUTE_READONLY) && Get_Savefile_Info(file.path, &info) &&
		info.Get_Game_Type() == GAME_NORMAL &&
		std::wcscmp(info.Get_Scenario_Description(), L"Frame zero") == 0, "Reopen committed campaign metadata");
	wchar_t name[MAX_PATH];
	IStoragePtr storage;
	IStreamPtr contents;
	TEST_CHECK(MultiByteToWideChar(CP_ACP, 0, file.path, -1, name, MAX_PATH) &&
		StgOpenStorage(name, nullptr, STGM_READ | STGM_SHARE_DENY_WRITE, nullptr, 0, &storage) == S_OK &&
		storage->OpenStream(L"CONTENTS", nullptr, STGM_READ | STGM_SHARE_EXCLUSIVE, 0, &contents) == S_OK,
		"Open the saved campaign contents read-only");
	CStreamClass reader;
	std::vector<unsigned char> decoded(size.cbSize.LowPart);
	ULONG read = 0;
	TEST_CHECK(reader.Link_Stream(contents) == S_OK &&
		reader.Read(decoded.data(), size.cbSize.LowPart, &read) == S_OK && read == decoded.size(),
		"Read the entire Put_All payload through the game decompressor");
	unsigned char trailer[16];
	LARGE_INTEGER end = {};
	end.QuadPart = -static_cast<LONGLONG>(sizeof(trailer));
	TEST_CHECK(raw->Seek(end, STREAM_SEEK_END, nullptr) == S_OK && raw->Read(trailer, sizeof(trailer), &read) == S_OK &&
		read == sizeof(trailer) && std::memcmp(trailer, decoded.data() + decoded.size() - sizeof(trailer), sizeof(trailer)) == 0 &&
		reader.Read(trailer, 1, &read) != S_OK && reader.Unlink_Stream(nullptr) == S_OK, "Speech and theme end at EOF");
	TEST_CHECK(_CrtCheckMemory(), "Heap after decoding the committed campaign");
	CStreamClass writer;
	TEST_CHECK(writer.Link_Stream(contents) == S_OK, "Link compressor to read-only storage");
	HRESULT denied = writer.Write(decoded.data(), CStreamClass::BUFFER_SIZE, nullptr);
	TEST_CHECK(FAILED(denied) && writer.Write(trailer, sizeof(trailer), nullptr) == denied &&
		writer.Unlink_Stream(nullptr) == denied, "A failed backing write reaches subsequent writes and the final flush");
	TEST_CHECK(writer.Link_Stream(raw) == S_OK && writer.Write(nullptr, 0, &read) == S_OK && read == 0 &&
		writer.Write(trailer, sizeof(trailer), nullptr) == S_OK && writer.Unlink_Stream(nullptr) == S_OK,
		"A new stream starts with a clean writer");
	PlayerPtr = nullptr;
	house.reset();
	country.reset();
	Rule = nullptr;
	Scen = nullptr;
	return true;
}

bool Test_Named_Save_Metadata()
{
	IStoragePtr storage;
	TEST_CHECK(StgCreateDocfile(nullptr, STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE | STGM_DELETEONRELEASE,
		0, &storage) == S_OK, "Create temporary structured storage");
	SaveVersionInfo source;
	char executable[260];
	std::memset(executable, 'x', sizeof(executable) - 1);
	executable[sizeof(executable) - 1] = 0;
	source.Set_Executable_Name(executable);
	source.Set_Scenario_Description(L"Named streams");
	source.Set_Player_House(L"Allies");
	source.Set_Internal_Version(42);
	TEST_CHECK(source.Save(storage) == S_OK, "Write both sets of save metadata");
	IPropertySetStoragePtr properties(storage);
	TEST_CHECK(properties && properties->Delete(FMTID_SummaryInformation) == S_OK, "Keep only legacy named streams");
	SaveVersionInfo restored;
	TEST_CHECK(restored.Load(storage) == S_OK && restored.Get_Internal_Version() == 42 &&
		std::wcscmp(restored.Get_Scenario_Description(), L"Named streams") == 0 &&
		std::wcscmp(restored.Get_Player_House(), L"Allies") == 0 &&
		std::strcmp(restored.Get_Executable_Name(), executable) == 0, "Read named UTF-16 streams and full executable name");
	IStreamPtr truncated;
	TEST_CHECK(storage->OpenStream(Stream_Name_From_ID(PIDSI_PLAYER_HOUSE), nullptr,
		STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, &truncated) == S_OK, "Open the house-name stream");
	ULARGE_INTEGER one = {};
	one.QuadPart = 1;
	TEST_CHECK(truncated->SetSize(one) == S_OK, "Truncate the final UTF-16 character");
	truncated.Release();
	TEST_CHECK(FAILED(restored.Load(storage)) && std::wcscmp(restored.Get_Player_House(), L"Allies") == 0,
		"Short metadata leaves the last good values intact");
	return true;
}

bool Test_Packed_Wide_Strings(void)
{
	std::printf("[TEST 9] Packed lobby names...\n");
	unsigned char encoded[] = {0xc1, 0x80, 0x88, 0x82, 0xb0, 0x88, 0x80, 0xa2,
	                           0x80, 0x8a, 0x81, 0xb0, 0x84, 0x80, 0x80, 0};
	Wstring packed = Wide_To_7_Bit(WideWstring(L"ABCDEF"));
	TEST_CHECK(packed.length() + 1 == sizeof(encoded), "Packed name length");
	TEST_CHECK(std::memcmp(packed.get(), encoded, sizeof(encoded)) == 0, "Packed name representation");
	wchar_t bounded[8] = {};
	bounded[7] = 0x1234;
	TEST_CHECK(Bit_Unstuff_String(encoded, bounded, 7) == 7, "Decoder word count includes terminator");
	TEST_CHECK(std::wcscmp(bounded, L"ABCDEF") == 0 && bounded[7] == 0x1234, "Decoder crossed word boundary");
	TEST_CHECK(Bit_Unstuff_String(encoded, bounded, 2) == 2 && bounded[0] == L'A' && bounded[1] == 0,
		"Short output must be terminated");
	TEST_CHECK(Bit_Unstuff_String(nullptr, nullptr, 0) == 0, "Zero capacity must not access either buffer");
	TEST_CHECK(Wide_From_7_Bit(Wstring()).length() == 0, "Empty packed input");
	for (wchar_t const * value : {L"", L"A", L"A\u6c34\u03a9", L"ABCDEFG"}) {
		TEST_CHECK(Wide_From_7_Bit(Wide_To_7_Bit(WideWstring(value))) == value, "Packed name round trip");
	}
	std::printf("  PASS\n");
	return true;
}
#endif

}

int main(void)
{
	bool ok = true;
	ok = Test_Blowfish_Builtin() && ok;
	ok = Test_AudLock_And_Channel_Safety() && ok;
	ok = Test_Timers_Monotonic_And_No_Tick0_Wrap() && ok;
	ok = Test_Bink_Missing_Graceful_Skip() && ok;
	ok = Test_CopyProtection_And_FPU() && ok;
	ok = Test_LAA_HighBit_Pointer_Safety() && ok;
	ok = Test_Audio_Streamer_Lifecycle() && ok;
	ok = Test_Com_Map_Identity_And_Lifetime() && ok;
#ifdef RA2_MODERN_BUILD
	ok = Test_Speech_Queue_Allocation() && ok;
	ok = Test_Combat_Audio() && ok;
	ok = Test_Wave_Formats() && ok;
	ok = Test_DirectSound_Channels() && ok;
	ok = _CrtCheckMemory() && ok;
	ok = Test_Packed_Wide_Strings() && ok;
#ifdef _WIN64
	ok = Test_Native64_Pointers() && ok;
	ok = Test_Native64_Object_Stream() && ok;
#endif
	ok = Test_Sidebar_Rows() && ok;
	ok = Test_Save_Compression() && ok;
	ok = Test_Campaign_Save() && ok;
	ok = Test_Named_Save_Metadata() && ok;
#endif

	if (!ok) {
		std::fprintf(stderr, "\nWIN RUNTIME TEST SUITE FAILED.\n");
		return 1;
	}
	std::printf("\nALL WIN RUNTIME TESTS PASSED.\n");
	return 0;
}

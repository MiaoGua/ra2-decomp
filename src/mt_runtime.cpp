// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors

#include "always.h"

#ifdef RA2_MODERN_BUILD

#include "mt_runtime.h"
#include "ini.h"

#include <atomic>
#include <cfloat>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

enum {
	MT_MAX_WORKERS = 16,
	MT_DEFAULT_MAX_WORKERS = 8,
	MT_SPIN_ITERATIONS = 256
};

thread_local bool g_InParallelRegion = false;
thread_local int g_CurrentWorkerIndex = 0;

// Aligns worker x87/SSE rounding mode with WinMain startup configuration.
void Init_Worker_FPU_State(void)
{
#if defined(_MSC_VER) && defined(_M_IX86)
	_controlfp(_RC_CHOP, _MCW_RC);
#endif
}

struct WorkerPoolState {
	std::mutex DispatchMutex;
	std::mutex Mutex;
	std::vector<std::thread> Threads;

	std::atomic<int> WorkerCount{0};
	std::atomic<bool> EnableRender{true};
	std::atomic<bool> EnablePathfinding{true};
	std::atomic<bool> EnableCombat{true};
	std::atomic<bool> ForceParallelForTest{false};
	std::atomic<bool> Initialized{false};

	MTRuntime::TaskRangeFn CurrentFn{nullptr};
	void * CurrentContext{nullptr};
	int CurrentCount{0};
	int CurrentGrain{1};

	std::atomic<int> NextIndex{0};
	std::atomic<int> PendingWorkers{0};
	std::atomic<std::uint32_t> DispatchEpoch{0};
	std::atomic<bool> StopRequested{false};

	~WorkerPoolState(void)
	{
		Stop_Threads();
	}

	void Worker_Loop(int worker_index)
	{
		Init_Worker_FPU_State();
		std::uint32_t expected_epoch = 1;

		for (;;) {
			int spin = MT_SPIN_ITERATIONS;
			while (DispatchEpoch.load(std::memory_order_acquire) != expected_epoch) {
				if (spin > 0) {
					--spin;
#ifdef _WIN32
					YieldProcessor();
#endif
				} else {
					DispatchEpoch.wait(expected_epoch - 1, std::memory_order_acquire);
				}
			}
			++expected_epoch;

			if (StopRequested.load(std::memory_order_relaxed)) {
				if (PendingWorkers.fetch_sub(1, std::memory_order_acq_rel) == 1) {
					PendingWorkers.notify_all();
				}
				break;
			}

			MTRuntime::TaskRangeFn const fn = CurrentFn;
			void * const ctx = CurrentContext;
			int const count = CurrentCount;
			int const grain = CurrentGrain;

			g_InParallelRegion = true;
			g_CurrentWorkerIndex = worker_index;
			for (;;) {
				int const begin = NextIndex.fetch_add(grain, std::memory_order_relaxed);
				if (begin >= count) {
					break;
				}
				int const end = (begin + grain < count) ? (begin + grain) : count;
				fn(begin, end, worker_index, ctx);
			}
			g_CurrentWorkerIndex = 0;
			g_InParallelRegion = false;

			if (PendingWorkers.fetch_sub(1, std::memory_order_acq_rel) == 1) {
				PendingWorkers.notify_all();
			}
		}
	}

	void Stop_Threads_Locked(void)
	{
		if (Threads.empty()) {
			return;
		}
		int const bg_count = static_cast<int>(Threads.size());
		StopRequested.store(true, std::memory_order_relaxed);
		PendingWorkers.store(bg_count, std::memory_order_relaxed);
		DispatchEpoch.fetch_add(1, std::memory_order_release);
		DispatchEpoch.notify_all();

		for (std::size_t i = 0; i < Threads.size(); ++i) {
			if (Threads[i].joinable()) {
				Threads[i].join();
			}
		}
		Threads.clear();
		StopRequested.store(false, std::memory_order_relaxed);
		DispatchEpoch.store(0, std::memory_order_relaxed);
		PendingWorkers.store(0, std::memory_order_relaxed);
	}

	void Stop_Threads(void)
	{
		std::lock_guard<std::mutex> lock(Mutex);
		Stop_Threads_Locked();
	}

	void Ensure_Threads_Started(int desired_workers)
	{
		int const desired_bg = (desired_workers > 1) ? (desired_workers - 1) : 0;
		if (static_cast<int>(Threads.size()) == desired_bg) {
			return;
		}
		std::lock_guard<std::mutex> lock(Mutex);
		if (static_cast<int>(Threads.size()) == desired_bg) {
			return;
		}
		Stop_Threads_Locked();
		if (desired_bg > 0) {
			Threads.reserve(static_cast<std::size_t>(desired_bg));
			for (int i = 0; i < desired_bg; ++i) {
				int const worker_index = i + 1;
				Threads.emplace_back(&WorkerPoolState::Worker_Loop, this, worker_index);
			}
		}
	}
};

WorkerPoolState & Pool(void)
{
	static WorkerPoolState state;
	if (!state.Initialized.load(std::memory_order_acquire)) {
		std::lock_guard<std::mutex> lock(state.Mutex);
		if (!state.Initialized.load(std::memory_order_relaxed)) {
			state.WorkerCount.store(MTRuntime::Default_Worker_Count(), std::memory_order_relaxed);
			state.Initialized.store(true, std::memory_order_release);
		}
	}
	return state;
}

int Clamp_Workers(int workers)
{
	if (workers <= 0) {
		return MTRuntime::Default_Worker_Count();
	}
	if (workers > MT_MAX_WORKERS) {
		return MT_MAX_WORKERS;
	}
	return workers;
}

} // namespace

int MTRuntime::Default_Worker_Count(void)
{
	unsigned int const hw = std::thread::hardware_concurrency();
	if (hw <= 1) {
		return 1;
	}
	if (hw > MT_DEFAULT_MAX_WORKERS) {
		return MT_DEFAULT_MAX_WORKERS;
	}
	return static_cast<int>(hw);
}

void MTRuntime::Configure(int worker_threads, bool enable_render, bool enable_pathfinding, bool enable_combat)
{
	WorkerPoolState & pool = Pool();
	int const clamped = Clamp_Workers(worker_threads);
	std::lock_guard<std::mutex> dispatch_lock(pool.DispatchMutex);
	{
		std::lock_guard<std::mutex> lock(pool.Mutex);
		pool.Stop_Threads_Locked();
		pool.WorkerCount.store(clamped, std::memory_order_relaxed);
		pool.EnableRender.store(enable_render, std::memory_order_relaxed);
		pool.EnablePathfinding.store(enable_pathfinding, std::memory_order_relaxed);
		pool.EnableCombat.store(enable_combat, std::memory_order_relaxed);
	}
}

void MTRuntime::Configure_From_INI(INIClass const & ini)
{
	int const threads = ini.Get_Int("MultiThreading", "WorkerThreads", 0);
	bool const enable_render = ini.Get_Bool("MultiThreading", "EnableMultithreadedRender", true);
	bool const enable_path = ini.Get_Bool("MultiThreading", "EnableMultithreadedPathfinding", true);
	bool const enable_combat = ini.Get_Bool("MultiThreading", "EnableMultithreadedCombat", true);
	Configure(threads, enable_render, enable_path, enable_combat);
}

MTExtensionConfig MTRuntime::Read_Extension_Config(INIClass const & ini)
{
	MTExtensionConfig config;
	config.extended_houses = ini.Get_Bool("MultiThreading", "EnableExtendedHouses", config.extended_houses);
	int const budget = ini.Get_Int("MultiThreading", "ExtensionFuelBudget", config.fuel_budget);
	config.fuel_budget = budget >= 0 ? static_cast<unsigned>(budget) : 0;
	return config;
}

void MTRuntime::Shutdown(void)
{
	WorkerPoolState & pool = Pool();
	std::lock_guard<std::mutex> dispatch_lock(pool.DispatchMutex);
	pool.Stop_Threads();
}

int MTRuntime::Worker_Count(void)
{
	return Pool().WorkerCount.load(std::memory_order_relaxed);
}

bool MTRuntime::Render_Enabled(void)
{
	return Pool().EnableRender.load(std::memory_order_relaxed);
}

bool MTRuntime::Pathfinding_Enabled(void)
{
	return Pool().EnablePathfinding.load(std::memory_order_relaxed);
}

bool MTRuntime::Is_Combat_Enabled(void)
{
	return Pool().EnableCombat.load(std::memory_order_relaxed);
}

void MTRuntime::Set_Force_Parallel_For_Test(bool force)
{
	Pool().ForceParallelForTest.store(force, std::memory_order_relaxed);
}

bool MTRuntime::Force_Parallel_For_Test(void)
{
	return Pool().ForceParallelForTest.load(std::memory_order_relaxed);
}

bool MTRuntime::Is_Render_Active(void)
{
	WorkerPoolState & pool = Pool();
	if (!pool.EnableRender.load(std::memory_order_relaxed)) {
		return false;
	}
	return pool.WorkerCount.load(std::memory_order_relaxed) > 1 || pool.ForceParallelForTest.load(std::memory_order_relaxed);
}

bool MTRuntime::Is_Pathfinding_Active(void)
{
	WorkerPoolState & pool = Pool();
	if (!pool.EnablePathfinding.load(std::memory_order_relaxed)) {
		return false;
	}
	return pool.WorkerCount.load(std::memory_order_relaxed) > 1 || pool.ForceParallelForTest.load(std::memory_order_relaxed);
}

bool MTRuntime::In_Parallel_Region(void)
{
	return g_InParallelRegion;
}

void MTRuntime::Parallel_For(int count, int grain, TaskRangeFn fn, void * context)
{
	if (count <= 0 || fn == nullptr) {
		return;
	}
	if (grain <= 0) {
		grain = 1;
	}

	WorkerPoolState & pool = Pool();
	if (g_InParallelRegion) {
		fn(0, count, g_CurrentWorkerIndex, context);
		return;
	}

	std::lock_guard<std::mutex> dispatch_lock(pool.DispatchMutex);
	int const active_workers = pool.WorkerCount.load(std::memory_order_relaxed);
	if (active_workers <= 1 || count <= grain) {
		g_InParallelRegion = true;
		g_CurrentWorkerIndex = 0;
		fn(0, count, 0, context);
		g_InParallelRegion = false;
		return;
	}

	pool.Ensure_Threads_Started(active_workers);
	int const bg_count = static_cast<int>(pool.Threads.size());
	if (bg_count <= 0) {
		g_InParallelRegion = true;
		g_CurrentWorkerIndex = 0;
		fn(0, count, 0, context);
		g_InParallelRegion = false;
		return;
	}

	pool.CurrentFn = fn;
	pool.CurrentContext = context;
	pool.CurrentCount = count;
	pool.CurrentGrain = grain;
	pool.NextIndex.store(0, std::memory_order_relaxed);
	pool.PendingWorkers.store(bg_count, std::memory_order_relaxed);
	pool.DispatchEpoch.fetch_add(1, std::memory_order_release);
	pool.DispatchEpoch.notify_all();

	g_InParallelRegion = true;
	g_CurrentWorkerIndex = 0;
	for (;;) {
		int const begin = pool.NextIndex.fetch_add(grain, std::memory_order_relaxed);
		if (begin >= count) {
			break;
		}
		int const end = (begin + grain < count) ? (begin + grain) : count;
		fn(begin, end, 0, context);
	}
	g_InParallelRegion = false;

	int spin = MT_SPIN_ITERATIONS;
	for (;;) {
		int const pending = pool.PendingWorkers.load(std::memory_order_acquire);
		if (pending == 0) {
			break;
		}
		if (spin > 0) {
			--spin;
#ifdef _WIN32
			YieldProcessor();
#endif
		} else {
			pool.PendingWorkers.wait(pending, std::memory_order_acquire);
		}
	}
}

#endif // RA2_MODERN_BUILD

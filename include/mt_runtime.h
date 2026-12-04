// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

#ifdef RA2_MODERN_BUILD

class INIClass;

struct MTExtensionConfig {
	bool extended_houses = true;
	unsigned fuel_budget = 100000;
};

// Shared persistent worker thread pool for parallel tactical rendering and pathfinding.
class MTRuntime
{
public:
	typedef void (__cdecl *TaskRangeFn)(int begin, int end, int worker_index, void * context);

	static void Configure(int worker_threads, bool enable_render, bool enable_pathfinding, bool enable_combat = true);
	static void Configure_From_INI(INIClass const & ini);
	static MTExtensionConfig Read_Extension_Config(INIClass const & ini);
	static void Shutdown(void);

	static int Default_Worker_Count(void);
	static int Worker_Count(void);
	static bool Render_Enabled(void);
	static bool Pathfinding_Enabled(void);
	static bool Is_Combat_Enabled(void);

	static void Set_Force_Parallel_For_Test(bool force);
	static bool Force_Parallel_For_Test(void);

	static bool Is_Render_Active(void);
	static bool Is_Pathfinding_Active(void);
	static bool In_Parallel_Region(void);

	static void Parallel_For(int count, int grain, TaskRangeFn fn, void * context);

	template<typename Fn>
	static void Parallel_For(int count, int grain, Fn && fn)
	{
		struct Adapter {
			Fn * Callable;
			static void __cdecl Invoke(int begin, int end, int worker_index, void * ctx)
			{
				(*static_cast<Adapter *>(ctx)->Callable)(begin, end, worker_index);
			}
		} adapter{&fn};
		Parallel_For(count, grain, &Adapter::Invoke, &adapter);
	}
};

#endif // RA2_MODERN_BUILD

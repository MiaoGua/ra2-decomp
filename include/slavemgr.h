// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

#include "abstract.h"
#include "ftimer.h"
#include "timer.h"
#include "vector.h"

class Cell;
class CellClass;
class HouseClass;
class InfantryClass;
class InfantryTypeClass;
class TechnoClass;

class SlaveManagerClass : public AbstractClass
{
		typedef AbstractClass BASECLASS;

	public:
		struct SlaveControl
		{
			InfantryClass * Slave;
			int State;
			CDTimerClass<FrameTimerClass> RespawnTimer;

			SlaveControl(void) : RespawnTimer(0) {}
		};

		TechnoClass * Owner;
		InfantryTypeClass * SlaveType;
		int SlaveCount;
		int RegenRate;
		int ReloadRate;
		DynamicVectorClass<SlaveControl *> SlaveNodes;
		CDTimerClass<FrameTimerClass> RespawnTimer;
		int State;
		int LastScanFrame;

		SlaveManagerClass(void);
		SlaveManagerClass(TechnoClass * owner, InfantryTypeClass * type, int number, int regen, int reload);
		SlaveManagerClass(NoInitClass const & x);
		virtual ~SlaveManagerClass(void) override;

		virtual HRESULT STDMETHODCALLTYPE GetClassID(CLSID * retval) override;
		virtual HRESULT STDMETHODCALLTYPE Load(IStream * stream) override;
		virtual HRESULT STDMETHODCALLTYPE Save(IStream * stream, BOOL cleardirty) override;

		virtual RTTIType Fetch_RTTI(void) const override;
		virtual int Fetch_Object_Size(void) const override;
		virtual void Compute_CRC(CRCEngine & crc) const override;
		virtual void AI(void) override;

		void SetOwner(TechnoClass * owner);
		void CreateSlave(SlaveControl * node);
		void Update_Slaves(void);
		void Update_Slave_Miner(void);
		Cell Find_Deployment_Cell(Cell cell);
		void Guard_Living_Slaves(void);
		void Mark_Slave_Lost(int index);
		void Release_Ready_Slaves(void);
		Cell Get_Slave_Entrance_Cell(void);
		Cell Get_Alternate_Slave_Entrance_Cell(void);
		bool Has_Nearby_Tiberium(void);
		Cell Find_Tiberium_Field(void);
		bool Is_Slave_Entrance(TechnoClass * slave, CellClass * cell);
		void LostSlave(InfantryClass * slave);
		void Killed(TechnoClass * killer, HouseClass * owner = NULL);
		void AllGuard(void);
		bool ShouldWakeUpNow(void);
		void Start_Scanning(void);
		void Start_Working(void);
		void Set_Miner_Travel_Destination(void);
		void Set_Miner_State(int state);
		void Deploy2(void);
};

extern DynamicVectorClass<SlaveManagerClass *> SlaveManagers;

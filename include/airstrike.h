// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

#include "abstract.h"
#include "vector.h"
#include "ftimer.h"
#include "timer.h"

class AircraftTypeClass;
class FootClass;
class ObjectClass;
class TechnoClass;

class AirstrikeClass : public AbstractClass
{
		typedef AbstractClass BASECLASS;

	public:
		int AirstrikeTeam;
		int EliteAirstrikeTeam;
		int PlaneCount;
		int PlanesLeft;
		int PlanesReleased;
		DWORD unknown_38;
		bool IsOnMission;
		bool unknown_bool_3D;
		DWORD TeamDissolveFrame;
		int AirstrikeRechargeTime;
		int EliteAirstrikeRechargeTime;
		TechnoClass * Owner;
		ObjectClass * Target;
		AircraftTypeClass * AirstrikeTeamType;
		AircraftTypeClass * EliteAirstrikeTeamType;
		FootClass * FirstObject;

		AirstrikeClass(void);
		AirstrikeClass(TechnoClass * owner);
		AirstrikeClass(NoInitClass const & x);
		virtual ~AirstrikeClass(void) override;

		virtual HRESULT STDMETHODCALLTYPE GetClassID(CLSID * retval) override;
		virtual HRESULT STDMETHODCALLTYPE Load(IStream * stream) override;
		virtual HRESULT STDMETHODCALLTYPE Save(IStream * stream, BOOL cleardirty) override;

		virtual RTTIType Fetch_RTTI(void) const override;
		virtual int Fetch_Object_Size(void) const override;
		virtual void Compute_CRC(CRCEngine & crc) const override;
		virtual void AI(void) override;
		void StartMission(ObjectClass * target);
		void Dispatch_Airstrike_Team(ObjectClass * target);
		void ResetTarget(ObjectClass * target);
		void ClearTarget(void);
		void Record_Plane_Release(void);
		void Dissolve_Team(void);
		void InvalidatePointer(AbstractClass * ptr);
		void Remove_Team_Member(FootClass * foot);
		bool Can_Start_Or_Retarget(ObjectClass * target);
};

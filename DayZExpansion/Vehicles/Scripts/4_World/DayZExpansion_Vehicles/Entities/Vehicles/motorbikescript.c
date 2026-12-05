#ifndef DAYZ_1_29
//! 1.30+
modded class MotorbikeScript
{
	ref ExpansionTow m_ExpansionTow;

	protected float m_Expansion_FuelCheckTime;

	void MotorbikeScript()
	{
		int numTowConnections = Expansion_NumberTowConnections();

		if (numTowConnections > 0)
		{
			m_ExpansionTow = new ExpansionTowT<MotorbikeScript>(this, numTowConnections);
			m_ExpansionTow.Init();
		}
	}

	ExpansionTow GetExpansionTow()
	{
		return m_ExpansionTow;
	}

#ifdef EXPANSION_MODSTORAGE
	override void CF_OnStoreSave(CF_ModStorageMap storage)
	{
		super.CF_OnStoreSave(storage);

		auto ctx = storage[DZ_Expansion_Vehicles];
		if (!ctx) return;

		m_ExpansionVehicle.OnStoreSave(ctx);
	}

	override bool CF_OnStoreLoad(CF_ModStorageMap storage)
	{
		if (!super.CF_OnStoreLoad(storage))
			return false;

		auto ctx = storage[DZ_Expansion_Vehicles];
		if (!ctx) return true;

		if (ctx.GetVersion() < 53)
			return true;

		if (!m_ExpansionVehicle.OnStoreLoad(ctx))
			return false;

		return true;
	}
#endif

	override void EEOnAfterLoad()
	{
		super.EEOnAfterLoad();

		m_ExpansionVehicle.OnHierarchyAfterLoad();
	}

	override void EEOnCECreate()
	{
		super.EEOnCECreate();

		m_ExpansionVehicle.OnCECreate();
	}

	override void OnCEIterate(float currentTime, float elapsedTime)
	{
		super.OnCEIterate(currentTime, elapsedTime);

		m_ExpansionVehicle.AutoCover();
	}

	override void EEItemAttached(EntityAI item, string slot_name)
	{
		super.EEItemAttached(item, slot_name);

		m_ExpansionVehicle.OnItemAttached(item, slot_name);
	}

	override void EEItemDetached(EntityAI item, string slot_name)
	{
		super.EEItemDetached(item, slot_name);

		m_ExpansionVehicle.OnItemDetached(item, slot_name);
	}

	override void OnContact(string zoneName, vector localPos, IEntity other, Contact data)
	{
		m_ExpansionVehicle.OnContact(zoneName, localPos, other, data, m_MomentumPrevTick, m_VelocityPrevTick, m_VehicleContactDamageCoef);

		super.OnContact(zoneName, localPos, other, data);
	}

	override protected float GetContactDamageCoef()
	{
		return super.GetContactDamageCoef() * m_ExpansionVehicle.GetContactDamageMultiplier();
	}

	override protected float GetCrewContactDamageCoef()
	{
		return super.GetCrewContactDamageCoef() * m_ExpansionVehicle.m_Settings.VehicleCrewDamageMultiplier;
	}

	override protected void OnContactCacheProcessed()
	{
		super.OnContactCacheProcessed();

		m_ExpansionVehicle.OnContactProcessed();
	}

	override void EEDelete(EntityAI parent)
	{
		super.EEDelete(parent);

		if (m_ExpansionTow)
			m_ExpansionTow.DestroyTow();
	}

	override void EEKilled( Object killer )
	{
		super.EEKilled( killer );

		m_ExpansionVehicle.OnDestroyed(killer);

		if (m_ExpansionTow)
			m_ExpansionTow.DestroyTow();
	}

	override void EOnPostSimulate(IEntity other, float timeSlice)
	{
		m_ExpansionVehicle.OnPostSimulate(timeSlice);

		if (g_Game.IsServer())
		{
			m_Expansion_FuelCheckTime += timeSlice;

			if (m_Expansion_FuelCheckTime > GameConstants.CARS_FLUIDS_TICK)
			{
				//! @note this is for additional fuel consumption (FuelConsumptionPercent != 100)
				if (EngineIsOn())
					m_ExpansionVehicle.ConsumeFuelOverTime(m_Expansion_FuelCheckTime);
	
				m_Expansion_FuelCheckTime = 0;
			}
		}
	}

	override bool IsVitalFuelTank()
	{
		if (m_ExpansionVehicle.CanBeDamaged())
			return super.IsVitalFuelTank();

		return false;
	}

	override void OnUpdate(float dt)
	{
		if (g_Game.IsServer() && m_DrownTime > 0 && !m_ExpansionVehicle.CanBeDamaged())
			m_DrownTime = 0.0;

		super.OnUpdate(dt);

		m_ExpansionVehicle.OnUpdate(dt);
	}

	override bool CanReceiveAttachment(EntityAI attachment, int slotId)
	{
		if (!super.CanReceiveAttachment(attachment, slotId))
			return false;

		if (!m_ExpansionVehicle.CanReceiveAttachment(attachment, slotId))
			return false;

		return true;
	}

	override bool CanReleaseAttachment(EntityAI attachment)
	{
		if (!super.CanReleaseAttachment(attachment))
			return false;

		if (!m_ExpansionVehicle.CanReleaseAttachment(attachment))
			return false;

		return true;
	}

	override bool IsInventoryVisible()
	{
		if (!super.IsInventoryVisible())
			return false;

		if (!m_ExpansionVehicle.IsInventoryVisible())
			return false;

		return true;
	}

	bool IsScriptedLightsOn()
	{
		return false;
	}

	bool IsVitalAircraftBattery()
	{
		return false;
	}

	bool IsVitalCarBattery()
	{
		return false;
	}

	bool IsVitalHelicopterBattery()
	{
		return false;
	}

	bool IsVitalTruckBattery()
	{
		return false;
	}

	bool Expansion_IsExploded()
	{
		return false;
	}
	
	override bool NameOverride(out string output)
	{
		//! @note normally m_ExpansionVehicle cannot be NULL since it's set on MotorbikeScript instantiation,
		//! but EntityAI initializes damagezones before we can set it and uses GetDisplayName if there are no damagezones configured
		if (m_ExpansionVehicle)
			return m_ExpansionVehicle.NameOverride(output);

		return false;
	}

	bool LeavingSeatDoesAttachment(int posIdx)
	{
		return false;
	}

	void Expansion_EngineSetNext()
	{
	}

	int Expansion_EngineGetCount()
	{
		return 1;
	}

	int Expansion_EngineGetCurrent()
	{
		return 0;
	}

	string Expansion_EngineGetName()
	{
		return "Bike";
	}

	float Expansion_EngineGetRPM(int index)
	{
		return EngineGetRPM();
	}

	float Expansion_EngineGetRPMIdle(int index)
	{
		return EngineGetRPMIdle();
	}

	bool Expansion_EngineIsOn(int index)
	{
		return EngineIsOn();
	}

	bool Expansion_EngineIsSpinning()
	{
		return EngineIsOn();
	}

	bool Expansion_HasGear()
	{
		return true;
	}

	void Expansion_SwitchGear()
	{
	}

	int Expansion_NumberTowConnections()
	{
		return 1;
	}

	void Expansion_GetTowConnection(int index, out vector position, out vector size)
	{
		vector minMax[2];
		GetCollisionBox(minMax);

		if (index == 0)
		{
			position = Vector(0.0, -minMax[0][1] * 0.15, minMax[1][2] + Expansion_GetTowLength());
		}

		if (index == 1)
		{
			position = Vector(0.0, -minMax[0][1] * 0.15, minMax[0][2] - Expansion_GetTowLength());
		}

		position[0] = dBodyGetCenterOfMass(this)[0];
		position[2] = position[2] - dBodyGetCenterOfMass(this)[2];

		size = "0.5 0.5 0.5";
	}

	vector Expansion_GetTowDirection()
	{
		return -GetDirection();
	}

	float Expansion_GetTowLength()
	{
		return 0.4;
	}

	vector Expansion_GetTowPosition()
	{
		vector minMax[2];
		GetCollisionBox(minMax);
		return Vector(0.0, minMax[0][1] * 0.15, minMax[0][2] - dBodyGetCenterOfMass(this)[2]);
	}

	override void OnVariablesSynchronized()
	{
		super.OnVariablesSynchronized();

		if (m_ExpansionTow)
			m_ExpansionTow.OnVariablesSynchronized();
	}

	ExpansionPhysicsState Expansion_GetPhysicsState()
	{
		return null;
	}

	override bool OnBeforeEngineStart()
	{
		if (!super.OnBeforeEngineStart())
			return false;

		if (!m_ExpansionVehicle.OnBeforeEngineStart(0))
			return false;

		return true;
	}

	override void OnEngineStart()
	{
		super.OnEngineStart();

		m_ExpansionVehicle.OnEngineStart(0);
	}

	override void OnEngineStop()
	{
		super.OnEngineStop();

		m_ExpansionVehicle.OnEngineStop(0);
	}

	void Expansion_EngineStart()
	{
		EngineStart();
	}

	int Expansion_EngineStartAnimation()
	{
		return DayZPlayerConstants.CMD_ACTIONMOD_STARTENGINE;
	}

	int Expansion_EngineStopAnimation()
	{
		return DayZPlayerConstants.CMD_ACTIONMOD_STOPENGINE;
	}

	float Expansion_GetThrottle(int index)
	{
		return GetThrottle();
	}

	void Expansion_OnDoorOpened(string selection)
	{
	}

	void Expansion_OnDoorClosed(string selection)
	{
	}

	void Expansion_OnGotOut(PlayerBase player, int seatIdx)
	{
	}

	// ------------------------------------------------------------------------

	[Obsolete("Use ExpansionTow::CreateTow")]
	void Expansion_CreateTow(Object tow, int index);

	[Obsolete("Use ExpansionTow::GetTowedEntity")]
	EntityAI Expansion_GetTowedEntity();

	[Obsolete("Use ExpansionTow::DestroyTow")]
	void Expansion_DestroyTow();

	[Obsolete("Use ExpansionTow::IsTowing")]
	bool Expansion_IsTowing();

	[Obsolete("Use ExpansionTow::GetOverlappingTowConnection")]
	bool Expansion_GetOverlappingTowConnection(vector towPosition, float towRadius, out int index);
};
#endif

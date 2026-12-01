modded class CarScript
{
	ref ExpansionTow m_ExpansionTow;

	void CarScript()
	{
		int numTowConnections = Expansion_NumberTowConnections();

		if (numTowConnections > 0)
		{
			m_ExpansionTow = new ExpansionTowT<CarScript>(this, numTowConnections);
			m_ExpansionTow.Init();
		}
	}

	ExpansionTow GetExpansionTow()
	{
		return m_ExpansionTow;
	}

	override void EEDelete(EntityAI parent)
	{
		super.EEDelete(parent);

		if (m_ExpansionTow)
			m_ExpansionTow.DestroyTow();
	}

	override void EEKilled(Object killer)
	{
		super.EEKilled(killer);

		if (m_ExpansionTow)
			m_ExpansionTow.DestroyTow();
	}

	override void OnInput(float dt)
	{
		super.OnInput(dt);

		if (m_ExpansionTow && m_ExpansionTow.m_TowConnectionMask != 0)
		{
			if ((GetEventMask() & EntityEvent.POSTSIMULATE) != EntityEvent.POSTSIMULATE)
				SetEventMask(EntityEvent.POSTSIMULATE);

			dBodyActive(this, ActiveState.ACTIVE);

			DisableSimulation(false);

			SetHandbrake(0);
			SetBrake(0);
			SetThrottle(0);
			SetSteering(0);
			SetBrakesActivateWithoutDriver(false);

			if (GearboxGetType() == CarGearboxType.MANUAL)
			{
				ShiftTo(CarGear.NEUTRAL);
			}
			else
			{
				//ShiftTo(CarAutomaticGearboxMode.N);
				ShiftTo(CarAutomaticGearboxMode.D);
			}
		}
	}

	int Expansion_NumberTowConnections()
	{
		return 2;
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

	vector Expansion_GetTowPosition()
	{
		vector minMax[2];
		GetCollisionBox(minMax);
		return Vector(0.0, minMax[0][1] * 0.15, minMax[0][2] - dBodyGetCenterOfMass(this)[2]);
	}

	vector Expansion_GetTowDirection()
	{
		return -GetDirection();
	}

	float Expansion_GetTowLength()
	{
		return 0.4;
	}

	override void OnVariablesSynchronized()
	{
		super.OnVariablesSynchronized();

		if (m_ExpansionTow)
			m_ExpansionTow.OnVariablesSynchronized();
	}

	// ------------------------------------------------------------------------

	[Obsolete("Use ExpansionTow::CreateTow")]
	void Expansion_CreateTow(Object tow, int index);

	[Obsolete("Use ExpansionTow::OnTowCreated")]
	/*private*/ bool Expansion_OnTowCreated(Object parent, vector towPos, int index);

	[Obsolete("Use ExpansionTow::GetTowedEntity")]
	EntityAI Expansion_GetTowedEntity();

	[Obsolete("Use ExpansionTow::DestroyTow")]
	void Expansion_DestroyTow();

	[Obsolete("Use ExpansionTow::OnTowDestroyed")]
	/*private*/ void Expansion_OnTowDestroyed(EntityAI parent, int connectionIndex);

	[Obsolete("Use ExpansionTow::IsTowing")]
	bool Expansion_IsTowing();

	[Obsolete("Use ExpansionTow::IsTowPointFree")]
	bool Expansion_IsTowPointFree(int index);

	[Obsolete("Use ExpansionTow::GetOverlappingTowConnection")]
	bool Expansion_GetOverlappingTowConnection(vector towPosition, float towRadius, out int index);

	[Obsolete("Use ExpansionTow::CanConnectTow")]
	bool Expansion_CanConnectTow(notnull Object other);

	[Obsolete("Use ExpansionTow::DBGTowing")]
	void Expansion_DBGTowing();
};

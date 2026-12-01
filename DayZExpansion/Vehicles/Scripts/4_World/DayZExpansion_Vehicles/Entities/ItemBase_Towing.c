modded class ItemBase
{
	ref ExpansionTow m_ExpansionTow;

	void ItemBase()
	{
		int numTowConnections = Expansion_NumberTowConnections();

		if (numTowConnections > 0)
		{
			m_ExpansionTow = new ExpansionTowT<ItemBase>(this, numTowConnections);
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

	int Expansion_NumberTowConnections();

	void Expansion_GetTowConnection(int index, out vector position, out vector size);

	vector Expansion_GetTowPosition()
	{
		vector minMax[2];
		GetCollisionBox(minMax);
		return Vector(0.0, minMax[0][1], minMax[0][2] - dBodyGetCenterOfMass(this)[2]);
	}

	vector Expansion_GetTowDirection()
	{
		return -GetDirection();
	}

	float Expansion_GetTowLength()
	{
		return 0.4;
	}

	bool Expansion_IsPlane()
	{
		return false;
	}

	bool Expansion_IsBike()
	{
		return false;
	}

	bool Expansion_IsBoat()
	{
		return false;
	}

	bool Expansion_IsHelicopter()
	{
		return false;
	}

	bool Expansion_IsCar()
	{
		return false;
	}

	bool Expansion_IsDuck()
	{
		return false;
	}

	override bool Expansion_CanObjectAttach(Object obj)
	{
		if (obj.IsMan())
			return Expansion_CanPlayerAttach();

		return false;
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

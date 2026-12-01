class ExpansionTow
{
	int m_NumberTowConnections;
	vector m_TowConnectionPosition;
	vector m_TowConnectionSize;
	ref map<int, ref ExpansionTowConnection> m_Connections = new map<int, ref ExpansionTowConnection>();
	int m_TowConnectionSynchMask;
	int m_TowConnectionMask;
	int m_TowConnectionIndex;
	bool m_IsTowing;
	EntityAI m_ChildTow;
	int m_ChildTowNetworkIDLow;
	int m_ChildTowNetworkIDHigh;

	void ExpansionTow(EntityAI entity, int numberTowConnections)
	{
		m_NumberTowConnections = numberTowConnections;

		for (int i = 0; i < NumberTowConnections(); i++)
		{
			m_Connections[i] = new ExpansionTowConnection();
		}
	}

	void Init()
	{
		EntityAI entity = GetEntity();

		entity.RegisterNetSyncVariableBool("m_ExpansionTow.m_IsTowing");

		entity.RegisterNetSyncVariableInt("m_ExpansionTow.m_TowConnectionSynchMask");

		entity.RegisterNetSyncVariableInt("m_ExpansionTow.m_ChildTowNetworkIDLow");
		entity.RegisterNetSyncVariableInt("m_ExpansionTow.m_ChildTowNetworkIDHigh");
	}

	static ExpansionTow Get(IEntity entity)
	{
		ExpansionTow tow;
		EnScript.GetClassVar(entity, "m_ExpansionTow", 0, tow);
		return tow;
	}

	static bool Get(out ExpansionTow tow, IEntity entity)
	{
		tow = Get(entity);

		if (tow)
			return true;

		return false;
	}

	EntityAI GetEntity();

	int NumberTowConnections()
	{
		return m_NumberTowConnections;
	}

	void GetTowConnection(int index, out vector position, out vector size);

	bool GetOverlappingTowConnection(vector towPosition, float towRadius, out int index)
	{
		index = -1;

		towPosition = GetEntity().WorldToModel(towPosition);

		int numberTowConnections = NumberTowConnections();
		for (int i = 0; i < numberTowConnections; ++i)
		{
			if (m_Connections[i].m_Attached)
				continue;

			vector conPos, conSize;
			GetTowConnection(i, conPos, conSize);

			if (Math3D.IntersectSphereBox(towPosition, towRadius, conPos - conSize, conPos + conSize))
			{
				index = i;
				return true;
			}
		}

		return false;
	}

	vector GetTowDirection();

	float GetTowLength();

	bool CanConnectTow(notnull ExpansionTow other)
	{
		if (other.NumberTowConnections() > 0 && !other.IsTowing())
		{
			ExpansionVehicle vehicle;
			if (!ExpansionVehicle.Get(vehicle, other.GetEntity()) || !vehicle.IsLocked())
				return true;
		}

		return false;
	}

	vector GetTowPosition();

	vector GetTowPositionWS()
	{
		return GetEntity().ModelToWorld(GetTowPosition());
	}

	EntityAI GetTowedEntity()
	{
		if (m_IsTowing)
			return m_ChildTow;

		return null;
	}

	bool IsTowing()
	{
		return m_IsTowing;
	}

	bool IsTowPointFree(int index)
	{
		return !m_Connections[index].m_Attached;
	}

	void CreateTow(Object tow, int index)
	{
		if (m_IsTowing)
			return;

		ExpansionTow childTow;

		if (!ExpansionTow.Get(childTow, tow))
			return;

		m_ChildTow = EntityAI.Cast(tow);
		m_IsTowing = true;
		m_TowConnectionIndex = index;

		bool success = childTow.OnTowCreated(GetEntity(), GetTowPosition(), m_TowConnectionIndex);

		if (!success)
		{
			m_ChildTow = null;
			m_IsTowing = false;
			m_TowConnectionIndex = -1;
			return;
		}

		if (!g_Game.IsClient())
		{
			m_ChildTow.GetNetworkID(m_ChildTowNetworkIDLow, m_ChildTowNetworkIDHigh);

			GetEntity().SetSynchDirty();
		}
	}

	/*private*/ bool OnTowCreated(Object parent, vector towPos, int index)
	{
		if (index < 0 || index >= NumberTowConnections())
			return false;

		vector connectionPoint;
		vector connectionSize;  //! TODO: Unused. Remove?

		ExpansionVehicle parentVehicle;
		if (ExpansionVehicle.Get(parentVehicle, parent) && parentVehicle.IsHelicopter())
		{
			//! For helicopters, we want the towed entity dangling from center of mass, not from the front
			connectionPoint = dBodyGetCenterOfMass(parent);

			vector minMax[2];
			if (parent.GetCollisionBox(minMax))
				connectionPoint[1] = connectionPoint[1] + minMax[1][1];
		}
		else
		{
			GetTowConnection(index, connectionPoint, connectionSize);
		}

		m_TowConnectionSynchMask |= 1 << index;
		m_TowConnectionMask = m_TowConnectionSynchMask;

		m_Connections[index].m_Joint = dJointCreateBallSocket(parent, GetEntity(), towPos, connectionPoint, false, 0.1);
		m_Connections[index].m_Parent = EntityAI.Cast(parent);
		m_Connections[index].m_Attached = true;

		ExpansionVehicle vehicle;
		if (ExpansionVehicle.Get(vehicle, GetEntity()))
			vehicle.OnTowCreated();

		if (g_Game.IsServer())
			GetEntity().SetSynchDirty();

		return true;
	}

	void DestroyTow()
	{
		if (!m_IsTowing)
			return;

		ExpansionTow tow;
		if (ExpansionTow.Get(tow, m_ChildTow))
			tow.OnTowDestroyed(GetEntity(), m_TowConnectionIndex);

		m_ChildTow = null;
		m_IsTowing = false;
		m_TowConnectionIndex = -1;

		if (g_Game.IsServer())
			GetEntity().SetSynchDirty();
	}

	/*private*/ void OnTowDestroyed(EntityAI parent, int connectionIndex)
	{
		dJointDestroy(m_Connections[connectionIndex].m_Joint);
		m_Connections[connectionIndex].m_Parent = null;
		m_Connections[connectionIndex].m_Attached = false;

		m_TowConnectionSynchMask &= ~(1 << connectionIndex);
		m_TowConnectionMask = m_TowConnectionSynchMask;


		ExpansionVehicle vehicle;
		if (ExpansionVehicle.Get(vehicle, GetEntity()))
			vehicle.OnTowDestroyed();

		if (g_Game.IsServer())
			GetEntity().SetSynchDirty();
	}

	void OnVariablesSynchronized()
	{
		if (!IsMissionOffline())
		{
			m_ChildTow = null;

			if (m_IsTowing)
				m_ChildTow = EntityAI.Cast(g_Game.GetObjectByNetworkId(m_ChildTowNetworkIDLow, m_ChildTowNetworkIDHigh));

			if (m_TowConnectionMask != m_TowConnectionSynchMask)
			{
				m_TowConnectionMask = m_TowConnectionSynchMask;

				int numberTowConnections = NumberTowConnections();
				for (int i = 0; i < numberTowConnections; ++i)
				{
					int attached = (m_TowConnectionMask >> i) & 1;
					m_Connections[i].m_Attached = attached;
				}
			}
		}
	}

	void DBGTowing()
	{
		vector transform[4];
		GetEntity().GetTransform(transform);

		int numberTowConnections = NumberTowConnections();
		for (int i = 0; i < numberTowConnections; ++i)
		{
			vector position;
			vector size;
			GetTowConnection(i, position, size);

			vector minMax[2];

			minMax[0] = position - size;
			minMax[1] = position + size;

			//DGBDrawBoundingBox(transform, minMax);
		}

		//DBGDrawSphere(ModelToWorld(Expansion_GetTowPosition()), Expansion_GetTowLength());
	}
}

class ExpansionWreckingBall: ItemBase
{
	void ExpansionWreckingBall()
	{
		SetEventMask(EntityEvent.CONTACT);

		CreateDynamicPhysics(PhxInteractionLayers.DYNAMICITEM);
		SetDynamicPhysicsLifeTime(-1);
		dBodySetSleepingTreshold(this, 0.01, 0.017453);
	}

	override void EOnContact(IEntity other, Contact extra)
	{
		if (!g_Game.IsServer())
			return;

		EntityAI otherEntity;

		if (!Class.CastTo(otherEntity, other))
			return;

		if (otherEntity.GetHierarchyParent())
			return;

		ExpansionTow tow;
		if (ExpansionTow.Get(tow, otherEntity) && tow.GetTowedEntity() == this)
			return;

		//! Calculate impulse ignoring velocity and mass of other entity

		float otherVelocityBefore;
		float otherMomentumPrevTick;

		EnScript.GetClassVar(other, "m_MomentumPrevTick", 0, otherMomentumPrevTick);

		if (otherMomentumPrevTick > 0)
		{
			float otherMass = dBodyGetMass(other);
			if (otherMass > 0)
				otherVelocityBefore = otherMomentumPrevTick / otherMass;
		}

		float normalVelocityBefore = extra.RelativeNormalVelocityBefore + otherVelocityBefore;

		if (otherVelocityBefore != 0 && normalVelocityBefore >= 0)
			return;

		float impulse = extra.Impulse - otherMomentumPrevTick;

		Transport transport;
		if (Class.CastTo(transport, otherEntity))
		{
			//! Vanilla GetContactDamageCoef is protected...
			float contactDamageCoef;
			g_Game.GameScript.CallFunction(transport, "GetContactDamageCoef", contactDamageCoef, null);
			impulse *= contactDamageCoef;
		}

	#ifdef DIAG_DEVELOPER
		PrintFormat("%1 relNormVelBefore %2 otherVelBefore %3 otherMomentumPrevTick %4 impulse %5 -> %6", otherEntity, extra.RelativeNormalVelocityBefore, otherVelocityBefore, otherMomentumPrevTick, extra.Impulse, impulse);
	#endif

		if (impulse > 0)
			Expansion_ApplyWreckingBallDamage(otherEntity, extra, impulse);
	}

	void Expansion_ApplyWreckingBallDamage(EntityAI otherEntity, Contact contact, float impulse)
	{
		string dmgZone;

		vector begPos = GetPosition() + "0 0.75 0";  //! center of ball
		vector endPos = contact.Position + vector.Direction(begPos, contact.Position).Normalized() * Math.AbsFloat(contact.PenetrationDepth);
		vector hitPos;
		vector hitDir;
		int component;
		set<Object> results = new set<Object>;

		if (DayZPhysics.RaycastRV(begPos, endPos, hitPos, hitDir, component, results, null, this, false, false, ObjIntersectIFire))
			dmgZone = otherEntity.GetDamageZoneNameByComponentIndex(component);

		vector transform[4];
		otherEntity.GetTransform(transform);
		vector localPos = contact.Position.InvMultiply4(transform);

	#ifdef DIAG_DEVELOPER
		PrintFormat("Wrecking %1 %2 %3 depth %4 impulse %5 -> %6", otherEntity, dmgZone, ExpansionStatic.VectorToString(localPos), contact.PenetrationDepth, contact.Impulse, impulse);
	#endif

		otherEntity.ProcessDirectDamage(DamageType.CUSTOM, this, dmgZone, "TransportHit", localPos, impulse);

		ExpansionVehicle vehicle;
		if (ExpansionVehicle.Get(vehicle, otherEntity))
			vehicle.OnContactProcessed();
	}

	override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
	{
		return false;
	}

	override bool CanPutInCargo(EntityAI parent)
	{
		return false;
	}

	override bool CanPutIntoHands(EntityAI parent)
	{
		return false;
	}

	override bool IsHealthVisible()
	{
		return false;
	}

	override bool IsInventoryVisible()
	{
		return false;
	}

	override int Expansion_NumberTowConnections()
	{
		return 1;
	}

	override void Expansion_GetTowConnection(int index, out vector position, out vector size)
	{
		position = "0 0.75 0";
		size = "1 1 1";
	}

	override vector Expansion_GetTowDirection()
	{
		return -GetDirection();
	}

	override float Expansion_GetTowLength()
	{
		return 0.4;
	}

	override vector Expansion_GetTowPosition()
	{
		return vector.Zero;
	}
}

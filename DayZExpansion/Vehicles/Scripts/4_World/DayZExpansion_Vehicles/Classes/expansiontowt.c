class ExpansionTowT<Class T>: ExpansionTow
{
	T m_Entity;

	void ExpansionTowT(EntityAI entity, int numberTowConnections)
	{
		Class.CastTo(m_Entity, entity);
	}

	override EntityAI GetEntity()
	{
		return m_Entity;
	}

	override void GetTowConnection(int index, out vector position, out vector size)
	{
		m_Entity.Expansion_GetTowConnection(index, position, size);
	}

	override vector GetTowDirection()
	{
		 return m_Entity.Expansion_GetTowDirection();
	}

	override float GetTowLength()
	{
		return m_Entity.Expansion_GetTowLength();
	}

	override vector GetTowPosition()
	{
		return m_Entity.Expansion_GetTowPosition();
	}
}

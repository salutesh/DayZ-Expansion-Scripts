/**
 * ExpansionActionConnectTow.c
 *
 * DayZ Expansion Mod
 * www.dayzexpansion.com
 * © 2022 DayZ Expansion Mod Team
 *
 * This work is licensed under the Creative Commons Attribution-NonCommercial-NoDerivatives 4.0 International License. 
 * To view a copy of this license, visit http://creativecommons.org/licenses/by-nc-nd/4.0/.
 *
*/

class ExpansionActionConnectTowReciveData : ActionReciveData
{
	Object m_ToTow;
	int m_Index;
}

class ExpansionActionConnectTowData : ActionData
{
	Object m_ToTow;
	int m_Index;
};

class ExpansionActionConnectTow : ActionInteractBase
{
	bool m_IsWinch;
	string m_Expansion_TargetDisplayName;

	void ExpansionActionConnectTow()
	{
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_OPENDOORFW;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_ALL;
		m_HUDCursorIcon = CursorIcons.OpenDoors;
	}

	override ActionData CreateActionData()
	{
		ExpansionActionConnectTowData action_data = new ExpansionActionConnectTowData;
		return action_data;
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINone;
		m_ConditionTarget = new CCTNone;
	}

	override string GetText()
	{
		string stringId;

		if (m_IsWinch)
			stringId = "#STR_EXPANSION_CONNECT_WINCH";
		else
			stringId = "#STR_EXPANSION_CONNECT_TOW";

		string text = Widget.TranslateString(stringId);

		text.Replace("%1", m_Expansion_TargetDisplayName);

		return text;
	}

	override void WriteToContext(ParamsWriteContext ctx, ActionData action_data)
	{
		super.WriteToContext(ctx, action_data);

		ExpansionActionConnectTowData poActionData;
		poActionData = ExpansionActionConnectTowData.Cast(action_data);

		ctx.Write(poActionData.m_ToTow);
	}

	override bool ReadFromContext(ParamsReadContext ctx, out ActionReciveData action_recive_data)
	{
		if (!action_recive_data)
		{
			action_recive_data = new ExpansionActionConnectTowReciveData;
		}

		super.ReadFromContext(ctx, action_recive_data);

		ExpansionActionConnectTowReciveData action_data_po = ExpansionActionConnectTowReciveData.Cast(action_recive_data);

		if (!ctx.Read(action_data_po.m_ToTow))
			return false;

		return true;
	}

	override void HandleReciveData(ActionReciveData action_recive_data, ActionData action_data)
	{
		super.HandleReciveData(action_recive_data, action_data);

		ExpansionActionConnectTowReciveData recive_data_po = ExpansionActionConnectTowReciveData.Cast(action_recive_data);
		ExpansionActionConnectTowData action_data_po = ExpansionActionConnectTowData.Cast(action_data);

		action_data_po.m_ToTow = recive_data_po.m_ToTow;
	}

	override bool SetupAction(PlayerBase player, ActionTarget target, ItemBase item, out ActionData action_data, Param extra_data = NULL)
	{
		if (super.SetupAction(player, target, item, action_data, extra_data))
		{
			ExpansionActionConnectTowData action_data_b = ExpansionActionConnectTowData.Cast(action_data);
			return GetObjectToTow(player, action_data_b.m_ToTow, action_data_b.m_Index);
		}

		return false;
	}

	[Obsolete("Use GetObjectToTow")]
	bool GetCarToTow(PlayerBase player, out Object out_car, out int out_index);

	bool GetObjectToTow(PlayerBase player, out Object toTow, out int out_index)
	{
		int i;
		Human crew;
		bool hasCrew;

		auto vehicle = ExpansionVehicle.Get(player);
		if (vehicle)
		{
			ExpansionTow tow;

			if (!ExpansionTow.Get(tow, vehicle.GetEntity()) || tow.IsTowing())
				return false;

			if (vehicle.CrewMemberIndex(player) == DayZPlayerConstants.VEHICLESEAT_DRIVER)
			{
				array<Object> excluded = new array<Object>;
				array<Object> collided = new array<Object>;
				excluded.Insert(vehicle.GetEntity());
				excluded.Insert(player);

				vector towPosition = tow.GetTowPositionWS();
				float towRadius = tow.GetTowLength();

				g_Game.IsBoxColliding(towPosition, tow.GetTowDirection(), "5 5 5", excluded, collided);
				
				//Shape.CreateSphere(0xFF00FF00, ShapeFlags.NOZBUFFER | ShapeFlags.TRANSP | ShapeFlags.ONCE, towPosition, towRadius);

				foreach (Object o : collided)
				{
					auto otherTow = ExpansionTow.Get(o);
					if (otherTow)
					{
						// while we technically could allow towing a vehicle itself towing another one
						// dayz will get more and more fucky so we limit it to only pairs
						if (!otherTow.IsTowing() && tow.CanConnectTow(otherTow) && !otherTow.GetTowedEntity())
						{
							m_IsWinch = vehicle.IsHelicopter();

							if (otherTow.GetOverlappingTowConnection(towPosition, towRadius, out_index))
							{
								toTow = o;
								return true;
							}
						}
					}
				}
			}
		}

		return false;
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		// only check on connection
		if (!GetExpansionSettings().GetVehicle(false).IsLoaded() || !GetExpansionSettings().GetVehicle().Towing)
			return false;

		if (!super.ActionCondition(player, target, item))
			return false;

	#ifndef SERVER
		if (CarDoor.Cast(target.GetObject()))
			return false;
	#endif

		Object toTow;
		int index;
		bool ret = GetObjectToTow(player, toTow, index);

	#ifndef SERVER
		if (ret)
			m_Expansion_TargetDisplayName = toTow.GetDisplayName();
	#endif

		return ret;
	}

	override void OnStartServer(ActionData action_data)
	{
		super.OnStartServer(action_data);

		ExpansionActionConnectTowData action_data_b = ExpansionActionConnectTowData.Cast(action_data);

		auto vehicle = ExpansionVehicle.Get(action_data_b.m_Player);
		if (vehicle)
		{
			ExpansionTow tow;
			if (vehicle.CrewMemberIndex(action_data_b.m_Player) == DayZPlayerConstants.VEHICLESEAT_DRIVER && ExpansionTow.Get(tow, vehicle.GetEntity()))
			{
				tow.CreateTow(action_data_b.m_ToTow, action_data_b.m_Index);

				if (g_Game.IsMultiplayer() && GetExpansionSettings().GetLog().VehicleTowing)
				{
					GetExpansionSettings().GetLog().PrintLog("[VehicleTowing] Player \"{1:name}\" (id={1:id} pos={1:position}) towed {2:type} (id={2:persistent_id} pos={2:position}) with {3:type} (id={3:persistent_id} pos={3:position})", action_data.m_Player, action_data_b.m_ToTow, vehicle.GetEntity());
				}
			}
		}
	}

	override bool CanBeUsedInVehicle()
	{
		return true;
	}
};

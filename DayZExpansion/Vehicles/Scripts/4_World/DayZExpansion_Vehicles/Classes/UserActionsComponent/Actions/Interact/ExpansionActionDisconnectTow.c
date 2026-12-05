/**
 * ExpansionActionDisconnectTow.c
 *
 * DayZ Expansion Mod
 * www.dayzexpansion.com
 * © 2022 DayZ Expansion Mod Team
 *
 * This work is licensed under the Creative Commons Attribution-NonCommercial-NoDerivatives 4.0 International License. 
 * To view a copy of this license, visit http://creativecommons.org/licenses/by-nc-nd/4.0/.
 *
*/

class ExpansionActionDisconnectTow : ActionInteractBase
{
	bool m_IsWinch;
	string m_Expansion_TargetDisplayName;

	void ExpansionActionDisconnectTow()
	{
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_OPENDOORFW;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_ALL;
		m_HUDCursorIcon = CursorIcons.OpenDoors;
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
			stringId = "#STR_EXPANSION_DISCONNECT_WINCH";
		else
			stringId = "#STR_EXPANSION_DISCONNECT_TOW";

		string text = Widget.TranslateString(stringId);

		text.Replace("%1", m_Expansion_TargetDisplayName);

		return text;
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
	#ifndef SERVER
		if (CarDoor.Cast(target.GetObject()))
			return false;
	#endif

		auto vehicle = ExpansionVehicle.Get(player);
		if (vehicle && vehicle.CrewMemberIndex(player) == DayZPlayerConstants.VEHICLESEAT_DRIVER)
		{
			m_IsWinch = vehicle.IsHelicopter();

			ExpansionTow tow;
			if (ExpansionTow.Get(tow, vehicle.GetEntity()))
			{
			#ifndef SERVER
				EntityAI towedEntity = tow.GetTowedEntity();
				if (towedEntity)
					m_Expansion_TargetDisplayName = towedEntity.GetDisplayName();
			#endif

				return tow.IsTowing();
			}
		}

		return false;
	}

	override void OnStartServer(ActionData action_data)
	{
		super.OnStartServer(action_data);

		auto vehicle = ExpansionVehicle.Get(action_data.m_Player);
		ExpansionTow tow;
		if (vehicle && vehicle.CrewMemberIndex(action_data.m_Player) == DayZPlayerConstants.VEHICLESEAT_DRIVER && ExpansionTow.Get(tow, vehicle.GetEntity()))
		{
			EntityAI towedEntity = tow.GetTowedEntity();

			tow.DestroyTow();

			if (GetExpansionSettings().GetLog().VehicleTowing)
			{
				if (!towedEntity)
					return;

				GetExpansionSettings().GetLog().PrintLog("[VehicleTowing] Player \"{1:name}\" (id={1:id} pos={1:position}) untowed {2:type} (id={2:persistent_id} pos={2:position}) with {3:type} (id={3:persistent_id} pos={3:position})", action_data.m_Player, towedEntity, vehicle.GetEntity());
			}
		}
	}

	override bool CanBeUsedInVehicle()
	{
		return true;
	}
};

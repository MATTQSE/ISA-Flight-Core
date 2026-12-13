//! Seats of an aircraft are taken and left directly: no door and no climbing animation is needed
modded class SCR_GetInUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		ISA_FC_AircraftComponent plane = ISA_FC_Plane(GetOwner());
		if (!plane)
			return super.CanBePerformedScript(user);

		BaseCompartmentSlot slot = GetCompartmentSlot();
		ChimeraCharacter character = ChimeraCharacter.Cast(user);
		if (!slot || !character || character.IsInVehicle() || plane.GetState().m_bCrashed)
			return false;
		if (slot.GetOccupant())
		{
			SetCannotPerformReason("#AR-UserAction_SeatOccupied");
			return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!ISA_FC_Plane(pOwnerEntity))
		{
			super.PerformAction(pOwnerEntity, pUserEntity);
			return;
		}
		ChimeraCharacter character = ChimeraCharacter.Cast(pUserEntity);
		BaseCompartmentSlot slot = GetCompartmentSlot();
		if (!character || !slot)
			return;
		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (access)
			access.GetInVehicle(pOwnerEntity, slot, true, -1, ECloseDoorAfterActions.INVALID, false);
	}

	//------------------------------------------------------------------------------------------------
	protected ISA_FC_AircraftComponent ISA_FC_Plane(IEntity entity)
	{
		if (!entity)
			return null;
		return ISA_FC_AircraftComponent.Cast(entity.FindComponent(ISA_FC_AircraftComponent));
	}
}

modded class SCR_GetOutAction
{
	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity || !pOwnerEntity.FindComponent(ISA_FC_AircraftComponent))
		{
			super.PerformAction(pOwnerEntity, pUserEntity);
			return;
		}
		ChimeraCharacter character = ChimeraCharacter.Cast(pUserEntity);
		if (!character)
			return;
		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (access)
			access.GetOutVehicle(EGetOutType.TELEPORT, -1, ECloseDoorAfterActions.INVALID, false);
	}
}

//! The game's key for leaving a seat is also the speed brake: they are dead while the engine runs or the
//! aircraft moves. Engine off and standing, they work as always.
modded class SCR_CharacterControllerComponent
{
	override bool CanGetOutVehicleScript()
	{
		if (ISA_FC_Busy())
			return false;
		return super.CanGetOutVehicleScript();
	}

	override bool CanJumpOutVehicleScript()
	{
		if (ISA_FC_Busy())
			return false;
		return super.CanJumpOutVehicleScript();
	}

	//------------------------------------------------------------------------------------------------
	protected bool ISA_FC_Busy()
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(GetOwner());
		if (!character)
			return false;
		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (!access)
			return false;
		BaseCompartmentSlot slot = access.GetCompartment();
		if (!slot || !slot.GetOwner())
			return false;
		ISA_FC_AircraftComponent plane = ISA_FC_AircraftComponent.Cast(slot.GetOwner().FindComponent(ISA_FC_AircraftComponent));
		if (!plane || plane.GetState().m_bCrashed)
			return false;
		ISA_FC_State state = plane.GetState();
		return state.m_fRpm > 0.3 || state.m_vVelocity.Length() > 3;
	}
}

//! The pad of a gamepad is the pilot's target switch and cursor: in the seat of an aircraft the game's inventory
//! and quick slots do not answer to it. Pocket gear answers to no device there, B being the wheel brake. The map
//! stays.
class ISA_FC_GamepadSeat
{
	static bool Flying()
	{
		InputManager input = GetGame().GetInputManager();
		return input && !input.IsUsingMouseAndKeyboard() && Seated();
	}

	static bool Seated()
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!character)
			return false;
		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (!access)
			return false;
		BaseCompartmentSlot slot = access.GetCompartment();
		return slot && slot.GetOwner() && slot.GetOwner().FindComponent(ISA_FC_AircraftComponent);
	}
}

modded class SCR_PlayerController
{
	override void ActionOpenInventory()
	{
		if (!ISA_FC_GamepadSeat.Flying())
			super.ActionOpenInventory();
	}
}

modded class SCR_GadgetManagerComponent
{
	override protected void OnGadgetInput(float value, EActionTrigger reason)
	{
		if (ISA_FC_GamepadSeat.Seated() && GetGadgetInputAction() != EGadgetType.MAP)
			return;
		super.OnGadgetInput(value, reason);
	}
}

modded class SCR_WeaponSwitchingBaseUI
{
	override protected void Action_QuickSlotsRadial(float value = 0.0, EActionTrigger reason = 0)
	{
		if (!ISA_FC_GamepadSeat.Flying())
			super.Action_QuickSlotsRadial(value, reason);
	}

	override protected void Action_QuickSlotsBar(float value = 0.0, EActionTrigger reason = 0)
	{
		if (!ISA_FC_GamepadSeat.Flying())
			super.Action_QuickSlotsBar(value, reason);
	}
}

//! The name tag over an occupied vehicle looks up the vehicle's bones without asking whether it has any. The
//! aircraft are plain models, so for those the same set up is done without the bones (a vehicle's tag is placed
//! from its bounds and never uses them).
modded class SCR_VehicleTagData
{
	override protected void InitData(SCR_NameTagConfig config)
	{
		if (!m_Entity || m_Entity.GetAnimation())
		{
			super.InitData(config);
			return;
		}

		if (m_NTDisplay)
		{
			SCR_NameTagRulesetBase ruleset = config.m_aVisibilityRuleset;
			m_fDeadEntitiesCleanup = ruleset.m_fDeadEntitiesCleanup;
			if (ruleset.m_fTagFadeTime == 0)
				m_fTagFadeSpeed = 0;
			else
				m_fTagFadeSpeed = 1 / ruleset.m_fTagFadeTime;
		}
		UpdateEntityType();
		GetName(m_sName, m_aNameParams);
	}
}

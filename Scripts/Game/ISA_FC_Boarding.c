//! An aircraft uses direct boarding, except after a crash.
modded class ISA_VC_SeatRules
{
	override bool Direct(IEntity vehicle)
	{
		return (vehicle && vehicle.FindComponent(ISA_FC_AircraftComponent)) || super.Direct(vehicle);
	}

	override bool CanEnter(IEntity vehicle)
	{
		if (vehicle)
		{
			ISA_FC_AircraftComponent plane = ISA_FC_AircraftComponent.Cast(vehicle.FindComponent(ISA_FC_AircraftComponent));
			if (plane && (!plane.GetState() || plane.GetState().m_bCrashed))
				return false;
		}
		return super.CanEnter(vehicle);
	}
}

//! Require a fresh press at rest so braking to a stop cannot start an exit.
class ISA_FC_SeatInput
{
	protected IEntity m_User;
	protected float m_fDown = -1;
	protected bool m_bReady;
	bool m_bLeaving;

	static bool InMotion(ISA_FC_State state)
	{
		return state && !state.m_bCrashed && (!state.m_bOnGround || state.m_vVelocity.LengthSq() > 0.09);
	}

	void Update(IEntity owner, IEntity user, ISA_FC_State state)
	{
		MenuManager menus = GetGame().GetMenuManager();
		if (m_User != user || InMotion(state) || !state || state.m_bCrashed || SCR_EditorManagerEntity.IsOpenedInstance()
			|| (menus && (menus.IsAnyDialogOpen() || (menus.IsAnyMenuOpen() && !ISA_FC_CockpitMenu.CursorOut()))))
		{
			m_User = user;
			m_bReady = false;
			m_fDown = -1;
			return;
		}

		InputManager input = GetGame().GetInputManager();
		input.ActivateContext("ISA_FC_LeaveContext");
		if (!input.IsActionActive("ISA_FC_Leave"))
			return;
		if (input.GetActionValue("ISA_FC_Leave") < 0.5)
		{
			m_bReady = true;
			m_fDown = -1;
			return;
		}
		if (!m_bReady)
			return;
		float now = ISA_FC_Sensor.Now();
		if (m_fDown < 0)
			m_fDown = now;
		if (now - m_fDown < 1)
			return;
		m_bReady = false;
		m_fDown = -1;
		ISA_FC_CockpitMenu.Shut();
		m_bLeaving = true;
		ISA_VC_Crew.Leave(owner, user, -1, false);
		m_bLeaving = false;
	}
}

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
		if (!plane || !plane.GetState() || plane.GetState().m_bCrashed)
			return false;
		if (ISA_FC_SeatInput.InMotion(plane.GetState()))
			return true;
		return ISA_VC_Crew.IsLocal(character) && !plane.ConfirmedExit();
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

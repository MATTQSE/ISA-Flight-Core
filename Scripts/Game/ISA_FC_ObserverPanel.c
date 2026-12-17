//! Local display input only. A passenger never registers flight actions or uses the pilot's switch array.
class ISA_FC_ObserverPanel
{
	protected ref ISA_FC_Switches m_Keys;
	protected ref ISA_FC_PanelBindings m_PanelBindings;
	protected ref ISA_FC_DisplayStation m_Station;
	protected ISA_FC_AircraftComponent m_Plane;
	protected Widget m_wRoot;
	protected int m_iHover = -1;
	protected float m_fLastWheel;
	protected bool m_bInside;

	void ISA_FC_ObserverPanel(ISA_FC_AircraftComponent plane, ISA_FC_DisplayStation station)
	{
		m_Plane = plane;
		m_Station = station;
		ISA_FC_CockpitData layout = plane.GetData().m_Cockpit;
		ISA_FC_CockpitData panel = new ISA_FC_CockpitData();
		panel.m_aSwitches = layout.m_aObserverSwitches;
		panel.m_vPanelLight = layout.m_vObserverPanelLight;
		panel.m_sToggle = layout.m_sToggle;
		panel.m_sKnob = layout.m_sKnob;
		panel.m_sGuard = layout.m_sGuard;
		panel.m_sHandle = layout.m_sHandle;
		int flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wRoot = GetGame().GetWorkspace().CreateWidget(WidgetType.FrameWidgetTypeID, flags, Color.FromInt(0xFFFFFFFF), 100);
		FrameSlot.SetAnchorMin(m_wRoot, 0, 0);
		FrameSlot.SetAnchorMax(m_wRoot, 1, 1);
		FrameSlot.SetOffsets(m_wRoot, 0, 0, 0, 0);
		array<int> local = {};
		m_Keys = new ISA_FC_Switches(plane, panel, m_wRoot, local);
		m_PanelBindings = new ISA_FC_PanelBindings(panel, true);
		m_Station.Restore(panel.m_aSwitches, local);
		InputManager input = GetGame().GetInputManager();
		input.AddActionListener("ISA_FC_Cursor", EActionTrigger.DOWN, Cursor);
		input.AddActionListener("ISA_FC_Click", EActionTrigger.DOWN, Click);
	}

	protected bool Available()
	{
		MenuManager menus = GetGame().GetMenuManager();
		if (menus && (menus.IsAnyDialogOpen() || (menus.IsAnyMenuOpen() && !ISA_FC_CockpitMenu.CursorOut())))
			return false;
		return m_bInside && !SCR_EditorManagerEntity.IsOpenedInstance() && m_Plane.RearView(SCR_PlayerController.GetLocalControlledEntity());
	}

	protected void Cursor()
	{
		if (Available())
			ISA_FC_CockpitMenu.Toggle();
	}

	protected void Click()
	{
		if (!Available())
			return;
		if (ISA_FC_CockpitMenu.CursorOut())
		{
			int x, y;
			WidgetManager.GetMousePos(x, y);
			m_iHover = m_Keys.PickDrawn(x, y);
		}
		if (m_iHover >= 0)
			Press(m_Keys.ClickStep(m_iHover));
	}

	protected void Press(int way)
	{
		PressAt(m_iHover, way);
	}

	protected void PressAt(int index, int way)
	{
		int value = m_Keys.Work(index, way);
		if (value < 0) return;
		m_Station.Worked(m_Keys.Id(index), value, ISA_FC_Sensor.Now());
		m_Station.Follow(m_Keys);
		ISA_FC_Audio audio = m_Plane.GetAudio();
		if (audio)
		{
			if (m_Keys.Knob(index)) audio.Play("knob");
			else audio.Play("click");
		}
	}

	void Suspend()
	{
		m_bInside = false;
		m_Keys.SeatLighting(false, vector.Zero);
		m_iHover = -1;
		m_wRoot.SetVisible(false);
	}

	// A hidden local station still sees power losses and waypoint crossings, but never consumes input.
	void UpdateSystems(ISA_FC_State state)
	{
		bool main = !state.m_bPanelOff && state.m_fRpm > 0.55;
		if (state.m_Twin) main = state.m_Twin.MainPower();
		if (state.m_Twin && !m_Plane.GetData().m_Combat && m_Station.Screen(2))
			m_Station.DisplaySupply(m_Keys, main);
		m_Station.UpdatePower(main, state, null);
		m_Station.UpdateNavigation(state, main);
		if (!m_Plane.GetData().m_Cockpit.m_sLampSheet.IsEmpty())
		{
			if (m_Keys) m_Station.m_Annunciators.m_bTest = m_Keys.State("FC_LAMP_TEST", 0) != 0;
			m_Station.m_Annunciators.Update(state, m_Station, m_Station.m_bBus);
		}
	}

	void Update(bool inside, float dt)
	{
		m_bInside = inside;
		ISA_FC_State state = m_Plane.GetState();
		bool power = !state.m_bPanelOff;
		if (state.m_Twin) power = state.m_Twin.BatteryPower();
		m_Keys.SeatLighting(power, m_Plane.GetData().m_Cockpit.m_vObserverEye);
		m_iHover = -1;
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		bool active = camera && Available();
		m_wRoot.SetVisible(active);
		if (!active)
		{
			ISA_FC_CockpitMenu.Shut();
			return;
		}
		InputManager input = GetGame().GetInputManager();
		input.ActivateContext("ISA_FC_ObserverContext");
		if (state.m_Twin && !m_Plane.GetData().m_Combat && m_Station.Screen(2))
			m_Station.TwinKeys(input, m_Keys, m_Plane, dt);
		float bindingTime = ISA_FC_Sensor.Now();
		foreach (ISA_FC_PanelBinding binding : m_PanelBindings.m_aEntries)
		{
			if (binding.Step(input.GetActionValue(binding.m_sAction) > 0.5, bindingTime))
			{
				binding.LinkedLights(m_Keys);
				PressAt(binding.m_iIndex, binding.m_iWay);
			}
		}
		bool cursor = ISA_FC_CockpitMenu.CursorOut();
		float x = GetGame().GetWorkspace().GetWidth() * 0.5;
		float y = GetGame().GetWorkspace().GetHeight() * 0.5;
		if (cursor)
		{
			int mouseX, mouseY;
			WidgetManager.GetMousePos(mouseX, mouseY);
			x = mouseX;
			y = mouseY;
		}
		bool own = ISA_FC_PilotController.s_EyeIn == m_Plane.GetOwner() && ISA_FC_PilotController.s_bLook
			&& ISA_FC_Sensor.Now() - ISA_FC_PilotController.s_fEyeTold < 0.25 && m_Plane.GetState().m_vVelocity.LengthSq() > 4;
		m_Keys.SetEye(own, ISA_FC_PilotController.s_vEyeThere, ISA_FC_PilotController.s_vLookRight,
			ISA_FC_PilotController.s_vLookUp, ISA_FC_PilotController.s_vLookAhead);
		m_iHover = m_Keys.Pick(camera, x, y);
		m_Keys.Draw(m_iHover, !cursor, x, y);
		if (!cursor && m_iHover < 0)
			return;
		input.ActivateContext("ISA_FC_CursorContext");
		float delta = input.GetActionValue("ISA_FC_Wheel");
		if (input.GetActionValue("ISA_FC_HeadMove") > 0.5 || delta == 0 || m_iHover < 0 || !m_Keys.Turns(m_iHover) || ISA_FC_Sensor.Now() - m_fLastWheel < 0.03)
			return;
		m_fLastWheel = ISA_FC_Sensor.Now();
		if (delta > 0) Press(1);
		else Press(-1);
	}

	void Delete()
	{
		InputManager input = GetGame().GetInputManager();
		if (input)
		{
			input.RemoveActionListener("ISA_FC_Cursor", EActionTrigger.DOWN, Cursor);
			input.RemoveActionListener("ISA_FC_Click", EActionTrigger.DOWN, Click);
		}
		if (m_bInside) ISA_FC_CockpitMenu.Shut();
		m_Keys.Delete();
		m_wRoot.RemoveFromHierarchy();
	}
}

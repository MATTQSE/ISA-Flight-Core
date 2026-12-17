//! An aircraft's place and attitude at one frame
class ISA_FC_Pose
{
	vector m_aMat[4];
}

//! Local player in the pilot seat: keys and gamepad into the inputs of the aircraft.
//! The instruments are on the cockpit's screens where there are such, else on the player's screen.
class ISA_FC_PilotController
{
	static bool s_bSlewing;                         // the mouse moves the radar cursor, not the head
	protected static const string CONTEXT = "ISA_FC_FlightContext";
	protected ISA_FC_AircraftComponent m_Plane;
	protected Widget m_wRoot;
	protected bool m_bPanels; // Insert toggles the optional screen overlay
	protected ref ISA_FC_Cockpit m_Cockpit;
	protected ref ISA_FC_Switches m_Switches;
	protected ref ISA_FC_PanelBindings m_PanelBindings;
	protected ISA_FC_Avionics m_Avionics;
	protected float m_fJettisonAt = -1;    // [s] when the held button lets go
	protected string m_sHeld;                       // the switch the button is held on
	protected float m_fHeldSince;
	protected bool m_bHeldDone;                     // what a long press does has been done
	protected ref ISA_FC_Warnings m_Warnings;
	protected float m_fRadarTell;
	protected bool m_bFlapSwitch;
	protected bool m_bSeatKey;
	protected int m_iHover = -1;      // switch under the pointer
	protected float m_fWheelAt;       // when the wheel last moved a switch
	protected float m_fUpFrom = -1;   // where the throttle was when the held key to push it went down; -1 not held,
	protected float m_fDownFrom = -1; // CUTOFF_PRESS the press that took it over the stop to idle
	protected static const float CUTOFF_PRESS = -0.5;
	protected vector m_vEyeError;     // [m] where the camera was found, less the eye told, while standing still
	protected float m_fEyeLogAt;
	protected bool m_bCmsAft;
	protected bool m_bCmsRight;
	protected bool m_bCutoffKey;      // the IDLE / CUTOFF key held
	// HOTAS axes: the throttle lever takes over once it moves; axes giving -1..1 are found by going below zero
	protected float m_fLeverWas;
	protected bool m_bLever;
	protected bool m_bLeverSigned;
	protected bool m_bBrakeSigned;
	protected bool m_bLeftBrakeSigned;
	protected bool m_bRightBrakeSigned;
	protected float m_fLeftWas, m_fRightWas;
	protected bool m_bLeftSigned, m_bRightSigned;
	protected int m_iLeftPress, m_iRightPress;

	// told by the first person camera: which aircraft it sits in and where its eye is there
	static IEntity s_EyeIn;
	static vector s_vEyeThere;
	static float s_fEyeTold = -1000;
	static bool s_bLook;              // with the way it looks, as the aircraft's across, up and ahead
	static vector s_vLookRight;
	static vector s_vLookUp;
	static vector s_vLookAhead;
	protected ref array<IEntity> m_aHidden = {};   // what of the own body is not shown
	protected float m_fSeated;                      // [s] since sitting down, for one line in the log
	protected bool m_bTrigger;
	protected ref ISA_FC_Hud m_Hud;
	protected float m_fRollLog;
	protected ref ISA_FC_Mfd m_Mfd;
	protected ref ISA_FC_FireControl m_Weapons;     // null in an unarmed aircraft
	protected bool m_bDecoyDown;
	protected bool m_bTargetStep;
	protected bool m_bPadMod;         // gamepad: triangle held, the buttons are the second set
	protected int m_iPadDown;         // which of them were down, a bit each

	protected float m_fPitchKey;
	protected float m_fRollKey;
	protected float m_fYawKey;

	//------------------------------------------------------------------------------------------------
	void ISA_FC_PilotController(ISA_FC_AircraftComponent plane)
	{
		m_Plane = plane;
	}

	//------------------------------------------------------------------------------------------------
	void Activate()
	{
		InputManager input = GetGame().GetInputManager();
		input.AddActionListener("ISA_FC_Engine", EActionTrigger.DOWN, OnEngine);
		input.AddActionListener("ISA_FC_Gear", EActionTrigger.DOWN, OnGear);
		input.AddActionListener("ISA_FC_Flaps", EActionTrigger.DOWN, OnFlaps);
		input.AddActionListener("ISA_FC_Airbrake", EActionTrigger.DOWN, OnAirbrake);
		input.AddActionListener("ISA_FC_ParkingBrake", EActionTrigger.DOWN, OnParkingBrake);
		input.AddActionListener("ISA_FC_Canopy", EActionTrigger.DOWN, OnCanopy);
		input.AddActionListener("ISA_FC_Probe", EActionTrigger.DOWN, OnProbe);
		input.AddActionListener("ISA_FC_Hud", EActionTrigger.DOWN, OnHud);
		input.AddActionListener("ISA_FC_Cursor", EActionTrigger.DOWN, OnCursor);
		input.AddActionListener("ISA_FC_Click", EActionTrigger.DOWN, OnClick);

		// diagnosis: false here means the input config of this mod was not merged
		array<string> keys = {};
		array<BaseContainer> filters = {};
		bool bound = input.GetActionKeybinding("ISA_FC_Engine", keys, filters);
		PrintFormat("[ISA_FC] flying %1, keys bound=%2", m_Plane.GetData().m_sName, bound);

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		int flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wRoot = workspace.CreateWidget(WidgetType.FrameWidgetTypeID, flags, Color.FromInt(0xFFFFFFFF), 100);
		FrameSlot.SetAnchorMin(m_wRoot, 0, 0);
		FrameSlot.SetAnchorMax(m_wRoot, 1, 1);
		FrameSlot.SetOffsets(m_wRoot, 0, 0, 0, 0);

		m_Avionics = m_Plane.GetAvionics();
		m_Mfd = new ISA_FC_Mfd(m_wRoot, m_Plane.GetOwner().GetOrigin());
		m_Mfd.SetAvionics(m_Avionics);
		if (m_Plane.GetData().m_Cockpit)
		{
			m_Cockpit = new ISA_FC_Cockpit(m_Plane.GetOwner(), m_Plane.GetData().m_Cockpit, m_Plane.GetOwner().GetOrigin());
			if (!m_Cockpit.IsValid())
				m_Cockpit = null;
			else
			{
				m_Cockpit.SetAvionics(m_Avionics);
				m_Mfd.SetTwin(m_Cockpit.GetMfd());
			}
		}
		m_bPanels = !m_Cockpit;
		m_Mfd.SetVisible(m_bPanels);
		if (m_Plane.GetData().m_Combat && m_Plane.GetLoadout())
		{
			m_Weapons = new ISA_FC_FireControl(m_Plane);
			input.AddActionListener("ISA_FC_MasterAA", EActionTrigger.DOWN, OnMasterAA);
			input.AddActionListener("ISA_FC_MasterAG", EActionTrigger.DOWN, OnMasterAG);
			input.AddActionListener("ISA_FC_Dogfight", EActionTrigger.DOWN, OnDogfight);
			input.AddActionListener("ISA_FC_MissileOverride", EActionTrigger.DOWN, OnMissileOverride);
			input.AddActionListener("ISA_FC_MasterArm", EActionTrigger.DOWN, OnMasterArm);
			input.AddActionListener("ISA_FC_WeaponStep", EActionTrigger.DOWN, OnWeaponStep);
			input.AddActionListener("ISA_FC_SubMode", EActionTrigger.DOWN, OnSubMode);
			input.AddActionListener("ISA_FC_Designate", EActionTrigger.DOWN, OnDesignate);
			input.AddActionListener("ISA_FC_Reject", EActionTrigger.DOWN, OnReject);
			input.AddActionListener("ISA_FC_RadarMode", EActionTrigger.DOWN, OnRadarMode);
			input.AddActionListener("ISA_FC_Azimuth", EActionTrigger.DOWN, OnAzimuth);
			input.AddActionListener("ISA_FC_Bars", EActionTrigger.DOWN, OnBars);
			input.AddActionListener("ISA_FC_Lase", EActionTrigger.DOWN, OnLase);
			input.AddActionListener("ISA_FC_Soi", EActionTrigger.DOWN, OnSoi);
			input.AddActionListener("ISA_FC_Snowplow", EActionTrigger.DOWN, OnSnowplow);
			input.AddActionListener("ISA_FC_PodStandby", EActionTrigger.DOWN, OnPodStandby);
		}
		input.AddActionListener("ISA_FC_Rearm", EActionTrigger.DOWN, OnRearm);
		ISA_FC_CockpitData cockpit = m_Plane.GetData().m_Cockpit;
		if (m_Plane.GetData().m_Hud.m_bShow)
		{
			m_Hud = new ISA_FC_Hud(m_Plane.GetData().m_Hud, m_Plane.GetData().m_Combat, m_wRoot);
			if (cockpit && cockpit.m_bStrokeDisplays)
				m_Hud.UseStrokeDisplay();
		}
		if (cockpit && cockpit.m_aSwitches && !cockpit.m_aSwitches.IsEmpty())
		{
			m_Switches = new ISA_FC_Switches(m_Plane, cockpit, m_wRoot);
			m_PanelBindings = new ISA_FC_PanelBindings(cockpit, false);
			if (m_Plane.GetState().m_Twin)
				m_Plane.GetState().m_Twin.Follow(m_Switches);
			if (m_Cockpit && m_Cockpit.GetMfd().Station())
				m_Cockpit.GetMfd().Station().Restore(cockpit.m_aSwitches, m_Plane.SwitchStates());
			m_bFlapSwitch = m_Switches.Find("FC_FLAPS") >= 0;
			if (m_Switches.Find("DED_BRT") >= 0)
				m_Avionics.m_bStandbyCaged = m_Switches.State("DED_BRT", 0) > 0;
			if (cockpit.m_aInstruments && !cockpit.m_aInstruments.IsEmpty())
			{
				m_Avionics.m_iBaro = 2500 + m_Switches.State("FC_QNH", 300 + m_Switches.State("FC_BARO", 192));
				m_Avionics.m_bStandbyCaged = m_Switches.State("FC_STBY_CAGE", 0) > 0;
				m_Avionics.m_iStandbyTrim = m_Switches.State("FC_STBY_TRIM", 20) - 20;
			}
			// what the weapons do not remember is read off the switches
			if (m_Weapons)
			{
				m_Weapons.m_bArm = m_Switches.State("MASTER_ARM", 1) == 2;
				m_Weapons.m_bSimulate = m_Switches.State("MASTER_ARM", 1) == 0;
				m_Weapons.m_bLaserArm = m_Switches.State("LASER", 0) == 1;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	void Deactivate()
	{
		ISA_FC_Lights lamps = m_Plane.GetLights();
		if (lamps)
			lamps.Cockpit(m_Plane.GetOwner(), 0, 0, 0);
		if (m_Warnings)
			m_Warnings.Delete();
		m_Warnings = null;
		InputManager input = GetGame().GetInputManager();
		if (input)
		{
			input.RemoveActionListener("ISA_FC_Engine", EActionTrigger.DOWN, OnEngine);
			input.RemoveActionListener("ISA_FC_Gear", EActionTrigger.DOWN, OnGear);
			input.RemoveActionListener("ISA_FC_Flaps", EActionTrigger.DOWN, OnFlaps);
			input.RemoveActionListener("ISA_FC_Airbrake", EActionTrigger.DOWN, OnAirbrake);
			input.RemoveActionListener("ISA_FC_ParkingBrake", EActionTrigger.DOWN, OnParkingBrake);
			input.RemoveActionListener("ISA_FC_Canopy", EActionTrigger.DOWN, OnCanopy);
			input.RemoveActionListener("ISA_FC_Probe", EActionTrigger.DOWN, OnProbe);
			input.RemoveActionListener("ISA_FC_Hud", EActionTrigger.DOWN, OnHud);
			input.RemoveActionListener("ISA_FC_Cursor", EActionTrigger.DOWN, OnCursor);
			input.RemoveActionListener("ISA_FC_Click", EActionTrigger.DOWN, OnClick);
			input.RemoveActionListener("ISA_FC_MasterAA", EActionTrigger.DOWN, OnMasterAA);
			input.RemoveActionListener("ISA_FC_MasterAG", EActionTrigger.DOWN, OnMasterAG);
			input.RemoveActionListener("ISA_FC_Dogfight", EActionTrigger.DOWN, OnDogfight);
			input.RemoveActionListener("ISA_FC_MissileOverride", EActionTrigger.DOWN, OnMissileOverride);
			input.RemoveActionListener("ISA_FC_MasterArm", EActionTrigger.DOWN, OnMasterArm);
			input.RemoveActionListener("ISA_FC_WeaponStep", EActionTrigger.DOWN, OnWeaponStep);
			input.RemoveActionListener("ISA_FC_SubMode", EActionTrigger.DOWN, OnSubMode);
			input.RemoveActionListener("ISA_FC_Designate", EActionTrigger.DOWN, OnDesignate);
			input.RemoveActionListener("ISA_FC_Reject", EActionTrigger.DOWN, OnReject);
			input.RemoveActionListener("ISA_FC_RadarMode", EActionTrigger.DOWN, OnRadarMode);
			input.RemoveActionListener("ISA_FC_Azimuth", EActionTrigger.DOWN, OnAzimuth);
			input.RemoveActionListener("ISA_FC_Bars", EActionTrigger.DOWN, OnBars);
			input.RemoveActionListener("ISA_FC_Lase", EActionTrigger.DOWN, OnLase);
			input.RemoveActionListener("ISA_FC_Soi", EActionTrigger.DOWN, OnSoi);
			input.RemoveActionListener("ISA_FC_Snowplow", EActionTrigger.DOWN, OnSnowplow);
			input.RemoveActionListener("ISA_FC_PodStandby", EActionTrigger.DOWN, OnPodStandby);
			input.RemoveActionListener("ISA_FC_Rearm", EActionTrigger.DOWN, OnRearm);
		}
		ShowBody();
		s_bSlewing = false;
		m_sHeld = "";
		ISA_FC_CockpitMenu.Shut();
		if (m_Switches)
			m_Switches.Delete();
		m_Switches = null;
		m_PanelBindings = null;
		if (m_wRoot)
			m_wRoot.RemoveFromHierarchy();
		m_wRoot = null;
		if (m_Cockpit)
			m_Cockpit.Delete();
		m_Cockpit = null;
		m_Hud = null;
		m_Mfd = null;
		m_Weapons = null;
		// the stick is let go, the throttle and the switches stay
		m_Plane.GetInputs().Neutral();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while a menu or the Game Master has the keys
	//! The first person camera is in this aircraft. Asked of the camera and not of where it is: at speed the camera's
	//! place is a frame behind the aircraft's, metres off, and would seem to be outside it
	protected bool Eyes()
	{
		return s_EyeIn == m_Plane.GetOwner() && ISA_FC_Sensor.Now() - s_fEyeTold < 0.25;
	}

	ISA_FC_DisplayStation Station()
	{
		if (m_Cockpit && m_Cockpit.IsValid()) return m_Cockpit.GetMfd().Station();
		return null;
	}

	//! The camera is in this cockpit
	bool Seated()
	{
		if (Eyes())
			return true;
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		if (!camera)
			return false;
		ISA_FC_AircraftData data = m_Plane.GetData();
		if (m_Cockpit)
			return m_Cockpit.IsInside(camera.GetOrigin());
		return vector.Distance(camera.GetOrigin(), m_Plane.GetOwner().GetOrigin()) < data.m_Placeholder.m_fLength * 0.4;
	}

	//------------------------------------------------------------------------------------------------
	//! Warnings, and telling the server what the radar does
	protected void Helmet(float dt)
	{
		if (!m_Warnings && m_wRoot)
			m_Warnings = new ISA_FC_Warnings(m_Plane, m_wRoot);
		bool receiver = false;
		// the receiver wants the aircraft's power and its own switch
		if (m_Weapons)
			receiver = m_Avionics.m_bMain && (!m_Switches || m_Switches.State("RWR", 1) > 0);
		ISA_FC_Threats.s_bOn = receiver;
		if (m_Warnings)
			m_Warnings.Update(m_Weapons, m_Avionics, receiver, Seated(), dt);

		m_fRadarTell -= dt;
		if (!m_Weapons || m_fRadarTell > 0)
			return;
		// the jammer is heard of with the radar, even with the radar off
		m_fRadarTell = 0.5;
		bool on = !m_Weapons.m_bRadarOff && m_Plane.GetState().m_eEngine == ISA_FC_EEngineState.RUNNING
			&& !m_Plane.GetState().m_bOnGround;
		// a track while scanning does not set the other one's receiver off, a single target track does
		RplId held = RplId.Invalid();
		if (on && m_Weapons.m_Radar.IsAirMode() && m_Weapons.m_Radar.m_eMode != ISA_FC_ERadar.TWS)
			held = m_Weapons.m_Radar.m_Bug;
		m_Plane.RequestRadar(on, held, m_Avionics.m_iEcm);
	}

	protected bool Busy()
	{
		MenuManager menus = GetGame().GetMenuManager();
		// the cockpit's own cursor leaves the keys with the aircraft
		if (menus && (menus.IsAnyDialogOpen() || (menus.IsAnyMenuOpen() && !ISA_FC_CockpitMenu.CursorOut())))
			return true;
		return SCR_EditorManagerEntity.IsOpenedInstance();
	}

	//------------------------------------------------------------------------------------------------
	//! A lighting switch where it stands. An aircraft without a switch list has no ISA_FC_Switches:
	//! its panel reads as each switch's own default, the same as a switch its list does not have
	protected int LightSwitch(string id, int otherwise)
	{
		if (!m_Switches)
			return otherwise;
		return m_Switches.State(id, otherwise);
	}

	//------------------------------------------------------------------------------------------------
	//! The two lighting panels: the outside lamps need main power, the cockpit's the battery
	protected void Lighting()
	{
		int lights = 0;
		ISA_FC_Lights exterior = m_Plane.GetLights();
		int tailFlood = 0;
		if (m_Avionics.m_bMain)
		{
			// OFF, ALL, A-C, FORM, NORM
			int master = LightSwitch("MASTER3", 4);
			bool all = master == 1 || master == 4;
			int position = LightSwitch("FC_POSITION", -1);
			if (position >= 0 && LightSwitch("ANTI_COLL", 0) > 0) position = 6;
			bool tomcat = m_Switches && m_Switches.Find("FC_CRANK") >= 0;
			int flash = LightSwitch("FLASH", 0);
			int wing = LightSwitch("FC_WING_POS", 2);
			int tail = LightSwitch("FC_TAIL_POS", 2);
			if (all && position != 0 && (wing != 1 || tail != 1))
				lights |= ISA_FC_Lights.NAV;
			if (position == 7 || (position < 0 && flash == 1))
				lights |= ISA_FC_Lights.FLASH;
			tailFlood = LightSwitch("FC_TAIL_FLOOD", 0);
			if (exterior && (tomcat || position >= 0))
			{
				float navLevel = 1;
				float formLevel = LightSwitch("FORM", 0) / 14.0;
				if (position >= 0)
				{
					navLevel = position / 6.0;
					formLevel = LightSwitch("FORM", 0) / 6.0;
				}
				if (tomcat) exterior.SetPositionSwitches(wing, tail, formLevel);
				else exterior.SetLevels(navLevel, formLevel);
			}
			if ((all || master == 2) && LightSwitch("ANTI_COLL", 1) > 0)
				lights |= ISA_FC_Lights.BEACON;
			if ((all || master == 3) && LightSwitch("FORM", 1) > 0)
				lights |= ISA_FC_Lights.FORMATION;
			int land = LightSwitch("LIGHTS", 1);
			if (tomcat)
			{
				if (land > 0) lights |= ISA_FC_Lights.TAXI;
			}
			else if (land == 2)
				lights |= ISA_FC_Lights.LANDING;
			else if (land == 0)
				lights |= ISA_FC_Lights.TAXI;
		}
		if (exterior) exterior.SetTailFlood(tailFlood);
		m_Plane.SetLights(lights);

		float power = 0;
		if (m_Avionics.m_bBattery)
			power = 1;
		m_Avionics.m_fDedBright = LightSwitch("DED", 3) / 3.0;
		if (m_Avionics.m_F16)
		{
			m_Avionics.m_iLampBright = 2 * LightSwitch("MAL", 1);
			m_Avionics.m_iIndexerBright = LightSwitch("AOA", 2);
		}
		if (m_Switches)
			m_Switches.SeatLighting(m_Avionics.m_bBattery && !m_Plane.SoloRear(), m_Plane.GetData().m_Cockpit.m_vEye);
		ISA_FC_Lights lamps = m_Plane.GetLights();
		if (lamps)
			lamps.Cockpit(m_Plane.GetOwner(), power * LightSwitch("CONSOLES", 0) / 3.0,
				power * LightSwitch("INST_PNL", 0) / 3.0, power * LightSwitch("FLOOD", 0) / 3.0);
	}

	void SeatChanged()
	{
		m_iHover = -1;
		m_sHeld = "";
		m_vEyeError = vector.Zero;
		s_EyeIn = null;
		s_bSlewing = false;
		if (m_Cockpit) m_Cockpit.Show(false);
		if (m_wRoot) m_wRoot.SetVisible(false);
	}

	protected void SeatKey(InputManager input)
	{
		if (!m_Plane.CanViewRear())
		{
			m_bSeatKey = false;
			return;
		}
		input.ActivateContext("ISA_FC_SoloViewContext");
		bool down = input.GetActionTriggered("ISA_FC_SwitchSeat");
		if (down && !m_bSeatKey)
			m_Plane.SwitchSeat();
		m_bSeatKey = down;
	}

	void Update(float dt)
	{
		ISA_FC_Inputs inputs = m_Plane.GetInputs();
		Helmet(dt);
		Body(dt);
		ISA_FC_DisplayStation station;
		if (m_Cockpit) station = m_Cockpit.GetMfd().Station();
		if (station && m_Plane.GetState().m_Twin && !m_Weapons && station.Screen(2))
			station.DisplaySupply(m_Switches, m_Plane.GetState().m_Twin.MainPower());
		m_Avionics.Update(m_Plane, m_Switches, m_Weapons, dt);
		if (station)
		{
			if (m_Plane.SoloRear())
			{
				station.UpdatePower(m_Avionics.m_bMfdPower, m_Plane.GetState(), m_Avionics);
				if (m_Switches) FollowKeys();
			}
			station.UpdateNavigation(m_Plane.GetState(), m_Avionics.m_bMain);
			ISA_FC_State flight = m_Plane.GetState();
			if (flight.m_Twin && !m_Plane.GetData().m_Cockpit.m_sLampSheet.IsEmpty())
			{
				flight.m_Twin.m_bAutopilot = m_Avionics.m_bMain && m_Avionics.PitchAp(m_Switches) != 1;
				station.m_Annunciators.m_bTest = LightSwitch("FC_LAMP_TEST", 0) != 0;
				station.m_Annunciators.Update(flight, station, m_Avionics.m_bMfdPower);
			}
		}
		ISA_FC_Hud.s_bHelmet = m_Avionics.m_iHmcs > 0;
		ISA_FC_Hud.s_fHelmetBright = m_Avionics.m_iHmcs / 3.0;
		Lighting();
		bool busy = Busy();
		if (m_wRoot)
			m_wRoot.SetVisible(!busy && !m_Plane.SoloRear());
		if (busy)
		{
			if (!m_Plane.SoloRear())
				ISA_FC_CockpitMenu.Shut();
			m_fPitchKey = 0;
			m_fRollKey = 0;
			m_fYawKey = 0;
			inputs.Neutral();
			m_sHeld = "";
			s_bSlewing = false;
			m_Avionics.Autopilot(m_Switches, m_Plane.GetState(), inputs, m_Plane.GetData());
			if (m_Weapons)
				m_Weapons.Update(dt, false, false);
			return;
		}

		InputManager input = GetGame().GetInputManager();
		input.ActivateContext(CONTEXT);
		if (ISA_FC_SeatInput.InMotion(m_Plane.GetState()))
			input.ActivateContext("ISA_FC_AirbrakeContext");
		SeatKey(input);
		if (m_PanelBindings && !m_Plane.SoloRear())
		{
			if (m_Plane.GetState().m_Twin && !m_Weapons && m_Cockpit && station && station.Screen(2))
			{
				station.UpdatePower(m_Avionics.m_bMfdPower, m_Plane.GetState(), m_Avionics);
				ISA_FC_AeroData aero = m_Plane.GetData().m_Aero;
				if (aero.m_bVariableSweep)
				{
					input.ActivateContext("ISA_FC_WingContext");
					m_Plane.GetState().SelectSweep(aero, input.GetActionTriggered("ISA_FC_SweepMode"),
						input.GetActionValue("ISA_FC_SweepAft") - input.GetActionValue("ISA_FC_SweepForward"), dt);
				}
				station.TwinKeys(input, m_Switches, m_Plane, dt);
				if (input.GetActionTriggered("ISA_FC_ApAttitude")) SelectPitchHold(0);
				if (input.GetActionTriggered("ISA_FC_ApAltitude")) SelectPitchHold(2);
				if (input.GetActionTriggered("ISA_FC_ApHeading")) m_Switches.Follow("ROLL_AP", 2);
				if (input.GetActionTriggered("ISA_FC_ApBank")) m_Switches.Follow("ROLL_AP", 1);
				if (input.GetActionTriggered("ISA_FC_ApNavigation")) m_Switches.Follow("ROLL_AP", 0);
				if (input.GetActionTriggered("ISA_FC_MainPowerOn")) SetMainPower(2);
				if (input.GetActionTriggered("ISA_FC_MainPowerOff")) SetMainPower(0);
			}
			float bindingTime = ISA_FC_Sensor.Now();
			foreach (ISA_FC_PanelBinding binding : m_PanelBindings.m_aEntries)
			{
				if (binding.Step(input.GetActionValue(binding.m_sAction) > 0.5, bindingTime))
				{
					if (m_Switches.Id(binding.m_iIndex) == "FC_CRANK")
					{
						// Preserve the existing independent bound engine toggles.
						ISA_FC_State jet = m_Plane.GetState();
						if (!jet.m_Twin || Busy()) continue;
						if (binding.m_sAction == "ISA_FC_EngineLeft")
							jet.m_Twin.Worked(jet, "FC_ENGINE_L", jet.m_Twin.m_Left.m_eEngine == ISA_FC_EEngineState.OFF);
						else
							jet.m_Twin.Worked(jet, "FC_ENGINE_R", jet.m_Twin.m_Right.m_eEngine == ISA_FC_EEngineState.OFF);
						continue;
					}
					binding.LinkedLights(m_Switches);
					PressAt(binding.m_iIndex, binding.m_iWay);
				}
			}
		}
		// with Alt held the wheel zooms the view (ISA_FC_Camera): its context is taken here, early in the frame
		if (input.GetActionValue("ISA_FC_HeadMove") > 0.5)
			input.ActivateContext("ISA_FC_CursorContext");
		ISA_FC_ControlData control = m_Plane.GetData().m_Control;

		m_fPitchKey = Stick(m_fPitchKey, input.GetActionValue("ISA_FC_PitchUp") - input.GetActionValue("ISA_FC_PitchDown"), control, dt);
		m_fRollKey = Stick(m_fRollKey, input.GetActionValue("ISA_FC_RollRight") - input.GetActionValue("ISA_FC_RollLeft"), control, dt);
		m_fYawKey = Stick(m_fYawKey, input.GetActionValue("ISA_FC_YawRight") - input.GetActionValue("ISA_FC_YawLeft"), control, dt);

		inputs.m_fPitch = Math.Clamp(m_fPitchKey + StickCurve(input.GetActionValue("ISA_FC_PitchAxis"), control), -1, 1);
		inputs.m_fRoll = Math.Clamp(m_fRollKey + StickCurve(input.GetActionValue("ISA_FC_RollAxis"), control), -1, 1);
		inputs.m_fYaw = Math.Clamp(m_fYawKey + StickCurve(input.GetActionValue("ISA_FC_YawAxis"), control), -1, 1);
		// the flight control test and the autopilot fly through the same inputs as the hand
		m_Avionics.Springs(m_Switches, m_Plane.GetState(), inputs, dt);
		m_Avionics.Autopilot(m_Switches, m_Plane.GetState(), inputs, m_Plane.GetData());
		if (!m_Avionics.m_bPilotEngaged)
			m_Avionics.Trim(m_Switches, inputs);

		Throttle(input, inputs, control, dt);
		if (m_Avionics.m_F16)
			m_Avionics.m_F16.AfterInputs(m_Plane);
		float commonBrake = Math.Max(input.GetActionValue("ISA_FC_Brake"), Lever(input.GetActionValue("ISA_FC_BrakeAxis"), m_bBrakeSigned));
		float leftBrake = Math.Max(input.GetActionValue("ISA_FC_BrakeLeft"), Lever(input.GetActionValue("ISA_FC_BrakeLeftAxis"), m_bLeftBrakeSigned));
		float rightBrake = Math.Max(input.GetActionValue("ISA_FC_BrakeRight"), Lever(input.GetActionValue("ISA_FC_BrakeRightAxis"), m_bRightBrakeSigned));
		inputs.SetBrakes(Math.Max(commonBrake, leftBrake), Math.Max(commonBrake, rightBrake));
		TakeOffLog(input, inputs, dt);
		if (!m_Plane.SoloRear()) Clicks(input);
		bool padRight = Pad(input, inputs);

		if (!m_Weapons)
			return;
		float across = input.GetActionValue("ISA_FC_CursorRight") - input.GetActionValue("ISA_FC_CursorLeft");
		float away = input.GetActionValue("ISA_FC_CursorUp") - input.GetActionValue("ISA_FC_CursorDown");
		across = Math.Clamp(across + input.GetActionValue("ISA_FC_CursorAxisX"), -1, 1);
		away = Math.Clamp(away + input.GetActionValue("ISA_FC_CursorAxisY"), -1, 1);
		float knob = input.GetActionValue("ISA_FC_AntennaUp") - input.GetActionValue("ISA_FC_AntennaDown");
		if (m_bPadMod)
		{
			across = input.GetActionValue("ISA_FC_PadRight") - input.GetActionValue("ISA_FC_PadLeft");
			away = input.GetActionValue("ISA_FC_PadUp") - input.GetActionValue("ISA_FC_PadDown");
			knob = input.GetActionValue("ISA_FC_YawRight") - input.GetActionValue("ISA_FC_YawLeft");
		}
		// the button held on the throttle's cursor switch: the mouse is that switch
		s_bSlewing = m_sHeld == "THR_CURSOR";
		if (s_bSlewing)
		{
			across = Math.Clamp((input.GetActionValue("ISA_FC_LookRight") - input.GetActionValue("ISA_FC_LookLeft")) / 8, -1, 1);
			away = Math.Clamp((input.GetActionValue("ISA_FC_LookUp") - input.GetActionValue("ISA_FC_LookDown")) / 8, -1, 1);
		}
		m_Weapons.Slew(across, away, dt);
		m_Weapons.Knob(knob, dt);
		// the next target on a press; with the pod, how long it is held matters
		bool step = input.GetActionValue("ISA_FC_TargetStep") > 0.5 || m_sHeld == "STK_TMS_RT" || padRight;
		if (step && !m_bTargetStep)
			m_Weapons.StepTarget();
		m_bTargetStep = step;
		m_Weapons.TargetSwitch(step, dt);
		bool trigger = input.GetActionValue("ISA_FC_Trigger") > 0.5;
		if (!m_bTrigger && input.IsUsingMouseAndKeyboard() && (m_iHover >= 0 || ISA_FC_CockpitMenu.CursorOut()))
			trigger = false;
		m_bTrigger = trigger;
		m_Weapons.Update(dt, trigger, input.GetActionValue("ISA_FC_Release") > 0.5 && !m_bPadMod || m_sHeld == "STK_WPN");

		// CMS forward: once for each press
		bool decoys = input.GetActionValue("ISA_FC_Decoys") > 0.5;
		if (decoys && !m_bDecoyDown)
		{
			m_Avionics.Dispense(m_Switches);
			ISA_FC_Loadout held = m_Plane.GetLoadout();
			if (held)
				PrintFormat("[ISA_FC] CMS forward: battery %1, mode %2, CH %3, FL %4, chaff %5, flares %6", m_Avionics.m_bBattery,
					m_Avionics.m_iCmds, m_Avionics.m_bShowChaff, m_Avionics.m_bShowFlare, held.m_iChaff, held.m_iFlares);
		}
		m_bDecoyDown = decoys;
		// CMS aft and right
		bool aft = input.GetActionValue("ISA_FC_CmsAft") > 0.5;
		if (aft && !m_bCmsAft)
			m_Avionics.CmsAft(m_Switches);
		m_bCmsAft = aft;
		bool right = input.GetActionValue("ISA_FC_CmsRight") > 0.5;
		if (right && !m_bCmsRight)
			m_Avionics.CmsRight();
		m_bCmsRight = right;
	}

	//------------------------------------------------------------------------------------------------
	//! True on the press only
	protected bool PadPress(InputManager input, string action, int bit)
	{
		int mask = 1 << bit;
		if (input.GetActionValue(action) < 0.5)
		{
			m_iPadDown = m_iPadDown & ~mask;
			return false;
		}
		if (m_iPadDown & mask)
			return false;
		m_iPadDown = m_iPadDown | mask;
		return true;
	}

	//! The gamepad. Cross works the switch in the middle of the view, circle releases, the right stick pressed is
	//! the trigger. The pad is the stick's target switch: forward, aft, right, and left for the sensor of interest;
	//! on a switch with places left and right turn it. With triangle held the pad is the cursor, the bumpers the
	//! throttle's knob, cross the decoys, circle the next weapon, the left stick pressed the ground crew.
	//! \return true while the pad is held to the right as the target switch
	//! The throttle at CUTOFF stays there; pushed forward it goes over the stop to IDLE, as the IDLE switch does.
	//! The switch always shows where the lever is
	//! The throttle by its keys. Over a stop takes a press of its own: CUTOFF to IDLE and back, MIL into the
	//! afterburner and back; a key held against a stop leaves the lever there
	protected void Throttle(InputManager input, ISA_FC_Inputs inputs, ISA_FC_ControlData control, float dt)
	{
		ISA_FC_State flight = m_Plane.GetState();
		bool stop = flight.m_bDetent;
		bool cutoff = stop && !flight.m_bThrottleIdle && flight.m_eEngine != ISA_FC_EEngineState.RUNNING;
		float up = input.GetActionValue("ISA_FC_ThrottleUp");
		float down = input.GetActionValue("ISA_FC_ThrottleDown");
		bool upPressed = up > 0.5 && m_fUpFrom == -1;
		bool downPressed = down > 0.5 && m_fDownFrom == -1;
		if (up <= 0.5)
			m_fUpFrom = -1;
		else if (upPressed)
			m_fUpFrom = inputs.m_fThrottle;
		if (down <= 0.5)
			m_fDownFrom = -1;
		else if (downPressed)
			m_fDownFrom = inputs.m_fThrottle;

		float was = inputs.m_fThrottle;
		float next = Math.Clamp(was + (up - down) * control.m_fThrottleRate * dt, 0, 1);
		float detent = m_Plane.GetData().m_Engine.m_fAfterburnerDetent;
		if (was <= detent + 0.0001 && next > detent && m_fUpFrom < detent - 0.0001)
			next = detent;
		if (was >= detent - 0.0001 && next < detent && m_fDownFrom > detent + 0.0001)
			next = detent;
		if (m_fUpFrom == CUTOFF_PRESS)
			next = 0;
		// the HOTAS lever: followed once it moves, until a throttle key is used
		float lever = input.GetActionValue("ISA_FC_ThrottleAxis");
		bool moved = Math.AbsFloat(lever - m_fLeverWas) > 0.01;
		if (moved)
		{
			m_fLeverWas = lever;
			m_bLever = true;
		}
		if (up > 0.5 || down > 0.5)
			m_bLever = false;
		else if (m_bLever)
			next = Lever(lever, m_bLeverSigned);
		if (flight.m_Twin)
			TwinThrottle(input, inputs, flight.m_Twin, next, up > 0.5 || down > 0.5, moved, control.m_fThrottleRate * dt, detent);
		else
			inputs.m_fThrottle = next;

		if (!stop)
			return;
		// over the stop by a key of its own (ISA_FC_IdleCutoff): CUTOFF to IDLE, and back with the lever at idle
		bool key = input.GetActionValue("ISA_FC_IdleCutoff") > 0.5;
		if (key && !m_bCutoffKey)
		{
			if (cutoff)
			{
				inputs.m_fThrottle = 0;
				Worked("THR_IDLE", 1, 1);
			}
			else if (was <= 0.0001)
				Worked("THR_IDLE", 0, -1);
		}
		m_bCutoffKey = key;
		Cutoff(inputs);
	}

	// A resting axis must not undo the last key press or an adjustment on the opposite side.
	protected void TwinThrottle(InputManager input, ISA_FC_Inputs inputs, ISA_FC_TwinSystems twin, float next,
		bool commonKey, bool commonMoved, float step, float detent)
	{
		float axisL = input.GetActionValue("ISA_FC_ThrottleLeftAxis");
		float axisR = input.GetActionValue("ISA_FC_ThrottleRightAxis");
		bool movedL = Math.AbsFloat(axisL - m_fLeftWas) > 0.01;
		bool movedR = Math.AbsFloat(axisR - m_fRightWas) > 0.01;
		float keyL = input.GetActionValue("ISA_FC_ThrottleLeftUp") - input.GetActionValue("ISA_FC_ThrottleLeftDown");
		float keyR = input.GetActionValue("ISA_FC_ThrottleRightUp") - input.GetActionValue("ISA_FC_ThrottleRightDown");
		float left = twin.Throttle(inputs.m_fThrottle, false);
		float right = twin.Throttle(inputs.m_fThrottle, true);
		if (commonKey || (commonMoved && !movedL && !movedR))
		{
			left = next;
			right = next;
		}
		if (movedL)
		{
			m_fLeftWas = axisL;
			left = Lever(axisL, m_bLeftSigned);
		}
		if (movedR)
		{
			m_fRightWas = axisR;
			right = Lever(axisR, m_bRightSigned);
		}
		left = SideLever(left, keyL, m_iLeftPress, step, detent);
		right = SideLever(right, keyR, m_iRightPress, step, detent);
		twin.SetThrottles(inputs, left, right);
	}

	// A held key stops at the detent. A fresh press can cross it.
	protected float SideLever(float value, float direction, inout int press, float step, float detent)
	{
		if (direction == 0)
		{
			press = 0;
			return value;
		}
		if (press * direction <= 0)
		{
			press = 1;
			if (direction < 0) press = -1;
			if ((detent - value) * press > 0.0001) press *= 2;
		}
		float target = Math.Clamp(value + direction * step, 0, 1);
		if (Math.AbsInt(press) == 2 && (target - detent) * press > 0)
			return detent;
		return target;
	}

	//! An axis as 0..1: one giving -1..1 is known once it reads below zero
	protected float Lever(float value, inout bool signed)
	{
		if (value < -0.05)
			signed = true;
		if (signed)
			return Math.Clamp((value + 1) * 0.5, 0, 1);
		return Math.Clamp(value, 0, 1);
	}

	protected void Cutoff(ISA_FC_Inputs inputs)
	{
		ISA_FC_State flight = m_Plane.GetState();
		if (!flight.m_bThrottleIdle && flight.m_eEngine != ISA_FC_EEngineState.RUNNING)
			inputs.m_fThrottle = 0;
		if (!m_Switches)
			return;
		int idle = 0;
		if (flight.m_bThrottleIdle || flight.m_eEngine == ISA_FC_EEngineState.RUNNING)
			idle = 1;
		m_Switches.Follow("THR_IDLE", idle);
	}

	protected bool Pad(InputManager input, ISA_FC_Inputs inputs)
	{
		if (input.IsUsingMouseAndKeyboard())
		{
			m_bPadMod = false;
			return false;
		}
		m_bPadMod = input.GetActionValue("ISA_FC_PadMod") > 0.5;
		// the throttle lever against idle and still pulled: the wheel brakes
		if (inputs.m_fThrottle <= 0 && input.GetActionValue("ISA_FC_ThrottleDown") > 0.5)
			inputs.SetBrakes(1, 1);
		bool up = PadPress(input, "ISA_FC_PadUp", 0);
		bool down = PadPress(input, "ISA_FC_PadDown", 1);
		bool left = PadPress(input, "ISA_FC_PadLeft", 2);
		bool right = PadPress(input, "ISA_FC_PadRight", 3);
		bool cross = PadPress(input, "ISA_FC_PadA", 4);
		bool circle = PadPress(input, "ISA_FC_PadB", 5);
		bool stick = PadPress(input, "ISA_FC_PadL3", 6);
		if (m_bPadMod)
		{
			inputs.m_fYaw = 0;
			m_fYawKey = 0;
			if (cross)
				m_Avionics.Dispense(m_Switches);
			if (circle && m_Weapons)
				m_Weapons.StepWeapon();
			if (stick)
				OnRearm();
			return false;
		}
		if (stick)
			OnAirbrake();
		bool turns = m_Switches && m_iHover >= 0 && m_Switches.Turns(m_iHover);
		if (turns)
		{
			if (left)
				Press(-1);
			if (right)
				Press(1);
		}
		if (!m_Weapons)
			return false;
		if (up)
			m_Weapons.Designate();
		if (down)
			m_Weapons.Reject();
		if (left && !turns)
			m_Weapons.CycleSoi();
		return !turns && input.GetActionValue("ISA_FC_PadRight") > 0.5;
	}

	//------------------------------------------------------------------------------------------------
	//! A left click steps the control under the pointer. The wheel selects the direction explicitly.
	protected void Clicks(InputManager input)
	{
		if (!m_Switches || (m_iHover < 0 && !ISA_FC_CockpitMenu.CursorOut() && m_sHeld.IsEmpty()))
			return;
		// the button comes in as a press (OnClick) while this is on
		input.ActivateContext("ISA_FC_CursorContext");
		Held(input.GetActionValue("ISA_FC_Hold") > 0.5 && !m_bPadMod);
		// read as the game reads its own wheel: how far it has been turned since the last frame
		// with Alt held the wheel moves the head (ISA_FC_Camera), not the knob under the cursor
		if (input.GetActionValue("ISA_FC_HeadMove") < 0.5)
			Wheel(input.GetActionValue("ISA_FC_Wheel"));
		// the emergency jettison wants the button held for a second
		if (m_iHover < 0 || m_Switches.Id(m_iHover) != "JETTISON" || input.GetActionValue("ISA_FC_Hold") < 0.5)
			m_fJettisonAt = -1;
		else if (m_fJettisonAt == -1)
			m_fJettisonAt = ISA_FC_Sensor.Now() + 1;
		else if (m_fJettisonAt > 0 && ISA_FC_Sensor.Now() >= m_fJettisonAt)
		{
			m_fJettisonAt = -2;
			m_Plane.RequestJettison(m_Switches.State("GND_JETT", 0) == 1);
		}
	}

	//! What is worked by holding the button, or by how long: it stays with the switch it went down on
	protected void Held(bool down)
	{
		if (!down)
		{
			// a short press of MSL STEP, air to ground: the next way of releasing the bombs
			if (m_sHeld == "STK_MSL" && !m_bHeldDone && m_Weapons && m_Weapons.Bombs())
				m_Weapons.CycleSubMode();
			m_sHeld = "";
			return;
		}
		if (m_sHeld.IsEmpty())
		{
			if (m_iHover < 0)
				return;
			m_sHeld = m_Switches.Id(m_iHover);
			m_fHeldSince = ISA_FC_Sensor.Now();
			m_bHeldDone = false;
			return;
		}
		// held half a second, air to air: the next kind of missile
		if (m_sHeld == "STK_MSL" && !m_bHeldDone && ISA_FC_Sensor.Now() - m_fHeldSince >= 0.5)
		{
			m_bHeldDone = true;
			if (m_Weapons && m_Weapons.Master() != ISA_FC_EMaster.AG)
				m_Weapons.StepWeapon();
		}
	}

	//! One notch of the wheel, one place of the switch pointed at
	protected void Wheel(float turned)
	{
		if (turned == 0 || ISA_FC_Sensor.Now() - m_fWheelAt < 0.03)
			return;
		m_fWheelAt = ISA_FC_Sensor.Now();
		int way = 1;
		if (turned < 0)
			way = -1;
		string on = "nothing";
		if (m_Switches && m_iHover >= 0)
			on = m_Switches.Id(m_iHover);
		// to be read in the log while the wheel is being got right
		PrintFormat("[ISA_FC] wheel %1 on %2", turned, on);
		AimLog();
		if (m_Switches && m_iHover >= 0 && m_Switches.Turns(m_iHover))
			Press(way);
	}

	//! Moving, at each click or notch: which switch each way of placing them has nearest the pointer
	protected void AimLog()
	{
		if (!m_Switches || m_Plane.GetState().m_vVelocity.LengthSq() < 4)
			return;
		int x, y;
		WidgetManager.GetMousePos(x, y);
		if (!ISA_FC_CockpitMenu.CursorOut())
		{
			x = GetGame().GetWorkspace().GetWidth() * 0.5;
			y = GetGame().GetWorkspace().GetHeight() * 0.5;
		}
		string measured = m_Switches.Nearest(x, y);
		m_Switches.SetEye(true, s_vEyeThere, s_vLookRight, s_vLookUp, s_vLookAhead);
		string told = m_Switches.Nearest(x, y);
		m_Switches.SetEye(false, s_vEyeThere, s_vLookRight, s_vLookUp, s_vLookAhead);
		string game = m_Switches.Nearest(x, y);
		// DrawInstruments puts the way in use back on the next frame
		PrintFormat("[ISA_FC] aim at %1 %2: used %3; told %4; game %5", x, y, measured, told, game);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnClick()
	{
		if (m_Plane.SoloRear() || m_bPadMod)
			return;
		if (m_Switches && ISA_FC_CockpitMenu.CursorOut() && Seated())
		{
			int mouseX, mouseY;
			WidgetManager.GetMousePos(mouseX, mouseY);
			m_iHover = m_Switches.PickDrawn(mouseX, mouseY);
		}
		if (m_Switches && m_iHover >= 0)
			Press(m_Switches.ClickStep(m_iHover));
	}

	protected void Press(int way)
	{
		PressAt(m_iHover, way);
	}

	protected void SelectPitchHold(int mode)
	{
		// Select the reference and engage the Tomcat AFCS together.
		m_Switches.Follow("AP_ALT", mode == 2);
		m_Switches.Follow("AP_ATT", 1);
		m_Avionics.SetPitchAp(m_Switches, mode);
	}

	protected void SetMainPower(int setting)
	{
		int index = m_Switches.Find("MAIN_PWR");
		int delta = setting - m_Switches.State("MAIN_PWR", setting);
		if (index >= 0 && delta != 0) PressAt(index, delta);
		if (setting == 2 && m_Cockpit && m_Cockpit.GetMfd().Station())
			m_Cockpit.GetMfd().Station().DisplaySupply(m_Switches, m_Plane.GetState().m_Twin.MainPower(), true);
	}

	protected void PressAt(int index, int way)
	{
		if (!m_Switches || index < 0 || m_Plane.SoloRear() || Busy())
			return;
		// what moves is heard: a knob ticks, a switch snaps over. The keys give no tone, nor does a switch at its end
		string worked = m_Switches.Id(index);
		int before = m_Switches.State(worked, 0);
		int state = m_Switches.Work(index, way);
		if (state < 0) return;
		ISA_FC_Audio audio = m_Plane.GetAudio();
		string preview = m_Plane.GetData().m_Cockpit.m_aSwitches[index].m_sPreviewSound;
		if (!preview.IsEmpty())
		{
			if (audio)
				audio.Play(preview);
			return;
		}
		if (audio && (state != before || worked.IndexOf("WHEEL_") == 0))
		{
			if (m_Switches.Knob(index))
				audio.Play("knob");
			else
				audio.Play("click");
		}
		Worked(worked, state, way);
	}

	//------------------------------------------------------------------------------------------------
	//! In the first person the own body is not drawn: only here, others and the outside views still see it
	protected void Body(float dt)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!character)
		{
			ShowBody();
			return;
		}
		CharacterControllerComponent control = character.GetCharacterController();
		if (control && !control.IsInThirdPersonView() && !SCR_EditorManagerEntity.IsOpenedInstance())
			HideBody(character);
		else
			ShowBody();

		// diagnosis: sitting, the head is about 1.1 m over the seat point; standing, about 1.7 m
		if (m_fSeated < 0)
			return;
		m_fSeated += dt;
		if (m_fSeated < 3)
			return;
		m_fSeated = -1;
		Animation animation = character.GetAnimation();
		if (!animation)
			return;
		vector head[4];
		animation.GetBoneMatrix(animation.GetBoneIndex("Head"), head);
		vector bone = head[3];
		PrintFormat("[ISA_FC] pilot head %1 m over the seat point, %2 m ahead of it", bone[1], bone[2]);
	}

	//! Gear and weapons hang on the body, so the whole tree goes; what was shown is remembered
	protected void HideBody(IEntity entity)
	{
		if (entity.GetFlags() & EntityFlags.VISIBLE)
		{
			entity.ClearFlags(EntityFlags.VISIBLE, false);
			m_aHidden.Insert(entity);
		}
		IEntity child = entity.GetChildren();
		while (child)
		{
			HideBody(child);
			child = child.GetSibling();
		}
	}

	protected void ShowBody()
	{
		foreach (IEntity entity : m_aHidden)
		{
			if (entity)
				entity.SetFlags(EntityFlags.VISIBLE, false);
		}
		m_aHidden.Clear();
	}

	//! What a switch does. Those not named here move and click and no more: the aircraft has no such system
	protected void Worked(string id, int state, int way)
	{
		// what the F-16's systems will not have: the switch goes back (JFS without fuel, ...)
		if (m_Avionics && m_Avionics.m_F16 && m_Switches && !m_Avionics.m_F16.Allow(m_Plane, m_Switches, id, state))
		{
			int back = 0;
			if (id == "JFS")
				back = 1;
			m_Switches.Follow(id, back);
			return;
		}
		ISA_FC_Inputs inputs = m_Plane.GetInputs();
		if (id.IndexOf("MFDL") == 0 || id.IndexOf("MFDR") == 0)
		{
			int side = 0;
			if (id.IndexOf("MFDR") == 0)
				side = 1;
			string code = id.Substring(5, id.Length() - 5);
			if (!m_Cockpit)
				return;
			if (code == "BRT")
				m_Cockpit.Dim(side, way);
			else if (code.ToInt() > 0)
				m_Cockpit.Button(side, code.ToInt(), m_Weapons);
			return;
		}
		ISA_FC_TwinSystems twin = m_Plane.GetState().m_Twin;
		if (twin)
		{
			if (id == "FC_THROTTLE_L")
				twin.SetThrottles(inputs, state * 0.01, twin.Throttle(inputs.m_fThrottle, true));
			else if (id == "FC_THROTTLE_R")
				twin.SetThrottles(inputs, twin.Throttle(inputs.m_fThrottle, false), state * 0.01);
			else
				twin.Worked(m_Plane.GetState(), id, state);
		}
		if (m_Cockpit && m_Cockpit.GetMfd().Station())
		{
			ISA_FC_DisplayStation station = m_Cockpit.GetMfd().Station();
			station.Worked(id, state, ISA_FC_Sensor.Now());
			if (id == "FC_KEY_AP" && station.m_Keypad.Active())
			{
				int mode = 1;
				if (m_Avionics.PitchAp(m_Switches) == 1)
					mode = 0;
				m_Avionics.SetPitchAp(m_Switches, mode);
			}
			station.Follow(m_Switches);
		}
		m_Avionics.Worked(m_Plane, m_Switches, id, state, way);
		switch (id)
		{
			case "STK_CMS": m_Avionics.Dispense(m_Switches); break;
			case "STK_TMS_UP":
				if (m_Weapons)
					m_Weapons.Designate();
				break;
			case "STK_TMS_DN":
				if (m_Weapons)
					m_Weapons.Reject();
				break;
			case "STK_DMS":
				if (m_Weapons)
					m_Weapons.CycleSoi();
				break;
			case "STK_FOV":
				if (m_Weapons)
					m_Weapons.NarrowOrWiden();
				break;
			case "THR_UNCAGE":
				if (m_Weapons)
					m_Weapons.ToggleUncage();
				break;
			case "THR_ANT":
				if (m_Weapons)
					m_Weapons.Knob(way, 0.15);
				break;
			case "THR_DGFT":
				// three places: forward dogfight, middle, aft missile override
				if (!m_Weapons)
					break;
				ISA_FC_EMaster now = m_Weapons.OverrideMode();
				if (way > 0 && now == ISA_FC_EMaster.MSL || way < 0 && now == ISA_FC_EMaster.DGFT)
					m_Weapons.PressOverride(now);
				else if (way > 0 && now != ISA_FC_EMaster.DGFT)
					m_Weapons.PressOverride(ISA_FC_EMaster.DGFT);
				else if (way < 0 && now != ISA_FC_EMaster.MSL)
					m_Weapons.PressOverride(ISA_FC_EMaster.MSL);
				break;
			case "ICP_A-A":
				if (m_Weapons && m_Avionics.m_bDedPower)
					m_Weapons.PressAA();
				break;
			case "ICP_A-G":
				if (m_Weapons && m_Avionics.m_bDedPower)
					m_Weapons.PressAG();
				break;
			case "FC_CANOPY": inputs.m_bCanopy = state > 0; break;
			case "FC_ENGINE": OnEngine(); break;
			case "FC_FLAPS": inputs.m_iFlaps = state; break;
			case "GEAR": inputs.m_bGearDown = state == 1; break;
			case "HOOK": inputs.m_bHook = state == 1; break;
			case "PROBE": inputs.m_bProbe = state == 1; break;
			case "PARKING": inputs.m_bParkingBrake = state == 2 || (twin && state == 1); break;
			case "ALT_FLAPS": inputs.m_iFlaps = state * 2; break;
			case "SPD_BRK":
				if (twin) inputs.m_bAirbrake = state > 0;
				else inputs.m_bAirbrake = !inputs.m_bAirbrake;
				break;
			case "JFS":
				ISA_FC_EEngineState engine = m_Plane.GetState().m_eEngine;
				// START 2 (0, aft) or START 1 (2, forward), OFF between. The starter needs the aircraft's power on.
				// It can break a start off but not stop a running engine
				if (state != 1 && engine == ISA_FC_EEngineState.OFF && m_Switches.State("MAIN_PWR", 1) > 0
					|| state == 1 && engine == ISA_FC_EEngineState.STARTING)
					m_Plane.ToggleEngine();
				break;
			case "THR_IDLE": m_Plane.ThrottleDetent(); break;
		}
		if (!m_Weapons)
			return;
		switch (id)
		{
			case "MASTER_ARM":
				m_Weapons.m_bArm = state == 2;
				m_Weapons.m_bSimulate = state == 0;
				break;
			case "LASER": m_Weapons.m_bLaserArm = state == 1; break;
		}
	}

	//! The switches show what the keys did
	protected void FollowKeys()
	{
		ISA_FC_Inputs inputs = m_Plane.GetInputs();
		if (m_Plane.GetState().m_Twin)
		{
			m_Plane.GetState().m_Twin.Follow(m_Switches);
			m_Switches.Follow("FC_CANOPY", inputs.m_bCanopy);
			m_Switches.Follow("SPD_BRK", inputs.m_bAirbrake);
			m_Switches.FollowThrottles();
		}
		m_Switches.Follow("GEAR", inputs.m_bGearDown);
		m_Switches.Follow("HOOK", inputs.m_bHook);
		m_Switches.Follow("PROBE", inputs.m_bProbe);
		if (m_Plane.GetState().m_Twin)
			m_Switches.Follow("PARKING", inputs.m_bParkingBrake);
		else if (inputs.m_bParkingBrake)
			m_Switches.Follow("PARKING", 2);
		else if (m_Switches.State("PARKING", 1) == 2)
			m_Switches.Follow("PARKING", 1);
		m_Switches.Follow("ALT_FLAPS", inputs.m_iFlaps > 0);
		if (m_bFlapSwitch)
			m_Switches.Follow("FC_FLAPS", inputs.m_iFlaps);
		// springs off by itself once the engine runs
		if (m_Plane.GetState().m_eEngine != ISA_FC_EEngineState.STARTING)
			m_Switches.Follow("JFS", 1);
		if (!m_Weapons)
			return;
		m_Switches.Follow("LASER", m_Weapons.m_bLaserArm);
		if (m_Weapons.m_bArm)
			m_Switches.Follow("MASTER_ARM", 2);
		else if (m_Weapons.m_bSimulate)
			m_Switches.Follow("MASTER_ARM", 0);
		else
			m_Switches.Follow("MASTER_ARM", 1);
	}

	//! Which switch the pointer is on: the cursor, or without it the middle of the view
	protected void Point(CameraBase camera, bool seated)
	{
		if (!m_Switches)
			return;
		FollowKeys();
		m_iHover = -1;
		float x;
		float y;
		bool cursor = ISA_FC_CockpitMenu.CursorOut();
		if (cursor)
		{
			int mouseX;
			int mouseY;
			WidgetManager.GetMousePos(mouseX, mouseY);
			x = mouseX;
			y = mouseY;
		}
		else
		{
			WorkspaceWidget workspace = GetGame().GetWorkspace();
			x = workspace.GetWidth() * 0.5;
			y = workspace.GetHeight() * 0.5;
		}
		if (seated)
			m_iHover = m_Switches.Pick(camera, x, y);
		else
			ISA_FC_CockpitMenu.Shut();
		m_Switches.Draw(m_iHover, !cursor, x, y);
	}

	//------------------------------------------------------------------------------------------------
	//! A key moves the stick out at one rate and it comes back at another
	//! While rolling or just off, once a second: what the hand asks and what the aircraft does with it
	protected void TakeOffLog(InputManager input, ISA_FC_Inputs inputs, float dt)
	{
		ISA_FC_State state = m_Plane.GetState();
		m_fRollLog -= dt;
		if (m_fRollLog > 0 || !inputs.m_bGearDown || state.m_fSpeed < 5 && inputs.m_fThrottle < 0.5)
			return;
		m_fRollLog = 1;
		float up = input.GetActionValue("ISA_FC_PitchUp");
		float down = input.GetActionValue("ISA_FC_PitchDown");
		float knots = state.m_fIndicated * 1.944;
		float nose = Math.Asin(Math.Clamp(state.m_vForward[1], -1, 1)) * Math.RAD2DEG;
		PrintFormat("[ISA_FC] roll: %1 kt, throttle %2, burner %3, key up %4 down %5, stick %6, nose %7 deg, ground %8",
			knots, inputs.m_fThrottle, state.m_fAfterburner, up, down, inputs.m_fPitch, nose, state.m_bOnGround);
		PrintFormat("[ISA_FC] roll: rpm %1, brake %2, parking %3, pitch rate %4, engine %5, at %6",
			state.m_fRpm, inputs.m_fBrake, inputs.m_bParkingBrake, state.m_fPitchRate, state.m_eEngine, state.m_vPosition);
	}

	protected float Stick(float now, float key, ISA_FC_ControlData control, float dt)
	{
		float rate = control.m_fStickRate;
		if (Math.AbsFloat(key) < 0.1 || key * now < 0)
			rate = control.m_fStickReturnRate;
		return ISA_FC_Math.Approach(now, Math.Clamp(key, -1, 1), rate * dt);
	}

	protected float StickCurve(float value, ISA_FC_ControlData control)
	{
		float size = Math.Clamp(Math.AbsFloat(value), 0, 1);
		if (size < 0.08)
			return 0;
		return ISA_FC_Math.Sign(value) * Math.Pow(size, Math.Max(0.1, control.m_fStickExpo));
	}

	//------------------------------------------------------------------------------------------------
	void DrawInstruments()
	{
		if (!m_wRoot || m_Plane.SoloRear() || Busy())
			return;
		ISA_FC_State state = m_Plane.GetState();
		IEntity owner = m_Plane.GetOwner();
		BaseWorld world = owner.GetWorld();
		vector origin = owner.GetOrigin();
		float sea = ISA_VC_Environment.SeaLevel(world);

		// the head up display lies along the nose, whichever camera looks
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		bool seat = m_Cockpit && camera && Seated();
		bool inside = seat;
		// where the eye is in the aircraft
		vector eye;
		if (camera && Eyes())
		{
			// the eye as told, put right by where the camera is found to be while standing still: the two are then of
			// the same instant. Moving, the told eye with that correction is used
			vector found = owner.CoordToLocal(camera.GetOrigin());
			if (state.m_vVelocity.LengthSq() < 4)
			{
				vector error = found - s_vEyeThere;
				if (error.Length() < 0.5)
					m_vEyeError = error;
			}
			eye = s_vEyeThere + m_vEyeError;
			if (ISA_FC_Sensor.Now() - m_fEyeLogAt > 2)
			{
				m_fEyeLogAt = ISA_FC_Sensor.Now();
				PrintFormat("[ISA_FC] eye told %1 found %2 look %3", s_vEyeThere, found, s_bLook);
			}
		}
		else if (camera)
			eye = owner.CoordToLocal(camera.GetOrigin());
		// moving, the camera and the aircraft are not of the same instant: the switches are then put on the screen from
		// the eye's own place in the aircraft. Standing, the game's own projection is exact
		if (m_Switches)
		{
			bool own = Eyes() && s_bLook && state.m_vVelocity.LengthSq() > 4;
			m_Switches.SetEye(own, eye, s_vLookRight, s_vLookUp, s_vLookAhead);
		}
		if (m_Cockpit)
			m_Cockpit.Show(inside);
		if (m_Hud && inside)
			m_Hud.SetCombiner(m_Plane.GetData().m_Cockpit, eye);
		else if (m_Hud)
			m_Hud.SetCombiner(null, vector.Zero);
		Point(camera, seat);
		if (m_Hud && camera)
			m_Hud.Draw(state, world, camera.GetOrigin(), Math.Max(world.GetSurfaceY(origin[0], origin[2]), sea), sea, origin,
				m_Weapons, m_Plane.GetLoadout(), m_Avionics, m_Plane.GetInputs().m_bGearDown);

		if (inside)
			m_Cockpit.Draw(state, m_Plane.GetInputs(), m_Plane.GetData(), origin, sea, m_Weapons, m_Plane.GetLoadout());
		if (!m_Mfd)
			return;
		bool onScreen = m_bPanels;
		m_Mfd.SetVisible(onScreen);
		if (onScreen)
			m_Mfd.Draw(state, m_Plane.GetInputs(), m_Plane.GetData(), origin, sea, m_Weapons, m_Plane.GetLoadout());
	}

	//------------------------------------------------------------------------------------------------
	protected void OnEngine()
	{
		// the key is the start switch: a running engine is stopped with the throttle
		if (m_Plane.GetState().m_bDetent && m_Plane.GetState().m_eEngine == ISA_FC_EEngineState.RUNNING)
			return;
		// as the start switch: the starter needs the aircraft's power on
		if (m_Switches && m_Plane.GetState().m_eEngine == ISA_FC_EEngineState.OFF && m_Switches.State("MAIN_PWR", 1) == 0)
			return;
		m_Plane.ToggleEngine();
	}

	protected void OnGear()
	{
		ISA_FC_Inputs inputs = m_Plane.GetInputs();
		inputs.m_bGearDown = !inputs.m_bGearDown;
	}

	protected void OnFlaps()
	{
		ISA_FC_Inputs inputs = m_Plane.GetInputs();
		inputs.m_iFlaps = (inputs.m_iFlaps + 1) % 3;
	}

	protected void OnAirbrake()
	{
		ISA_FC_Inputs inputs = m_Plane.GetInputs();
		inputs.m_bAirbrake = !inputs.m_bAirbrake;
	}

	//! Opens or shuts the canopy: it moves only on the ground, slow (ISA_FC_FlightModel)
	protected void OnCanopy()
	{
		ISA_FC_Inputs inputs = m_Plane.GetInputs();
		inputs.m_bCanopy = !inputs.m_bCanopy;
	}

	//! Puts the refuelling probe out or back in: it moves at any time (ISA_FC_FlightModel)
	protected void OnProbe()
	{
		ISA_FC_Inputs inputs = m_Plane.GetInputs();
		inputs.m_bProbe = !inputs.m_bProbe;
	}

	protected void OnParkingBrake()
	{
		ISA_FC_Inputs inputs = m_Plane.GetInputs();
		inputs.m_bParkingBrake = !inputs.m_bParkingBrake;
	}

	//! Shows or hides the panels on the screen, seen from the cockpit or from outside
	protected void OnHud()
	{
		if (Debug.KeyState(KeyCode.KC_LSHIFT) || Debug.KeyState(KeyCode.KC_RSHIFT))
		{
			ISA_FC_Mfd.NextOpacity();
			return;
		}
		m_bPanels = !m_bPanels;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnMasterAA()
	{
		m_Weapons.PressAA();
	}

	protected void OnMasterAG()
	{
		m_Weapons.PressAG();
	}

	protected void OnDogfight()
	{
		m_Weapons.PressOverride(ISA_FC_EMaster.DGFT);
	}

	protected void OnMissileOverride()
	{
		m_Weapons.PressOverride(ISA_FC_EMaster.MSL);
	}

	protected void OnMasterArm()
	{
		m_Weapons.ToggleArm();
	}

	protected void OnWeaponStep()
	{
		m_Weapons.StepWeapon();
	}

	protected void OnSubMode()
	{
		m_Weapons.CycleSubMode();
	}

	protected void OnDesignate()
	{
		m_Weapons.Designate();
	}

	protected void OnReject()
	{
		m_Weapons.Reject();
	}

	protected void OnRadarMode()
	{
		m_Weapons.CycleSensorOrRadar();
	}

	protected void OnAzimuth()
	{
		m_Weapons.NarrowOrWiden();
	}

	protected void OnBars()
	{
		m_Weapons.BarsOrSpotTracker();
	}

	protected void OnLase()
	{
		m_Weapons.ToggleLaser();
	}

	protected void OnSoi()
	{
		m_Weapons.CycleSoi();
	}

	protected void OnSnowplow()
	{
		m_Weapons.ToggleSnowplow();
	}

	protected void OnPodStandby()
	{
		m_Weapons.TogglePodStandby();
	}

	protected void OnCursor()
	{
		if (m_Plane.SoloRear()) return;
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		if (ISA_FC_CockpitMenu.CursorOut() || (m_Switches && m_Cockpit && camera && Seated()))
			ISA_FC_CockpitMenu.Toggle();
	}

	protected void OnRearm()
	{
		ISA_FC_RearmMenu.Open(m_Plane);
	}
}

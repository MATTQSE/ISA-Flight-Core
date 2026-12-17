//! One selectable instrument page and its local bezel controls. No access to flight inputs.
class ISA_FC_Display
{
	string m_sPage = "MENU1";
	bool m_bEnabled = true;
	bool m_bPowered;
	bool m_bProgram;
	bool m_bEgi;
	int m_iBrightness = 10;
	int m_iContrast = 5;
	int m_iRange;
	float m_fTestUntil;
	ref array<string> m_aSequence = {"ADI", "HSI", "ENG"};

	void Power(bool bus)
	{
		bool active = bus && m_bEnabled;
		if (active && !m_bPowered)
		{
			m_sPage = "MENU1";
			m_bProgram = false;
		}
		if (!active)
			m_fTestUntil = 0;
		m_bPowered = active;
	}

	bool Menu()
	{
		return m_sPage.IndexOf("MENU") == 0;
	}

	string Format(int key)
	{
		if (m_sPage == "MENU1")
		{
			if (key == 1) return "ADI";
			if (key == 3) return "HSI";
			if (key == 17) return "HUD";
			if (key == 18) return "ENG";
		}
		if (m_sPage == "MENU2")
		{
			if (key == 1) return "FUEL";
			if (key == 3) return "CLOCK";
			if (key == 18) return "RPM";
		}
		if (m_sPage == "MENU3")
		{
			if (key == 1) return "ALT";
			if (key == 3) return "VSI";
			if (key == 18) return "STBY";
		}
		return "";
	}

	string Legend(int key, int steering)
	{
		if (key == 11)
		{
			if (m_sPage == "MENU1") return "M2";
			if (m_sPage == "MENU2") return "M3";
			return "M";
		}
		if (key == 12) return "NEXT";
		if (Menu())
		{
			if (key == 6) return "PROG";
			return Format(key);
		}
		if (m_sPage == "ADI" && key == 5)
		{
			if (m_bEgi) return "EGI";
			return "INS";
		}
		if (m_sPage == "HSI")
		{
			if (key == 1 && steering == 3) return "HDG+";
			if (key == 2 && steering == 3) return "HDG-";
			if (key == 3) return "HDG";
			if (key == 8) return "GT";
			if (key == 10) return "NAV";
			if (key == 14 && steering != 10) return "CRS-";
			if (key == 15 && steering != 10) return "CRS+";
			if (key == 18) return "AUTO";
			if (key == 16) return "RNG+";
			if (key == 17) return "RNG-";
		}
		return "";
	}

	void Next()
	{
		int pos = m_aSequence.Find(m_sPage);
		for (int i = 1; i <= 3; i++)
		{
			string next = m_aSequence[(pos + i) % 3];
			if (!next.IsEmpty())
			{
				m_sPage = next;
				m_bProgram = false;
				return;
			}
		}
	}

	int RangeNm()
	{
		return 10 << m_iRange;
	}

	// Offsets from the centre of the heading-up display, with horizontal distance in nautical miles.
	vector Waypoint(vector delta, float heading)
	{
		float h = heading * Math.DEG2RAD;
		float right = delta[0] * Math.Cos(h) - delta[2] * Math.Sin(h);
		float ahead = delta[0] * Math.Sin(h) + delta[2] * Math.Cos(h);
		float distance = Math.Sqrt(right * right + ahead * ahead);
		float scale = 105 / Math.Max(distance, 1852.0 * RangeNm());
		return Vector(right * scale, -ahead * scale, distance / 1852.0);
	}

	void Button(int key)
	{
		if (!m_bPowered || key < 1 || key > 20)
			return;
		if (key == 11)
		{
			if (m_sPage == "MENU1")
				m_sPage = "MENU2";
			else if (m_sPage == "MENU2")
				m_sPage = "MENU3";
			else
				m_sPage = "MENU1";
			return;
		}
		if (key == 12)
		{
			Next();
			return;
		}
		if (Menu())
		{
			if (key == 6)
			{
				m_bProgram = !m_bProgram;
				return;
			}
			string format = Format(key);
			if (format.IsEmpty())
				return;
			if (!m_bProgram)
			{
				m_sPage = format;
				return;
			}
			int slot = m_aSequence.Find(format);
			if (slot >= 0)
				m_aSequence[slot] = "";
			else
			{
				slot = m_aSequence.Find("");
				if (slot >= 0)
					m_aSequence[slot] = format;
			}
			return;
		}
		if (m_sPage == "ADI" && key == 5)
			m_bEgi = !m_bEgi;
		if (m_sPage == "HSI")
		{
			if (key == 16) m_iRange = Math.Min(4, m_iRange + 1);
			if (key == 17) m_iRange = Math.Max(0, m_iRange - 1);
		}
	}
}

//! Every occupant has a separate station. Settings can never change another seat's controls.
class ISA_FC_DisplayStation
{
	ref array<ref ISA_FC_Display> m_aDisplays = {};
	bool m_bRear;
	bool m_bBus;
	bool m_bInstrumentPower;
	int m_iFuelIndication = -1;
	int m_iDialLight = -1;
	protected int m_iPanelMax = 10;
	int m_iClockLight = -1;
	int m_iCautionLight = 10;
	float m_fDisplayLimit = 1;
	int m_iBrightness = 10;
	int m_iContrast = 5;
	ref ISA_FC_FlightKeypad m_Keypad = new ISA_FC_FlightKeypad();
	// Seat-local instrument. It does not need a loadout or a fire-control component.
	ref ISA_FC_Radar m_Scope;
	protected ref ISA_FC_Sensor m_ScopeSensor;
	protected ref array<ref ISA_FC_Target> m_aScopeReturns;
	protected int m_iArrowKeys;
	protected bool m_bStepHeld;
	bool m_bLocalMfd = true;
	// These are local instrument references, independent of the autopilot and the other seat.
	int m_iRefHeading, m_iRefCourse;
	bool m_bFlightData, m_bMetric, m_bIndicated, m_bCompact;
	bool m_bLoadSample;
	float m_fLowG, m_fHighG;
	// Acknowledgement and lamp test belong to the occupant even in solo rear view.
	ref ISA_FC_Annunciators m_Annunciators = new ISA_FC_Annunciators();
	// The reference is shared by this occupant's displays, independently of the other seat.
	int m_iSteering = 10;
	bool m_bAutoSequence = true;
	protected int m_iTrackedPoint;
	protected vector m_vTrackedPosition;
	protected float m_fPreviousAlong;
	int m_iTimer;
	float m_fStart;
	float m_fHeld;
	float m_fTestUntil;

	void ISA_FC_DisplayStation(int count, bool rear)
	{
		m_bRear = rear;
		for (int i = 0; i < Math.ClampInt(count, 0, 4); i++)
			m_aDisplays.Insert(new ISA_FC_Display());
	}

	ISA_FC_Display Screen(int number)
	{
		if (number < 1 || number > m_aDisplays.Count())
			return null;
		return m_aDisplays[number - 1];
	}

	void Power(bool bus)
	{
		bus = bus && m_bLocalMfd;
		m_bBus = bus;
		if (!bus)
		{
			m_Scope = null;
			m_fTestUntil = 0;
		}
		foreach (ISA_FC_Display display : m_aDisplays)
			display.Power(bus);
	}

	// A second seat shares the aircraft supply but has its own display switch.
	void UpdatePower(bool panel, ISA_FC_State state, ISA_FC_Avionics pilot)
	{
		bool main = panel;
		if (pilot) main = pilot.m_bMain;
		else if (state.m_Twin) main = state.m_Twin.MainPower();
		if (state.m_Twin)
			panel = main && (m_bRear || panel);
		Power(panel);
		if (!m_bLoadSample)
		{
			m_fLowG = state.m_fLoad;
			m_fHighG = state.m_fLoad;
			m_bLoadSample = true;
		}
		m_fLowG = Math.Min(m_fLowG, state.m_fLoad);
		m_fHighG = Math.Max(m_fHighG, state.m_fLoad);
		m_Keypad.m_vPosition = state.m_vPosition;
		m_Keypad.Power(main);
		m_bInstrumentPower = main;
		if (pilot) m_bInstrumentPower = pilot.m_bBattery;
		else if (state.m_Twin) m_bInstrumentPower = state.m_Twin.BatteryPower();
	}

	// Printed dials remain legible in daylight even with their lighting off.
	int FaceShade(string page)
	{
		if (page == "CLOCK" && m_iClockLight >= 0)
		{
			if (!m_bInstrumentPower) return 128;
			return Math.Round(12.75 * (10 - m_iClockLight));
		}
		if (m_iDialLight < 0) return 0;
		switch (page)
		{
			case "AIRSPEED":
			case "ALTIMETER":
			case "STANDBY":
			case "AOA":
			case "VSI":
			case "FUEL":
			case "HYDRAULIC_GROUP":
				if (!m_bInstrumentPower) return 115;
				return 100 - 10 * m_iDialLight;
		}
		return 0;
	}

	bool HasPoint()
	{
		ISA_FC_Avionics nav = m_Keypad.m_Nav;
		return nav.m_bNav && nav.m_iPoint > 0 && nav.m_iPoint < nav.m_aPoints.Count() && nav.Point() != vector.Zero;
	}

	// Sample independently of cockpit visibility. Only the signs of the horizontal projections matter.
	void UpdateNavigation(ISA_FC_State state, bool main)
	{
		if (m_aDisplays.IsEmpty() || !main || !m_bLocalMfd || !m_bAutoSequence || m_iSteering != 10 || state.m_bOnGround || !HasPoint())
		{
			m_iTrackedPoint = 0;
			return;
		}
		ISA_FC_Avionics nav = m_Keypad.m_Nav;
		vector delta = nav.Point() - state.m_vPosition;
		delta[1] = 0;
		vector axis = state.m_vForward;
		axis[1] = 0;
		float along = vector.Dot(axis, delta);
		if (m_iTrackedPoint == nav.m_iPoint && m_vTrackedPosition == nav.Point() && m_fPreviousAlong > 0 && along <= 0
			&& delta.LengthSq() <= 3704.0 * 3704.0 && vector.Dot(axis, state.m_vVelocity) > 0)
		{
			nav.StepPoint(1);
			m_iTrackedPoint = 0;
			return;
		}
		m_iTrackedPoint = nav.m_iPoint;
		m_vTrackedPosition = nav.Point();
		m_fPreviousAlong = along;
	}

	float Reference(ISA_FC_State state)
	{
		if (m_iSteering == 3) return m_Keypad.m_Nav.m_iHeadingBug;
		if (m_iSteering == 8) return m_Keypad.m_Nav.m_iCourse;
		if (!HasPoint()) return -1;
		vector delta = m_Keypad.m_Nav.Point() - state.m_vPosition;
		delta[1] = 0;
		if (delta.LengthSq() <= 1) return -1;
		return ISA_FC_Math.Heading(delta);
	}

	float Brightness(ISA_FC_Display display)
	{
		if (!display.m_bPowered)
			return 0;
		return display.m_iBrightness * m_iBrightness * 0.01 * m_fDisplayLimit;
	}

	float Contrast(ISA_FC_Display display)
	{
		return Math.Clamp((display.m_iContrast + m_iContrast - 5) * 0.1, 0, 1);
	}

	float Timer(float now)
	{
		if (m_iTimer == 1)
			return Math.Max(0, now - m_fStart);
		return m_fHeld;
	}

	// The simulation tracks total fuel only. Never substitute that value for a tank quantity.
	string FuelReading(ISA_FC_State state)
	{
		if (m_iFuelIndication == 0) return "6000 LB";
		if (m_iFuelIndication < 0) return string.Format("%1 KG", Math.Round(state.m_fFuel));
		return string.Format("%1 LB", Math.Round(state.m_fFuel * 2.20462));
	}

	string FuelSelector()
	{
		switch (m_iFuelIndication)
		{
			case 0: return "BIT";
			case 1: return "FEED";
			case 2: return "INTL WING";
			case 3: return "TANK 1";
			case 4: return "EXT WING";
			case 5: return "EXT CTR";
			case 6: return "CONF TANK";
		}
		return "";
	}

	void ToggleScope()
	{
		if (m_Scope || !m_bBus || !Screen(2) || !Screen(2).m_bPowered)
		{
			m_Scope = null;
			return;
		}
		// Same defaults as a standard Flight Core air-search set.
		ISA_FC_RadarData profile = new ISA_FC_RadarData();
		profile.m_fDetectRange = 40;
		profile.m_fLookDown = 0.75;
		profile.m_fGimbal = 60;
		profile.m_fScanSpeed = 60;
		profile.m_fClutterSpeed = 71;
		profile.m_iTracks = 10;
		profile.m_fTrackMemory = 13;
		m_Scope = new ISA_FC_Radar(profile);
		if (!m_ScopeSensor)
		{
			m_ScopeSensor = new ISA_FC_Sensor();
			m_aScopeReturns = {};
		}
	}

	protected void SetDisplaySwitch(ISA_FC_Switches keys, string id, int value)
	{
		if (keys.Find(id) < 0) return;
		keys.Follow(id, value);
		Worked(id, value, ISA_FC_Sensor.Now());
	}

	protected bool m_bDisplaySupply;

	protected void RestoreLight(ISA_FC_Switches keys, string id)
	{
		int index = keys.Find(id);
		if (index < 0 || keys.State(id, -1) != 0) return;
		SetDisplaySwitch(keys, id, Math.MaxInt(1, keys.Initial(index)));
	}

	// Supply is the generator bus, independent of each seat's display switches.
	void DisplaySupply(ISA_FC_Switches keys, bool supplied, bool restore = false)
	{
		if (!supplied)
		{
			m_bDisplaySupply = false;
			m_Scope = null;
			return;
		}
		if (!keys || (m_bDisplaySupply && !restore)) return;
		m_bDisplaySupply = true;
		SetDisplaySwitch(keys, "MFD", 1);
		SetDisplaySwitch(keys, "UFC", 1);
		SetDisplaySwitch(keys, "MMC", 1);
		RestoreLight(keys, "FC_HUD_BRT");
		RestoreLight(keys, "FC_UFC_BRT");
		RestoreLight(keys, "FC_DISP_BRT");
		RestoreLight(keys, "FC_PANEL_BRT");
		RestoreLight(keys, "FC_CONSOLE_BRT");
		for (int i = 1; i <= m_aDisplays.Count(); i++)
		{
			string id = "FC_D" + i.ToString();
			SetDisplaySwitch(keys, id + "_ON", 1);
			RestoreLight(keys, id + "_BRT");
			Screen(i).m_bEnabled = true;
		}
	}

	void ToggleDisplays(ISA_FC_Switches keys)
	{
		if (m_bRear && keys.Find("FC_REPEATER") >= 0)
		{
			Worked("FC_REPEATER", 0, ISA_FC_Sensor.Now());
			return;
		}
		bool enabled = false;
		foreach (ISA_FC_Display d : m_aDisplays)
			if (d.m_bEnabled) enabled = true;
		int setting = 1;
		if (enabled && m_bLocalMfd) setting = 0;
		SetDisplaySwitch(keys, "MFD", setting);
		if (setting == 1)
			for (int i = 1; i <= m_aDisplays.Count(); i++)
				SetDisplaySwitch(keys, "FC_D" + i.ToString() + "_ON", 1);
	}

	void DimDisplays(ISA_FC_Switches keys, int way)
	{
		for (int i = 1; i <= m_aDisplays.Count(); i++)
		{
			string id = "FC_D" + i.ToString() + "_BRT";
			SetDisplaySwitch(keys, id, Math.ClampInt(keys.State(id, 10) + way, 0, 10));
		}
	}

	void PageKeys(int arrows)
	{
		int pressed = arrows & ~m_iArrowKeys;
		m_iArrowKeys = arrows;
		if (m_Scope || !m_bBus || !pressed) return;
		if (m_aDisplays.Count() == 2)
		{
			if (m_bRear && (pressed & 4)) m_bFlightData = !m_bFlightData;
			if (m_bRear && (pressed & 8)) m_bCompact = !m_bCompact;
			return;
		}
		for (int i = 0; i < m_aDisplays.Count(); i++)
			if ((pressed & (1 << i)) && m_aDisplays[i].m_bPowered) m_aDisplays[i].Next();
	}

	void TwinKeys(InputManager input, ISA_FC_Switches keys, ISA_FC_AircraftComponent plane, float dt)
	{
		input.ActivateContext("ISA_FC_TwinPanelContext");
		if (input.GetActionTriggered("ISA_FC_DisplayPower")) ToggleDisplays(keys);
		if (input.GetActionTriggered("ISA_FC_DisplayDim")) DimDisplays(keys, -1);
		if (input.GetActionTriggered("ISA_FC_DisplayBright")) DimDisplays(keys, 1);
		if (!m_bBus || !m_bLocalMfd || !Screen(2) || !Screen(2).m_bPowered)
			m_Scope = null;
		else if (input.GetActionTriggered("ISA_FC_AirScope"))
			ToggleScope();
		int arrows;
		if (input.GetActionValue("ISA_FC_CursorLeft") > 0.5) arrows |= 1;
		if (input.GetActionValue("ISA_FC_CursorRight") > 0.5) arrows |= 2;
		if (input.GetActionValue("ISA_FC_CursorDown") > 0.5) arrows |= 4;
		if (input.GetActionValue("ISA_FC_CursorUp") > 0.5) arrows |= 8;
		PageKeys(arrows);
		if (!m_Scope) return;

		if (input.GetActionTriggered("ISA_FC_RadarMode"))
		{
			if (m_Scope.m_eMode == ISA_FC_ERadar.RWS) m_Scope.SetMode(ISA_FC_ERadar.TWS);
			else m_Scope.SetMode(ISA_FC_ERadar.RWS);
		}
		if (input.GetActionTriggered("ISA_FC_ScopeUp")) m_Scope.StepScale(1);
		if (input.GetActionTriggered("ISA_FC_ScopeDown")) m_Scope.StepScale(-1);
		if (input.GetActionTriggered("ISA_FC_Azimuth")) m_Scope.CycleAzimuth();
		if (input.GetActionTriggered("ISA_FC_Bars")) m_Scope.CycleBars();
		m_Scope.Tilt(input.GetActionValue("ISA_FC_AntennaUp") - input.GetActionValue("ISA_FC_AntennaDown"), dt);
		float x = input.GetActionValue("ISA_FC_CursorRight") - input.GetActionValue("ISA_FC_CursorLeft");
		float y = input.GetActionValue("ISA_FC_CursorUp") - input.GetActionValue("ISA_FC_CursorDown");
		m_Scope.Slew(x, y, dt);
		ISA_FC_State state = plane.GetState();
		if (m_ScopeSensor.Look(plane.GetOwner(), state, dt, m_aScopeReturns))
			foreach (ISA_FC_Target seen : m_aScopeReturns)
				ISA_FC_Contacts.Put(seen.m_Id, seen.m_vPosition, seen.m_vVelocity, seen.m_vForward, seen.m_iFlags);
		ISA_FC_Contacts.Prune();
		m_Scope.Update(state, dt, true);
		if (input.GetActionTriggered("ISA_FC_Designate")) m_Scope.Designate();
		if (input.GetActionTriggered("ISA_FC_Reject")) m_Scope.Reject();
		bool step = input.GetActionValue("ISA_FC_TargetStep") > 0.5;
		if (step && !m_bStepHeld) m_Scope.Step();
		m_bStepHeld = step;
	}

	void Restore(array<ref ISA_FC_SwitchData> controls, array<int> values)
	{
		for (int i = 0; i < controls.Count() && i < values.Count(); i++)
		{
			if (controls[i].m_sId == "FC_PANEL_BRT") m_iPanelMax = Math.MaxInt(1, controls[i].m_iPositions - 1);
			if (controls[i].m_iKind != ISA_FC_ESwitch.BUTTON)
				Worked(controls[i].m_sId, values[i], 0);
		}
	}

	void Follow(ISA_FC_Switches keys)
	{
		ISA_FC_Avionics nav = m_Keypad.m_Nav;
		if (m_iFuelIndication == 0 && keys.State("FC_FUEL_IND", 1) != 0) m_iFuelIndication = 1;
		keys.Follow("FC_QNH", Math.ClampInt(nav.m_iBaro - 2500, 0, 700));
		keys.Follow("FC_HDG", nav.m_iHeadingBug);
		keys.Follow("FC_CRS", nav.m_iCourse);
		keys.Follow("FC_BINGO", Math.ClampInt(Math.Round(nav.m_iBingo / 100.0), 0, 200));
		keys.Follow("FC_COM1", Math.ClampInt(nav.m_iUhf - 1, 0, 19));
		keys.Follow("FC_COM2", Math.ClampInt(nav.m_iVhf - 1, 0, 19));
	}

	void Worked(string id, int value, float now)
	{
		ISA_FC_Avionics nav = m_Keypad.m_Nav;
		if (id.IndexOf("FC_KEY_") == 0)
		{
			if (!m_Keypad.Active())
				return;
			string key = id.Substring(7, id.Length() - 7);
			if (key == "S8" && !m_Keypad.m_bSummary)
				Worked("FC_CLOCK", 0, now);
			else if (key == "IP" && Screen(2))
				Screen(2).m_sPage = "HSI";
			m_Keypad.Press(key);
			return;
		}
		switch (id)
		{
			case "FC_QNH": nav.m_iBaro = 2500 + Math.ClampInt(value, 0, 700); return;
			case "FC_BARO": nav.m_iBaro = 2800 + Math.ClampInt(value, 0, 300); return;
			case "FC_STBY_CAGE": nav.m_bStandbyCaged = value > 0; return;
			case "FC_STBY_TRIM": nav.m_iStandbyTrim = Math.ClampInt(value, 0, 40) - 20; return;
			case "FC_HDG": nav.m_iHeadingBug = Math.ClampInt(value, 0, 359); return;
			case "FC_CRS": nav.m_iCourse = Math.ClampInt(value, 0, 359); return;
			case "FC_BINGO": nav.m_iBingo = Math.ClampInt(value, 0, 200) * 100; return;
			case "FC_COM1": nav.m_iUhf = Math.ClampInt(value + 1, 1, 20); return;
			case "FC_COM2": nav.m_iVhf = Math.ClampInt(value + 1, 1, 20); return;
			case "FC_FUEL_IND": m_iFuelIndication = Math.ClampInt(value, 0, 6); return;
			case "FC_PANEL_BRT":
				m_iDialLight = Math.ClampInt(Math.Round(10.0 * value / m_iPanelMax), 0, 10);
				m_iClockLight = m_iDialLight;
				return;
			case "FC_WARN_BRT": m_iCautionLight = Math.ClampInt(value, 0, 10); return;
			case "FC_DIAL_BRT": m_iDialLight = Math.ClampInt(value, 0, 10); return;
			case "FC_CLOCK_BRT": m_iClockLight = Math.ClampInt(value, 0, 10); return;
			case "FC_UFC_BRT": m_Keypad.m_iBrightness = Math.ClampInt(value, 0, 10); return;
			case "UFC": m_Keypad.m_bEnabled = value > 0; m_Keypad.Power(m_Keypad.m_bMain); return;
			case "MFD": m_bLocalMfd = value > 0; return;
			case "FC_DISP_BRT": m_iBrightness = Math.ClampInt(value, 0, 10); return;
			case "FC_DISP_CON": m_iContrast = Math.ClampInt(value, 0, 10); return;
			case "FC_ACK": m_Annunciators.Acknowledge(); return;
			case "FC_DAY_DISPLAY":
				m_fDisplayLimit = 1;
				if (value == 0) m_fDisplayLimit = 0.35;
				return;
			case "FC_LAMP_TEST": m_Annunciators.m_bTest = value > 0; return;
			case "FC_DISP_TEST":
				if (m_bBus) m_fTestUntil = now + 3;
				return;
			case "FC_NAV":
				if (Screen(2) && Screen(2).m_bPowered)
				{
					Screen(2).m_sPage = "HSI";
					m_iSteering = 10;
					m_iTrackedPoint = 0;
				}
				return;
			case "FC_INST":
				if (Screen(1) && Screen(1).m_bPowered) Screen(1).m_sPage = "ADI";
				if (Screen(2) && Screen(2).m_bPowered)
				{
					Screen(2).m_sPage = "HSI";
					m_iSteering = 9;
					m_iTrackedPoint = 0;
				}
				return;
			case "FC_REF_HDG": m_iRefHeading = Math.ClampInt(value, 0, 359); return;
			case "FC_REF_CRS": m_iRefCourse = Math.ClampInt(value, 0, 359); return;
			case "FC_UNITS": m_bMetric = !m_bMetric; return;
			case "FC_LOAD_RESET": m_bLoadSample = false; return;
			case "FC_DETAIL": m_bCompact = !m_bCompact; return;
			case "FC_FLIGHT_DATA": m_bFlightData = !m_bFlightData; return;
			case "FC_SPEED_SOURCE": m_bIndicated = !m_bIndicated; return;
			case "FC_REPEATER":
				ISA_FC_Display repeater = Screen(2);
				if (repeater)
				{
					repeater.m_bEnabled = !repeater.m_bEnabled;
					repeater.Power(m_bBus);
				}
				return;
			case "FC_TIME_RESET":
				m_iTimer = 0;
				m_fHeld = 0;
				return;
			case "FC_TIME":
				if (!m_bBus) return;
				if (m_iTimer == 1)
				{
					m_fHeld = Timer(now);
					m_iTimer = 2;
				}
				else
				{
					m_fStart = now - m_fHeld;
					m_iTimer = 1;
				}
				return;
			case "FC_CLOCK":
				if (m_iTimer == 0) m_fStart = now;
				else if (m_iTimer == 1) m_fHeld = Timer(now);
				else m_fHeld = 0;
				m_iTimer = (m_iTimer + 1) % 3;
				return;
		}
		if (id.Length() < 7 || id.IndexOf("FC_D") != 0 || id.Substring(5, 1) != "_")
			return;
		ISA_FC_Display d = Screen(id.Substring(4, 1).ToInt());
		if (!d)
			return;
		string command = id.Substring(6, id.Length() - 6);
		switch (command)
		{
			case "ON": d.m_bEnabled = value > 0; d.Power(m_bBus); return;
			case "BRT": d.m_iBrightness = Math.ClampInt(value, 0, 10); return;
			case "CON": d.m_iContrast = Math.ClampInt(value, 0, 10); return;
			case "TEST":
				if (d.m_bPowered) d.m_fTestUntil = now + 3;
				return;
		}
		if (!d.m_bPowered)
			return;
		int key = command.ToInt();
		if (d.m_sPage == "HSI")
		{
			if (key == 3 || key == 8 || key == 10)
			{
				m_iSteering = key;
				m_iTrackedPoint = 0;
			}
			if (key == 18)
			{
				m_bAutoSequence = !m_bAutoSequence;
				m_iTrackedPoint = 0;
			}
			if (key == 1 && m_iSteering == 3) nav.m_iHeadingBug = (nav.m_iHeadingBug + 1) % 360;
			if (key == 2 && m_iSteering == 3) nav.m_iHeadingBug = (nav.m_iHeadingBug + 359) % 360;
			if (key == 14 && m_iSteering != 10) nav.m_iCourse = (nav.m_iCourse + 359) % 360;
			if (key == 15 && m_iSteering != 10) nav.m_iCourse = (nav.m_iCourse + 1) % 360;
		}
		d.Button(key);
	}
}

//! Exercise seat-local display state without a player or a network session.
class ISA_FC_StationTests
{
	int m_iChecked;
	int m_iFailed;

	protected void Check(bool ok, string label)
	{
		m_iChecked++;
		if (!ok)
		{
			m_iFailed++;
			PrintFormat("ISA_FC_STATION failed %1", label);
		}
	}

	protected void Display(ISA_FC_DisplayStation station, int number)
	{
		ISA_FC_Display d = station.Screen(number);
		string prefix = string.Format("FC_D%1_", number);
		Check(d.m_bPowered && d.m_sPage == "MENU1", prefix + "power");
		station.Worked(prefix + "1", 0, 1);
		Check(d.m_sPage == "ADI", prefix + "attitude");
		station.Worked(prefix + "5", 0, 1);
		Check(d.m_bEgi, prefix + "reference");
		station.Worked(prefix + "11", 0, 1);
		station.Worked(prefix + "3", 0, 1);
		Check(d.m_sPage == "HSI", prefix + "navigation");
		station.Worked(prefix + "3", 0, 1);
		station.Worked(prefix + "2", 0, 1);
		station.Worked(prefix + "14", 0, 1);
		Check(station.m_Keypad.m_Nav.m_iHeadingBug == 359 && station.m_Keypad.m_Nav.m_iCourse == 359, prefix + "wrap down");
		station.Worked(prefix + "1", 0, 1);
		station.Worked(prefix + "15", 0, 1);
		Check(station.m_Keypad.m_Nav.m_iHeadingBug == 0 && station.m_Keypad.m_Nav.m_iCourse == 0, prefix + "wrap up");
		for (int i = 0; i < 6; i++)
			station.Worked(prefix + "16", 0, 1);
		Check(d.m_iRange == 4, prefix + "maximum range");
		station.Worked(prefix + "17", 0, 1);
		Check(d.m_iRange == 3, prefix + "decrease range");
		station.Worked(prefix + "11", 0, 2);
		station.Worked(prefix + "18", 0, 2);
		Check(d.m_sPage == "ENG", prefix + "engines");
		station.Worked(prefix + "11", 0, 2);
		station.Worked(prefix + "17", 0, 2);
		Check(d.m_sPage == "HUD", prefix + "repeater");
		station.Worked(prefix + "11", 0, 2);
		station.Worked(prefix + "6", 0, 2);
		station.Worked(prefix + "1", 0, 2);
		station.Worked(prefix + "17", 0, 2);
		Check(d.m_bProgram && d.m_aSequence[0] == "HUD" && d.Menu(), prefix + "program");
		station.Worked(prefix + "12", 0, 2);
		Check(!d.m_bProgram && d.m_sPage == "HUD", prefix + "recall");
		station.Worked(prefix + "12", 0, 2);
		Check(d.m_sPage == "HSI", prefix + "cycle");
		station.Worked(prefix + "11", 0, 3);
		station.Worked(prefix + "11", 0, 3);
		station.Worked(prefix + "3", 0, 3);
		Check(d.m_sPage == "CLOCK", prefix + "second menu");
		for (int j = 0; j < 3; j++)
			station.Worked(prefix + "11", 0, 3);
		station.Worked(prefix + "18", 0, 3);
		Check(d.m_sPage == "STBY", prefix + "third menu");
		station.Worked(prefix + "BRT", 4, 4);
		station.Worked(prefix + "CON", 1, 4);
		Check(Math.AbsFloat(station.Brightness(d) - 0.4) < 0.001 && Math.AbsFloat(station.Contrast(d) - 0.1) < 0.001, prefix + "tuning");
		station.Worked(prefix + "TEST", 0, 4);
		Check(d.m_fTestUntil == 7, prefix + "test");
		station.Worked(prefix + "ON", 0, 5);
		station.Worked(prefix + "11", 0, 5);
		Check(!d.m_bPowered && d.m_fTestUntil == 0 && station.Brightness(d) == 0 && d.m_sPage == "STBY", prefix + "off");
		station.Worked(prefix + "ON", 1, 6);
		Check(d.m_bPowered && d.m_sPage == "MENU1" && d.m_iBrightness == 4, prefix + "restart");
	}

	protected void Enter(ISA_FC_DisplayStation station, int field, string text)
	{
		station.Worked("FC_KEY_S" + field.ToString(), 0, 0);
		for (int i = 0; i < text.Length(); i++)
		{
			string digit = text.Substring(i, 1);
			if (digit == ".") digit = "DOT";
			station.Worked("FC_KEY_" + digit, 0, 0);
		}
		station.Worked("FC_KEY_DATA", 0, 0);
	}

	protected void CheckKeypad()
	{
		ISA_FC_DisplayStation station = new ISA_FC_DisplayStation(3, false);
		ISA_FC_DisplayStation passenger = new ISA_FC_DisplayStation(4, true);
		station.Power(true);
		ISA_FC_FlightKeypad pad = station.m_Keypad;
		ISA_FC_Avionics nav = pad.m_Nav;
		Enter(station, 0, "190");
		Check(nav.m_iHeadingBug == 0 && pad.m_sEntry.IsEmpty(), "inoperative keypad");
		pad.Power(true);
		Enter(station, 0, "190");
		Check(!pad.m_bError && nav.m_iHeadingBug == 190, "heading entry");
		Enter(station, 0, "361");
		Check(pad.m_bError && nav.m_iHeadingBug == 190 && pad.Value(9, 0) == "ERR", "heading rejected");
		Enter(station, 1, "360");
		Check(!pad.m_bError && nav.m_iCourse == 0, "course wrap");
		Enter(station, 2, "30.02");
		Check(nav.m_iBaro == 3002 && pad.Value(2, 0) == "30.02", "decimal pressure");
		Enter(station, 2, "29.9");
		Check(nav.m_iBaro == 2990 && !pad.m_bError, "tenths");
		Enter(station, 2, "3200");
		Check(nav.m_iBaro == 3200 && !pad.m_bError, "upper pressure");
		Enter(station, 2, "32.01");
		Check(nav.m_iBaro == 3200 && pad.m_bError, "high pressure rejected");
		Enter(station, 2, "25");
		Check(nav.m_iBaro == 2500 && !pad.m_bError, "lower pressure");
		Enter(station, 2, "24.99");
		Check(nav.m_iBaro == 2500 && pad.m_bError, "low pressure rejected");
		Enter(station, 2, "29.921");
		Check(nav.m_iBaro == 2500 && pad.m_bError, "excess decimals");
		Enter(station, 3, "19999");
		Check(nav.m_iBingo == 19999 && !pad.m_bError, "fuel setting");
		Enter(station, 3, "20001");
		Check(nav.m_iBingo == 19999 && pad.m_bError, "fuel overrange");
		Enter(station, 4, "26");
		Check(pad.m_bError && nav.m_iPoint == 1, "missing waypoint");
		pad.m_vPosition = Vector(50, 1500, 100);
		station.Worked("FC_KEY_MARK", 0, 0);
		Enter(station, 4, "26");
		Check(!pad.m_bError && nav.m_iPoint == 26 && nav.m_aPoints[26] == pad.m_vPosition, "local mark");
		Enter(station, 5, "20");
		Enter(station, 6, "17");
		Check(nav.m_iUhf == 20 && nav.m_iVhf == 17, "presets");
		Enter(station, 6, "21");
		Check(nav.m_iVhf == 17 && pad.m_bError, "preset rejected");
		Enter(station, 7, "110.35");
		Check(nav.m_iIls == 11035 && !pad.m_bError, "frequency");
		Enter(station, 7, "11036");
		Check(nav.m_iIls == 11035 && pad.m_bError, "frequency step");
		station.Worked("FC_KEY_CLR", 0, 0);
		Check(!pad.m_bError && pad.m_sEntry == "1103", "backspace");
		station.Worked("FC_KEY_SHF", 0, 0);
		station.Worked("FC_KEY_CLR", 0, 0);
		Check(pad.m_sEntry.IsEmpty(), "clear entry");
		station.Worked("FC_KEY_S8", 0, 3);
		Check(station.Timer(10) == 7 && pad.Value(8, 67) == "01:07", "keypad timer");
		station.Worked("FC_KEY_DATA", 0, 10);
		station.Worked("FC_KEY_S1", 0, 10);
		station.Worked("FC_KEY_S2", 0, 10);
		Check(pad.m_bSummary && pad.m_bArrival && pad.m_iSpeed == 2, "summary options");
		station.Worked("FC_KEY_MENU", 0, 10);
		Check(!pad.m_bSummary, "leave summary");
		station.Worked("FC_KEY_9", 0, 11);
		station.Worked("UFC", 0, 11);
		Check(!pad.Active() && pad.m_sEntry.IsEmpty() && !pad.m_bShift && !pad.m_bError, "power loss resets edits");
		passenger.m_Keypad.Power(true);
		Enter(passenger, 2, "29.82");
		Check(nav.m_iBaro == 2500 && passenger.m_Keypad.m_Nav.m_iBaro == 2982 && passenger.m_Keypad.m_Nav.m_aPoints[26] == vector.Zero, "isolated instruments");
	}

	protected void CheckBindings()
	{
		ISA_FC_CockpitData panel = new ISA_FC_CockpitData();
		panel.m_aSwitches = {};
		array<string> ids = {"FC_QNH", "FC_ENGINE_L", "FC_CLOCK", "FC_KEY_MARK", "FC_STBY_CAGE", "FC_UFC_BRT", "FC_ACK", "FC_LAMP_TEST", "FC_HDG", "AP_OFF", "HOOK", "MFD"};
		foreach (string id : ids)
		{
			ISA_FC_SwitchData control = new ISA_FC_SwitchData();
			control.m_sId = id;
			panel.m_aSwitches.Insert(control);
		}
		ISA_FC_PanelBindings front = new ISA_FC_PanelBindings(panel, false);
		ISA_FC_PanelBindings rear = new ISA_FC_PanelBindings(panel, true);
		Check(front.m_aEntries.Count() == 14 && rear.m_aEntries.Count() == 9, "seat actions");
		foreach (ISA_FC_PanelBinding key : rear.m_aEntries)
		{
			Check(key.m_iIndex != 1 && key.m_iIndex < 8, "rear action isolation");
			Check(key.Step(true, 1) && !key.Step(true, 1.2) && key.Step(true, 1.4) == (key.m_iWay != 0)
				&& !key.Step(true, 1.42) && !key.Step(false, 1.43) && key.Step(true, 1.44), "knob repeat and button edge");
		}
		Check(front.m_aEntries[0].m_sAction == "ISA_FC_BaroUp" && front.m_aEntries[0].m_iWay == 1
			&& front.m_aEntries[1].m_sAction == "ISA_FC_BaroDown" && front.m_aEntries[1].m_iWay == -1, "pressure directions");
		Check(front.m_aEntries[2].m_sAction == "ISA_FC_EngineLeft" && front.m_aEntries[2].m_iWay == 0, "engine switch");
	}

	protected void CheckSequence()
	{
		ISA_FC_DisplayStation seat = new ISA_FC_DisplayStation(3, false);
		ISA_FC_DisplayStation rear = new ISA_FC_DisplayStation(4, true);
		ISA_FC_Avionics nav = seat.m_Keypad.m_Nav;
		ISA_FC_State state = new ISA_FC_State();
		seat.Power(true);
		rear.Power(true);
		seat.Worked("FC_D1_3", 0, 1);
		seat.Worked("FC_D2_3", 0, 1);
		rear.Worked("FC_D4_3", 0, 1);
		Check(!seat.HasPoint() && seat.Reference(state) < 0, "missing waypoint");
		nav.m_aPoints[1] = Vector(100, 0, 100);
		nav.m_aPoints[5] = Vector(100, 0, 200);
		state.m_vPosition = Vector(100, 8000, 90);
		state.m_vVelocity = Vector(0, 0, 150);
		Check(seat.HasPoint() && seat.Reference(state) == 0, "north bearing");
		seat.UpdateNavigation(state, true);
		state.m_vPosition = Vector(100, 8000, 100);
		Check(seat.Reference(state) < 0, "overhead bearing");
		seat.UpdateNavigation(state, true);
		Check(nav.m_iPoint == 5 && rear.m_Keypad.m_Nav.m_iPoint == 1, "high crossing skips missing fixes");
		state.m_vPosition = Vector(100, 8000, 210);
		seat.UpdateNavigation(state, true);
		Check(nav.m_iPoint == 5, "no double step");
		seat.Worked("FC_D1_18", 0, 2);
		Check(!seat.m_bAutoSequence && rear.m_bAutoSequence, "independent sequencing switch");
		state.m_vPosition = Vector(100, 0, 190);
		seat.UpdateNavigation(state, true);
		seat.Worked("FC_D2_18", 0, 3);
		state.m_vPosition = Vector(100, 0, 210);
		seat.UpdateNavigation(state, true);
		Check(seat.m_bAutoSequence && nav.m_iPoint == 5, "no stale crossing after AUTO");
		seat.Worked("FC_D1_1", 0, 3);
		seat.Worked("FC_D1_14", 0, 3);
		Check(nav.m_iHeadingBug == 0 && nav.m_iCourse == 0, "NAV protects manual settings");
		seat.Worked("FC_D1_3", 0, 3);
		seat.Worked("FC_D2_2", 0, 3);
		Check(seat.Reference(state) == 359 && rear.m_iSteering == 10, "seat wide HDG");
		seat.Worked("FC_D2_8", 0, 3);
		seat.Worked("FC_D1_1", 0, 3);
		seat.Worked("FC_D1_15", 0, 3);
		Check(seat.Reference(state) == 1 && nav.m_iHeadingBug == 359, "ground track course");
		seat.Worked("FC_NAV", 0, 3);
		Check(seat.m_iSteering == 10 && seat.Screen(2).m_sPage == "HSI", "NAV shortcut");
		for (int i = 0; i < 9; i++)
		{
			nav.m_iPoint = 5;
			state.m_vVelocity = Vector(0, 0, 150);
			state.m_vPosition = Vector(100, 5000, 190);
			seat.UpdateNavigation(state, true);
			state.m_vPosition = Vector(100, 5000, 210);
			if (i == 0) state.m_bOnGround = true;
			if (i == 1) state.m_vPosition = Vector(3805, 5000, 200);
			if (i == 2) state.m_vVelocity = Vector(0, 0, -20);
			if (i == 3) nav.m_bNav = false;
			if (i == 4) seat.Worked("FC_D1_8", 0, 4);
			if (i == 5) nav.m_aPoints[5] = Vector(100, 0, 205);
			if (i == 6) nav.m_iPoint = 1;
			if (i == 8) state.m_vPosition = Vector(3804, 5000, 200);
			seat.UpdateNavigation(state, i != 7);
			int expected = 5;
			if (i == 6 || i == 8) expected = 1;
			Check(nav.m_iPoint == expected, string.Format("sequence gate %1", i));
			nav.m_bNav = true;
			state.m_bOnGround = false;
			nav.m_aPoints[5] = Vector(100, 0, 200);
			seat.Worked("FC_D1_10", 0, 4);
		}
	}

	void Run()
	{
		CheckBindings();
		CheckSequence();
		CheckKeypad();
		ISA_FC_Display hsi = new ISA_FC_Display();
		vector east = Vector(9260, 3500, 0);
		vector mark = hsi.Waypoint(east, 0);
		Check(Math.AbsFloat(mark[0] - 52.5) < 0.01 && mark[1] == 0 && mark[2] == 5, "HSI horizontal distance");
		mark = hsi.Waypoint(east, 90);
		Check(Math.AbsFloat(mark[0]) < 0.01 && Math.AbsFloat(mark[1] + 52.5) < 0.01, "HSI rotation");
		hsi.Power(true);
		hsi.Button(3);
		hsi.Button(16);
		mark = hsi.Waypoint(east, 90);
		Check(hsi.RangeNm() == 20 && Math.AbsFloat(mark[1] + 26.25) < 0.01, "HSI scale");
		mark = hsi.Waypoint(Vector(0, 0, -92600), 0);
		Check(mark[2] == 50 && Math.AbsFloat(mark[1] - 105) < 0.01, "HSI edge");
		Check(hsi.Waypoint(vector.Zero, 90) == vector.Zero, "HSI overhead");
		ISA_FC_DisplayStation pilot = new ISA_FC_DisplayStation(3, false);
		ISA_FC_DisplayStation rear = new ISA_FC_DisplayStation(4, true);
		Check(!pilot.Screen(0) && !pilot.Screen(4) && !rear.Screen(5), "station bounds");
		pilot.Power(true);
		rear.Power(true);
		for (int i = 1; i <= 3; i++)
			Display(pilot, i);
		Check(rear.Screen(1).m_iBrightness == 10 && rear.Screen(1).m_aSequence[0] == "ADI", "pilot isolation");
		for (int j = 1; j <= 4; j++)
			Display(rear, j);
		pilot.Worked("FC_DISP_BRT", 5, 8);
		pilot.Worked("FC_DISP_CON", 10, 8);
		pilot.Worked("FC_DISP_TEST", 0, 8);
		Check(Math.AbsFloat(pilot.Brightness(pilot.Screen(2)) - 0.2) < 0.001 && Math.AbsFloat(pilot.Contrast(pilot.Screen(2)) - 0.6) < 0.001, "master levels");
		Check(pilot.m_fTestUntil == 11 && rear.m_fTestUntil == 0, "master test");
		pilot.Worked("FC_INST", 0, 12);
		Check(pilot.Screen(1).m_sPage == "ADI" && pilot.Screen(2).m_sPage == "HSI" && rear.Screen(1).Menu(), "front shortcut");
		rear.Worked("FC_D4_3", 0, 12);
		rear.Worked("FC_BARO", 102, 12);
		rear.Worked("FC_CLOCK", 0, 12);
		Check(rear.Screen(4).m_sPage == "HSI" && rear.m_Keypad.m_Nav.m_iBaro == 2902 && pilot.m_Keypad.m_Nav.m_iBaro == 2992, "rear independence");
		Check(rear.Timer(22) == 10 && pilot.Timer(22) == 0, "timer start");
		rear.Worked("FC_CLOCK", 0, 23);
		Check(rear.Timer(30) == 11, "timer hold");
		rear.Worked("FC_CLOCK", 0, 30);
		Check(rear.Timer(31) == 0, "timer reset");
		rear.Worked("FC_D4_ON", 0, 32);
		rear.Power(false);
		rear.Power(true);
		Check(!rear.Screen(4).m_bPowered && rear.Screen(1).m_bPowered && pilot.Screen(1).m_sPage == "ADI", "independent power cycle");
		pilot.Power(false);
		pilot.Worked("FC_DISP_TEST", 0, 33);
		Check(pilot.m_fTestUntil == 0 && !pilot.Screen(1).m_bPowered, "test without power");
		ISA_FC_State state = new ISA_FC_State();
		state.m_Twin = new ISA_FC_TwinSystems();
		state.m_Twin.m_Right.m_eEngine = ISA_FC_EEngineState.RUNNING;
		state.m_Twin.m_Right.m_fRpm = 0.7;
		pilot.UpdatePower(false, state, pilot.m_Keypad.m_Nav);
		rear.UpdatePower(false, state, null);
		Check(!pilot.m_bBus && rear.Screen(1).m_bPowered && rear.m_Keypad.Active(), "rear power independent of pilot display switch");
		rear.Worked("MFD", 0, 34);
		rear.UpdatePower(true, state, null);
		Check(!rear.Screen(1).m_bPowered && rear.m_Keypad.Active(), "local master leaves keypad on");
		rear.Worked("MFD", 1, 35);
		state.m_Twin.m_Right.m_fRpm = 0;
		rear.UpdatePower(true, state, null);
		Check(!rear.m_bBus && !rear.m_Keypad.Active(), "supply loss overrides panel switch");
		PrintFormat("ISA_FC_STATION checks=%1 failed=%2", m_iChecked, m_iFailed);
	}
}

[WorkbenchPluginAttribute(name: "ISA FC display controls check", wbModules: {"ResourceManager"})]
class ISA_FC_StationCheck : WorkbenchPlugin
{
	override void RunCommandline()
	{
		ISA_FC_StationTests tests = new ISA_FC_StationTests();
		tests.Run();
	}

	override void Run()
	{
		RunCommandline();
	}
}

// A bound action uses the same switch and callbacks as a cockpit click.
// Bind once on entering the seat, never search the whole panel each frame.
class ISA_FC_PanelBinding
{
	string m_sAction;
	int m_iIndex;
	int m_iWay;
	protected bool m_bHeld;
	protected float m_fNext;

	void ISA_FC_PanelBinding(string action, int index, int way)
	{
		m_sAction = "ISA_FC_" + action;
		m_iIndex = index;
		m_iWay = way;
	}

	// The shortcut moves the panel and console knobs with the flood light.
	// Turning a knob directly still changes only that knob.
	void LinkedLights(ISA_FC_Switches keys)
	{
		if (keys.Id(m_iIndex) == "FC_WING_POS")
		{
			keys.Follow("FC_TAIL_POS", Math.ClampInt(keys.State("FC_WING_POS", 1) + m_iWay, 0, 2));
			return;
		}
		if (m_sAction != "ISA_FC_CockpitLightUp" && m_sAction != "ISA_FC_CockpitLightDown") return;
		int panel, consoles;
		if (keys.Id(m_iIndex) == "FLOOD")
		{
			panel = keys.Find("INST_PNL");
			consoles = keys.Find("CONSOLES");
		}
		else
		{
			panel = keys.Find("FC_PANEL_BRT");
			consoles = keys.Find("FC_CONSOLE_BRT");
		}
		if (panel >= 0) keys.Work(panel, m_iWay);
		if (consoles >= 0) keys.Work(consoles, m_iWay);
	}

	bool Step(bool down, float now)
	{
		if (!down)
		{
			m_bHeld = false;
			return false;
		}
		if (m_bHeld)
		{
			if (m_iWay == 0 || now < m_fNext) return false;
			m_fNext = now + 0.06;
			return true;
		}
		m_bHeld = true;
		m_fNext = now + 0.35;
		return true;
	}
}

class ISA_FC_PanelBindings
{
	ref array<ref ISA_FC_PanelBinding> m_aEntries = {};

	protected void Knob(string action, int index)
	{
		m_aEntries.Insert(new ISA_FC_PanelBinding(action + "Up", index, 1));
		m_aEntries.Insert(new ISA_FC_PanelBinding(action + "Down", index, -1));
	}

	protected void Button(string action, int index)
	{
		m_aEntries.Insert(new ISA_FC_PanelBinding(action, index, 0));
	}

	void ISA_FC_PanelBindings(ISA_FC_CockpitData panel, bool rear)
	{
		for (int i = 0; i < panel.m_aSwitches.Count(); i++)
		{
			if (panel.m_aSwitches[i].m_bStaticOnly) continue;
			string id = panel.m_aSwitches[i].m_sId;
			switch (id)
			{
				case "FLOOD":
				case "FC_FLOOD": Knob("CockpitLight", i); break;
				case "FC_QNH":
				case "FC_BARO": Knob("Baro", i); break;
				case "FC_CLOCK": Button("Clock", i); break;
				case "FC_REF_HDG": Knob("Heading", i); break;
				case "FC_REF_CRS": Knob("Course", i); break;
				case "DED_BRT": // F-16C standby instrument, legacy switch ID
				case "FC_STBY_CAGE": Button("StandbyCage", i); break;
				case "FC_ACK": Button("CautionAck", i); break;
				case "MAL_IND":
				case "FC_LAMP_TEST": Button("LampTest", i); break;
				case "FC_KEY_MARK": Button("MarkPoint", i); break;
				case "FC_UFC_BRT": Knob("KeypadBrightness", i); break;
			}
			if (rear) continue;
			// Only the twin panel context activates these actions.
			switch (id)
			{
				case "FC_GEN_L": Button("GeneratorLeft", i); break;
				case "FC_FEED_L": Button("FuelFeedLeft", i); break;
				case "FC_GEN_R": Button("GeneratorRight", i); break;
				case "FC_FEED_R": Button("FuelFeedRight", i); break;
				case "PITCH": Knob("PitchTrim", i); break;
				case "ROLL": Knob("RollTrim", i); break;
				case "YAW": Knob("YawTrim", i); break;
				case "FC_POSITION":
				case "FC_WING_POS": Knob("PositionLight", i); break;
				case "LIGHTS": Knob("LandingLight", i); break;
				case "ANTI_COLL": Button("Beacon", i); break;
				case "WHEEL_SYM":
				case "FC_HUD_BRT": Knob("HudBrightness", i); break;
				case "BRT":
				case "FC_HUD_DAY": Knob("HudDay", i); break;
				case "MAL": Button("IndicatorLight", i); break;
				case "AOA": Knob("IndexerLight", i); break;
				case "FC_CRANK":
					Button("EngineLeft", i);
					Button("EngineRight", i);
					break;
				case "FC_ENGINE_L": Button("EngineLeft", i); break;
				case "FC_ENGINE_R": Button("EngineRight", i); break;
				case "FC_LIMIT_L": Knob("LimitLeft", i); break;
				case "FC_LIMIT_R": Knob("LimitRight", i); break;
				case "AP_OFF": Button("ApOff", i); break;
				case "HOOK": Button("Hook", i); break;
				case "FC_HDG":
				case "EHSI_HDG": Knob("Heading", i); break;
				case "FC_CRS":
				case "EHSI_CRS": Knob("Course", i); break;
				case "FC_STBY_TRIM": Knob("StandbyTrim", i); break;
				case "FC_NAV": Button("PanelNav", i); break;
				case "FC_INST": Button("PanelInst", i); break;
				case "FC_DISP_TEST": Button("PanelTest", i); break;
				case "FC_DISP_BRT": Knob("PanelBrightness", i); break;
				case "FC_D1_CON":
					if (panel.m_aSwitches[i].m_fRadius == 0) Knob("PanelContrast", i);
					break;
				case "FC_DISP_CON": Knob("PanelContrast", i); break;
			}
		}
	}
}

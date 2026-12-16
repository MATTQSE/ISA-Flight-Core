// The lamps of an aircraft, outside and inside the cockpit. What is lit outside goes with the aircraft's
// state to every machine; the cockpit's own light is only the local pilot's.

class ISA_FC_Lamp : ISA_VC_Lamp
{
	ref Color m_Color;
	float m_fStrength;
	protected float m_fLevel = 1;

	void Level(float level)
	{
		if (!m_Light || level == m_fLevel) return;
		m_fLevel = level;
		m_Light.SetColor(m_Color, m_fStrength + 4 * (level - 1));
	}
}

class ISA_FC_Lights
{
	protected static const ResourceName RED = "{6C2F1A7E9B4DD10D}Particles/Jet/ISA_FC_LampRed.ptc";
	protected static const ResourceName GREEN = "{6C2F1A7E9B4DD10E}Particles/Jet/ISA_FC_LampGreen.ptc";
	protected static const ResourceName WHITE = "{6C2F1A7E9B4DD10F}Particles/Jet/ISA_FC_LampWhite.ptc";
	protected static const ResourceName FORM = "{6C2F1A7E9B4DD110}Particles/Jet/ISA_FC_LampForm.ptc";
	protected static const ResourceName STROBE = "{6C2F1A7E9B4DD111}Particles/Jet/ISA_FC_LampStrobe.ptc";

	static const int NAV = 1;
	static const int FLASH = 2;
	static const int BEACON = 4;
	static const int FORMATION = 8;
	static const int LANDING = 16;
	static const int TAXI = 32;

	protected ref array<ref ISA_FC_Lamp> m_aNav = {};
	protected ref array<ref ISA_FC_Lamp> m_aFormation = {};
	protected ref ISA_FC_Lamp m_Beacon;
	protected ref array<ref ISA_FC_Lamp> m_aWingStrobes = {};
	protected ref ISA_FC_Lamp m_Landing;
	protected ref ISA_FC_Lamp m_Taxi;
	protected LightEntity m_Consoles;
	protected LightEntity m_ConsolesRight;
	protected LightEntity m_Panel;
	protected LightEntity m_FaceLeft;
	protected LightEntity m_FaceRight;
	protected LightEntity m_KeyLight;
	protected LightEntity m_Flood;
	protected LightEntity m_Chart;
	protected float m_fPosition = 1;
	protected float m_fTailPosition = -1;
	protected LightEntity m_Compass;
	protected LightEntity m_RedConsole;
	protected LightEntity m_RedPanel;
	protected LightEntity m_Upper;
	protected LightEntity m_IndexLight;

	protected float PositionLevel(int setting)
	{
		if (setting == 0) return 0.35;
		if (setting == 1) return 0;
		return 1;
	}

	void SetPositionSwitches(int wing, int tail, float strip)
	{
		m_fPosition = PositionLevel(wing);
		m_fTailPosition = PositionLevel(tail);
		m_fFormation = Math.Clamp(strip, 0, 1);
	}
	protected float m_fFormation = 1;
	protected ref array<ref ISA_FC_Lamp> m_aTailFlood = {};
	protected float m_fTailFlood;

	void SetTailFlood(int setting)
	{
		m_fTailFlood = Math.ClampInt(setting, 0, 2) * 0.5;
	}

	void SetLevels(float position, float formation)
	{
		m_fPosition = Math.Clamp(position, 0, 1);
		m_fFormation = Math.Clamp(formation, 0, 1);
	}
	string m_sPresentationId;
	array<ref ISA_FC_LampData> m_aLayout;
	protected bool m_bBuilt;

	//------------------------------------------------------------------------------------------------
	void Update(IEntity owner, ISA_FC_State state, int lights)
	{
		if (!m_bBuilt)
		{
			if (lights == 0 && m_fTailFlood == 0)
				return;
			Build(owner);
		}

		float time = owner.GetWorld().GetWorldTime() * 0.001;
		bool nav = (lights & NAV) != 0;
		if (nav && (lights & FLASH) != 0)
			nav = Math.Mod(time, 1.0) < 0.5;
		for (int i = 0; i < m_aNav.Count(); i++)
		{
			float brightness = m_fPosition;
			bool enabled = nav;
			if (m_fTailPosition >= 0 && i == m_aNav.Count() - 1)
			{
				brightness = m_fTailPosition;
				if (state.m_bOnGround) enabled = (lights & NAV) != 0;
			}
			m_aNav[i].Level(brightness);
			m_aNav[i].Burn(enabled && brightness > 0);
		}
		bool formation = (lights & FORMATION) != 0;
		foreach (ISA_FC_Lamp strip : m_aFormation)
		{
			strip.Level(m_fFormation);
			strip.Burn(formation);
		}
		foreach (ISA_FC_Lamp fin : m_aTailFlood)
		{
			fin.Level(m_fTailFlood);
			fin.Burn(m_fTailFlood > 0);
		}
		bool pulse = (lights & BEACON) != 0 && Math.Mod(time, 1.3) < 0.08;
		if (m_Beacon) m_Beacon.Burn(pulse);
		foreach (ISA_FC_Lamp strobe : m_aWingStrobes) strobe.Burn(pulse);
		// on the nose leg: dark while it is up
		bool down = state.m_fGear > 0.99;
		if (m_Landing)
			m_Landing.Burn(down && (lights & LANDING) != 0);
		if (m_Taxi)
			m_Taxi.Burn(down && (lights & TAXI) != 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Aim inwards so that the upper dials receive light without lighting the canopy.
	protected void FaceLighting(IEntity owner, vector right, float level)
	{
		vector left = right;
		left[0] = -left[0];
		SeatLamp(owner, m_FaceLeft, left, "0.30 -0.80 1", 0.705, 77, level, false);
		SeatLamp(owner, m_FaceRight, right, "-0.30 -0.80 1", 0.705, 77, level, false);
	}

	void SeatLighting(IEntity owner, vector eye, float consoles, float panel, float flood, ISA_FC_CockpitData layout, float chart = 0)
	{
		vector fixture = layout.m_vPanelLight;
		if (fixture == vector.Zero) fixture = eye + Vector(0.237, -0.24, 0.257);
		FaceLighting(owner, fixture, panel * 1.06);
		SeatLamp(owner, m_Panel, eye + Vector(0, -0.46, 0.38), "0 -0.30 1", 0.62, 103, panel * layout.m_fPanelLampLevel, false);
		SeatLamp(owner, m_Consoles, eye + Vector(-0.385, -0.47, 0.105), "-0.08 -1 0.58", 0.81, 107, consoles * 1.12, false);
		SeatLamp(owner, m_ConsolesRight, eye + Vector(0.385, -0.47, 0.105), "0.08 -1 0.58", 0.81, 107, consoles * 1.12, false);
		SeatLamp(owner, m_Chart, eye + Vector(0.22, -0.36, 0.15), "-0.12 -1 0.32", 0.58, 56, chart, true);
		SeatLamp(owner, m_Flood, eye + Vector(0, -0.33, 0.21), "0 -1 0.8", 0.97, 108, flood, true);
	}

	void ExtraLighting(IEntity owner, vector eye, float compass, float red, bool brightRed, float upper, float indexer)
	{
		SeatLamp(owner, m_Compass, eye + Vector(0.11, -0.32, 0.19), "0.47 -0.66 0.28", 0.54, 26, compass, false);
		SeatLamp(owner, m_RedConsole, eye + Vector(0, -0.37, 0.04), "0 -1 0.22", 0.91, 116, red, false, true);
		if (!brightRed) red = 0;
		SeatLamp(owner, m_RedPanel, eye + Vector(0, -0.23, 0.22), "0 -0.55 1", 0.76, 78, red, false, true);
		SeatLamp(owner, m_Upper, eye + Vector(0, -0.23, 0.36), "0 -0.28 1", 0.45, 54, upper, false);
		SeatLamp(owner, m_IndexLight, eye + Vector(-0.14, -0.19, 0.42), "0 -0.05 1", 0.35, 18, indexer, false);
	}

	// Keep direct light inside the cockpit. Point lights also illuminate the canopy glass.
	protected void SeatLamp(IEntity owner, inout LightEntity light, vector at, vector aim, float radius, float cone, float level, bool warm, bool red = false)
	{
		if (level <= 0)
		{
			Burn(light, false);
			return;
		}
		Color colour;
		if (red) colour = new Color(1, 0.055, 0.025, 1);
		else if (warm) colour = new Color(1, 0.74, 0.52, 1);
		else colour = new Color(0.38, 0.77, 0.54, 1);
		// LV is logarithmic. Preserve fine adjustment at night and reserve headroom for daylight.
		float intensity = 1.85 + 3.35 * level;
		if (warm) intensity = 1.45 + 3.25 * level;
		if (!light)
		{
			light = LightEntity.CreateLight(LightType.SPOT, 0, radius, colour, intensity,
				owner.CoordToParent(at), owner.VectorToParent(aim.Normalized()));
			if (!light) return;
			owner.AddChild(light, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
			light.SetConeAngle(cone);
			light.SetLensFlareType(LightLensFlareType.Disabled);
		}
		light.SetColor(colour, intensity);
		Burn(light, true);
	}

	//! The original single-seat layout uses a narrower console and a closer instrument panel.
	void Cockpit(IEntity owner, float consoles, float panel, float flood)
	{
		SeatLamp(owner, m_Panel, "0 2.49 4.62", "0 -0.4 1", 0.54, 103, panel * 0.68, false);
		SeatLamp(owner, m_Consoles, "-0.34 2.43 4.36", "-0.19 -1 0.94", 0.68, 93, consoles * 0.77, false);
		SeatLamp(owner, m_ConsolesRight, "0.34 2.43 4.36", "0.19 -1 0.94", 0.68, 93, consoles * 0.77, false);
		SeatLamp(owner, m_Flood, "0 2.56 4.54", "0 -0.75 1", 0.80, 99, flood * 0.8, true);
		FaceLighting(owner, "0.213 2.697 4.49", panel * 0.68);
		SeatLamp(owner, m_KeyLight, "0 2.768 4.632", "0 -0.64 1", 0.36, 76, panel * 0.67, false);
	}

	//------------------------------------------------------------------------------------------------
	void Delete()
	{
		foreach (ISA_FC_Lamp lamp : m_aNav)
			lamp.Remove();
		foreach (ISA_FC_Lamp strip : m_aFormation)
			strip.Remove();
		m_aNav.Clear();
		m_aFormation.Clear();
		foreach (ISA_FC_Lamp fin : m_aTailFlood) fin.Remove();
		m_aTailFlood.Clear();
		m_fTailFlood = 0;
		if (m_Beacon)
			m_Beacon.Remove();
		if (m_Landing)
			m_Landing.Remove();
		if (m_Taxi)
			m_Taxi.Remove();
		foreach (ISA_FC_Lamp strobe : m_aWingStrobes) strobe.Remove();
		m_aWingStrobes.Clear();
		m_Beacon = null;
		m_Landing = null;
		m_Taxi = null;
		Remove(m_Consoles);
		Remove(m_ConsolesRight);
		Remove(m_Panel);
		Remove(m_FaceLeft);
		Remove(m_FaceRight);
		Remove(m_KeyLight);
		Remove(m_Flood);
		Remove(m_Chart);
		Remove(m_Compass);
		Remove(m_RedConsole);
		Remove(m_RedPanel);
		Remove(m_Upper);
		Remove(m_IndexLight);
		m_bBuilt = false;
	}

	//------------------------------------------------------------------------------------------------
	protected void Build(IEntity owner)
	{
		m_bBuilt = true;
		if (m_aLayout && !m_aLayout.IsEmpty())
		{
			foreach (ISA_FC_LampData light : m_aLayout)
			{
				if (light && light.m_fRadius > 0 && light.m_fIntensity > 0)
					AddLamp(owner, light);
			}
			return;
		}
		Color red = new Color(1.0, 0.03, 0.02, 1.0);
		Color green = new Color(0.03, 1.0, 0.25, 1.0);
		Color white = new Color(1.0, 0.97, 0.9, 1.0);
		Color slime = new Color(0.35, 1.0, 0.2, 1.0);

		// wing tips, intake sides and the tail; places on the F-16 model of gen_f16_exterior.py
		m_aNav.Insert(Lamp(owner, "-4.64 1.93 -0.30", red, 6.0, 4.0, RED));
		m_aNav.Insert(Lamp(owner, "4.64 1.93 -0.30", green, 6.0, 4.0, GREEN));
		m_aNav.Insert(Lamp(owner, "-0.80 1.52 3.20", red, 3.0, 2.5, RED));
		m_aNav.Insert(Lamp(owner, "0.80 1.52 3.20", green, 3.0, 2.5, GREEN));
		m_aNav.Insert(Lamp(owner, "0 4.85 -6.47", white, 4.0, 3.0, WHITE));
		// the strips used to hold station at night: wing tips and both sides of the fin
		m_aFormation.Insert(Lamp(owner, "-4.70 1.99 -1.2", slime, 1.2, 1.5, FORM));
		m_aFormation.Insert(Lamp(owner, "4.70 1.99 -1.2", slime, 1.2, 1.5, FORM));
		m_aFormation.Insert(Lamp(owner, "-0.06 4.20 -5.4", slime, 1.2, 1.5, FORM));
		m_aFormation.Insert(Lamp(owner, "0.06 4.20 -5.4", slime, 1.2, 1.5, FORM));
		m_Beacon = Lamp(owner, "0 5.27 -5.95", white, 20.0, 8.0, STROBE);
		m_Landing = Spot(owner, "0.12 0.85 3.10", "0 -0.10 1", 220, 28, 9.0);
		m_Taxi = Spot(owner, "-0.12 0.85 3.10", "0 -0.22 1", 80, 60, 7.0);
	}

	protected void AddLamp(IEntity owner, ISA_FC_LampData light)
	{
		vector at = light.m_vPosition;
		float radius = light.m_fRadius;
		float power = light.m_fIntensity;
		vector rgb = light.m_vColor;
		Color color = new Color(rgb[0], rgb[1], rgb[2], 1);
		switch (light.m_sKind)
		{
			case "NAV_RED": m_aNav.Insert(Lamp(owner, at, color, radius, power, RED)); break;
			case "NAV_GREEN": m_aNav.Insert(Lamp(owner, at, color, radius, power, GREEN)); break;
			case "NAV_WHITE": m_aNav.Insert(Lamp(owner, at, color, radius, power, WHITE)); break;
			case "FORMATION": m_aFormation.Insert(Lamp(owner, at, color, radius, power, FORM)); break;
			case "BEACON":
				ResourceName bulb = STROBE;
				if (rgb[1] < 0.1 && rgb[2] < 0.1) bulb = RED;
				if (!m_Beacon) m_Beacon = Lamp(owner, at, color, radius, power, bulb);
				else m_aWingStrobes.Insert(Lamp(owner, at, color, radius, power, bulb));
				break;
			case "TAIL_FLOOD":
				m_aTailFlood.Insert(Spot(owner, at, light.m_vDirection, radius, light.m_fCone, power, false));
				break;
			case "LANDING":
				if (!m_Landing && light.m_vDirection.LengthSq() > 0)
					m_Landing = Spot(owner, at, light.m_vDirection, radius, light.m_fCone, power);
				break;
			case "TAXI":
				if (!m_Taxi && light.m_vDirection.LengthSq() > 0)
					m_Taxi = Spot(owner, at, light.m_vDirection, radius, light.m_fCone, power);
				break;
		}
	}

	protected ISA_FC_Lamp Lamp(IEntity owner, vector at, Color color, float radius, float strength, ResourceName bulb)
	{
		ISA_FC_Lamp lamp = new ISA_FC_Lamp();
		LightEntity light = LightEntity.CreateLight(LightType.POINT, LightFlags.DIFFUSE_ONLY, radius, color, strength,
			owner.CoordToParent(at));
		if (light)
		{
			owner.AddChild(light, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
			light.SetLensFlareType(LightLensFlareType.Automatic);
			light.SetLensFlareScale(0.5);
			light.SetEnabled(false);
		}
		lamp.m_Light = light;
		lamp.m_Color = color;
		lamp.m_fStrength = strength;
		lamp.m_Bulb = ISA_FC_Effect.Spawn(owner, bulb, at);
		lamp.Burn(false);
		return lamp;
	}

	protected ISA_FC_Lamp Spot(IEntity owner, vector at, vector way, float radius, float cone, float strength, bool lens = true)
	{
		ISA_FC_Lamp lamp = new ISA_FC_Lamp();
		vector aim = owner.VectorToParent(way.Normalized());
		LightEntity light = LightEntity.CreateLight(LightType.SPOT, LightFlags.DIFFUSE_ONLY, radius,
			new Color(1.0, 0.95, 0.8, 1.0), strength, owner.CoordToParent(at), aim);
		if (light)
		{
			owner.AddChild(light, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
			light.SetConeAngle(cone);
			if (lens) light.SetLensFlareType(LightLensFlareType.Automatic);
			else light.SetLensFlareType(LightLensFlareType.Disabled);
			light.SetEnabled(false);
		}
		lamp.m_Light = light;
		lamp.m_Color = new Color(1.0, 0.95, 0.8, 1.0);
		lamp.m_fStrength = strength;
		if (lens) lamp.m_Bulb = ISA_FC_Effect.Spawn(owner, WHITE, at);
		lamp.Burn(false);
		return lamp;
	}

	protected void Burn(LightEntity light, bool lit)
	{
		if (light && light.IsEnabled() != lit)
			light.SetEnabled(lit);
	}

	protected void Remove(LightEntity light)
	{
		if (light)
			SCR_EntityHelper.DeleteEntityAndChildren(light);
	}
}

// The lamps of an aircraft, outside and inside the cockpit. What is lit outside goes with the aircraft's
// state to every machine; the cockpit's own light is only the local pilot's.

//! One outside lamp: the light it throws and the glowing bulb that is seen of it
class ISA_FC_Lamp
{
	LightEntity m_Light;
	ParticleEffectEntity m_Bulb;
	protected int m_iLit = -1;

	void Burn(bool lit)
	{
		int now = lit;
		if (now == m_iLit)
			return;
		if (m_Light && m_Light.IsEnabled() != lit)
			m_Light.SetEnabled(lit);
		// the bulb's particles may not be there yet in the first frame: then it is tried again
		if (m_Bulb && !m_Bulb.GetParticles())
			return;
		m_iLit = now;
		if (m_Bulb)
			m_Bulb.GetParticles().MultParam(-1, EmitterParam.BIRTH_RATE, now);
	}

	void Remove()
	{
		if (m_Light)
			SCR_EntityHelper.DeleteEntityAndChildren(m_Light);
		if (m_Bulb)
			SCR_EntityHelper.DeleteEntityAndChildren(m_Bulb);
		m_Light = null;
		m_Bulb = null;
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
	protected ref ISA_FC_Lamp m_Landing;
	protected ref ISA_FC_Lamp m_Taxi;
	protected LightEntity m_Consoles;
	protected LightEntity m_ConsolesRight;
	protected LightEntity m_Panel;
	protected LightEntity m_Flood;
	protected bool m_bBuilt;

	//------------------------------------------------------------------------------------------------
	void Update(IEntity owner, ISA_FC_State state, int lights)
	{
		if (!m_bBuilt)
		{
			if (lights == 0)
				return;
			Build(owner);
		}

		float time = owner.GetWorld().GetWorldTime() * 0.001;
		bool nav = (lights & NAV) != 0;
		if (nav && (lights & FLASH) != 0)
			nav = Math.Mod(time, 1.0) < 0.5;
		foreach (ISA_FC_Lamp lamp : m_aNav)
			lamp.Burn(nav);
		bool formation = (lights & FORMATION) != 0;
		foreach (ISA_FC_Lamp strip : m_aFormation)
			strip.Burn(formation);
		m_Beacon.Burn((lights & BEACON) != 0 && Math.Mod(time, 1.3) < 0.08);
		// on the nose leg: dark while it is up
		bool down = state.m_fGear > 0.99;
		m_Landing.Burn(down && (lights & LANDING) != 0);
		m_Taxi.Burn(down && (lights & TAXI) != 0);
	}

	//------------------------------------------------------------------------------------------------
	//! The cockpit's lighting knobs, each 0 to 1
	void Cockpit(IEntity owner, float consoles, float panel, float flood)
	{
		Inside(owner, m_Consoles, "-0.30 2.38 4.15", 0.45, 0.35, 0.9, 0.55, consoles);
		Inside(owner, m_ConsolesRight, "0.30 2.38 4.15", 0.45, 0.35, 0.9, 0.55, consoles);
		Inside(owner, m_Panel, "0 2.52 4.42", 0.45, 0.35, 0.9, 0.55, panel);
		Inside(owner, m_Flood, "0 2.92 4.20", 1.2, 1.0, 0.25, 0.12, flood);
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
		if (m_Beacon)
		{
			m_Beacon.Remove();
			m_Landing.Remove();
			m_Taxi.Remove();
		}
		Remove(m_Consoles);
		Remove(m_ConsolesRight);
		Remove(m_Panel);
		Remove(m_Flood);
		m_bBuilt = false;
	}

	//------------------------------------------------------------------------------------------------
	protected void Build(IEntity owner)
	{
		m_bBuilt = true;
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
		lamp.m_Bulb = ISA_FC_Effect.Spawn(owner, bulb, at);
		lamp.Burn(false);
		return lamp;
	}

	protected ISA_FC_Lamp Spot(IEntity owner, vector at, vector way, float radius, float cone, float strength)
	{
		ISA_FC_Lamp lamp = new ISA_FC_Lamp();
		vector aim = owner.VectorToParent(way.Normalized());
		LightEntity light = LightEntity.CreateLight(LightType.SPOT, LightFlags.DIFFUSE_ONLY, radius,
			new Color(1.0, 0.95, 0.8, 1.0), strength, owner.CoordToParent(at), aim);
		if (light)
		{
			owner.AddChild(light, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
			light.SetConeAngle(cone);
			light.SetLensFlareType(LightLensFlareType.Automatic);
			light.SetEnabled(false);
		}
		lamp.m_Light = light;
		lamp.m_Bulb = ISA_FC_Effect.Spawn(owner, WHITE, at);
		lamp.Burn(false);
		return lamp;
	}

	//! One lamp of the cockpit: made when first turned up
	protected void Inside(IEntity owner, inout LightEntity light, vector at, float radius, float r, float g, float b, float level)
	{
		if (level <= 0)
		{
			Burn(light, false);
			return;
		}
		if (!light)
		{
			light = LightEntity.CreateLight(LightType.POINT, LightFlags.DIFFUSE_ONLY, radius, new Color(r, g, b, 1.0), 1.0,
				owner.CoordToParent(at));
			if (!light)
				return;
			owner.AddChild(light, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
			light.SetLensFlareType(LightLensFlareType.Disabled);
		}
		light.SetColor(new Color(r, g, b, 1.0), 0.3 + level * 1.4);
		Burn(light, true);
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

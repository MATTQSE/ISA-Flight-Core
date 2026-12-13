//! The F-16's power, start and engine systems as the start-up and shutdown checklist has them (F-16 Block 50/52,
//! combatsimchecklist.net Rev 0805, for Falcon 4 / BMS). What ISA_FC_Avionics and the pilot controller already did is
//! left to them: MAIN PWR and the
//! generator, the fuel master, JFS and the throttle's cutoff stop, the fire and lamp tests, the FLCS BIT, the INS.
//! Added here:
//!   - JFS: only with FUEL MASTER on, ENG FEED not OFF and the throttle at OFF; otherwise the switch drops back
//!   - hot start: the throttle brought to IDLE below 20 % RPM lights no fire but overheats; the start is broken off and
//!     ENGINE FAULT stays until the throttle is back at OFF
//!   - ELEC SYS and SEC with main power on until the generator is online at idle; ENG CONT (new switch) SEC: SEC
//!     caution and no afterburner
//!   - EPU: ON runs it; NORM starts it by itself in flight when the generator is lost. It keeps the hydraulics and the
//!     essential power; below 80 % RPM it burns hydrazine (about 10 minutes)
//!   - ENG FEED OFF high up: flame out after 10 s
//!   - PROBE HEAT off in the air, AIR SOURCE off (EQUIP HOT on the ground, CABIN PRESS high up), OBOGS supply off
//! Runs on the pilot's machine, like the rest of the avionics (ISA_FC_Avionics holds it). Lamps that the cockpit model does not have (JFS RUN,
//! EPU RUN, the ELEC panel) are not drawn: the log tells their changes.
class ISA_FC_F16Systems
{
	static const float GENERATOR_RPM = 0.55;     // the main generator comes online (as the core has it)
	static const float LIGHT_OFF_RPM = 0.20;     // the throttle goes to IDLE from here
	static const float BLEED_RPM = 0.80;         // above this the EPU runs on the engine's air, not on hydrazine
	static const float HYDRAZINE_TIME = 600;     // [s] of hydrazine running on it alone
	static const float EPU_SPOOL = 2;            // [s] to EPU RUN
	static const float HOT_START_TIME = 4;       // [s] of rising temperature before the start is broken off
	static const float FEED_HEIGHT = 5000;       // [m] above the sea: without the boost pumps the engine starves
	static const float FEED_TIME = 10;           // [s]
	static const float CABIN_HEIGHT = 7600;      // [m] (25 000 ft)
	static const float EQUIP_TIME = 180;         // [s] running on the ground without cooling air

	bool m_bEpuRunning;
	float m_fHydrazine = 1;                      // share left
	bool m_bSec;
	bool m_bEngineFault;
	bool m_bOxygenLow;                           // OXY LOW: the supply is off and she is high enough to need it
	protected bool m_bHotStart;
	protected float m_fHotTimer;
	protected float m_fEpuSpool;
	protected float m_fFeedOff;
	protected float m_fNoCooling;
	protected bool m_bWasMainOnline;

	//------------------------------------------------------------------------------------------------
	static bool Fits(ISA_FC_AircraftComponent plane)
	{
		if (!plane || !plane.GetData())
			return false;
		return plane.GetData().m_sName.IndexOf("F-16") == 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Before the core's avionics: what the EPU and the engine do with the switches as they stand
	void Before(ISA_FC_AircraftComponent plane, ISA_FC_Switches switches, float dt)
	{
		ISA_FC_State state = plane.GetState();
		int main = switches.State("MAIN_PWR", 2);
		bool airborne = !state.m_bOnGround;
		m_bSec = switches.State("ENG_CONT", 0) == 1;

		// EPU: ON runs it; NORM only in the air, once the generator is lost; OFF never
		int epu = switches.State("EPU", 1);
		bool wanted = main > 0 && (epu == 2 || epu == 1 && airborne && state.m_fRpm < GENERATOR_RPM);
		if (m_fHydrazine <= 0 && state.m_fRpm < BLEED_RPM)
			wanted = false;
		if (wanted)
			m_fEpuSpool += dt;
		else
			m_fEpuSpool = 0;
		bool was = m_bEpuRunning;
		m_bEpuRunning = wanted && m_fEpuSpool >= EPU_SPOOL;
		if (m_bEpuRunning && state.m_fRpm < BLEED_RPM)
			m_fHydrazine = Math.Max(0, m_fHydrazine - dt / HYDRAZINE_TIME);
		state.m_bEpu = m_bEpuRunning;
		if (m_bEpuRunning != was)
			PrintFormat("[ISA_FC] EPU RUN %1, hydrazine %2 percent", m_bEpuRunning, Math.Round(m_fHydrazine * 100));

		// a hot start: no fire, only heat, then the start is broken off
		if (m_bHotStart)
		{
			m_fHotTimer += dt;
			if (state.m_eEngine != ISA_FC_EEngineState.STARTING)
				m_bHotStart = false;
			else if (m_fHotTimer >= HOT_START_TIME)
			{
				m_bHotStart = false;
				m_bEngineFault = true;
				plane.ToggleEngine();
				Print("[ISA_FC] hot start: the throttle went to IDLE below 20 % RPM. Start broken off, ENGINE FAULT");
			}
		}
		if (m_bEngineFault && state.m_eEngine == ISA_FC_EEngineState.OFF && !state.m_bThrottleIdle)
			m_bEngineFault = false;

		// ENG FEED OFF: the boost pumps are off, and high up the engine starves
		bool running = state.m_eEngine == ISA_FC_EEngineState.RUNNING;
		if (running && switches.State("ENG_FEED", 1) == 0 && state.m_vPosition[1] > FEED_HEIGHT)
			m_fFeedOff += dt;
		else
			m_fFeedOff = 0;
		if (m_fFeedOff >= FEED_TIME)
		{
			m_fFeedOff = 0;
			plane.ToggleEngine();
			Print("[ISA_FC] flame out: ENG FEED OFF above 5000 m");
		}

		m_bOxygenLow = switches.State("SUPPLY", 0) == 0 && state.m_vPosition[1] > 3000;

		// AIR SOURCE OFF or RAM: no cooling air for the avionics on the ground
		int source = switches.State("SOURCE", 1);
		if (running && state.m_bOnGround && (source == 0 || source == 3))
			m_fNoCooling += dt;
		else
			m_fNoCooling = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! After the core's avionics: with the EPU running the essential buses keep their power
	void After(ISA_FC_Avionics avionics, ISA_FC_AircraftComponent plane, ISA_FC_Switches switches)
	{
		bool online = avionics.m_bMain;
		if (m_bEpuRunning && switches.State("MAIN_PWR", 2) > 0 && !online)
		{
			avionics.m_bMain = true;
			avionics.m_bHudPower = switches.State("MMC", 1) > 0;
			avionics.m_bMfdPower = switches.State("MFD", 1) > 0;
			avionics.m_bDedPower = switches.State("UFC", 1) > 0;
		}
		if (online != m_bWasMainOnline)
			PrintFormat("[ISA_FC] main generator online %1 at %2 percent RPM", online, Math.Round(plane.GetState().m_fRpm * 100));
		m_bWasMainOnline = online;
	}

	//------------------------------------------------------------------------------------------------
	//! Cautions of these systems, added to those the avionics light
	void Cautions(ISA_FC_AircraftComponent plane, ISA_FC_Switches switches, array<string> now)
	{
		array<string> lit = {};
		ISA_FC_State state = plane.GetState();
		// on BATT the caution panel stays dark; MAIN PWR lights what is not yet running
		int main = switches.State("MAIN_PWR", 2);
		if (main < 2)
			return;
		bool airborne = !state.m_bOnGround;
		if (state.m_fRpm <= GENERATOR_RPM)
			lit.Insert("ELEC SYS");
		if (m_bSec || state.m_fRpm < GENERATOR_RPM)
			lit.Insert("SEC");
		if (m_bEngineFault)
			lit.Insert("ENGINE|FAULT");
		if (airborne && switches.State("PROBE_HEAT", 1) != 2)
			lit.Insert("PROBE HEAT");
		int source = switches.State("SOURCE", 1);
		if (m_fNoCooling >= EQUIP_TIME)
			lit.Insert("EQUIP|HOT");
		if (source != 1 && state.m_vPosition[1] > CABIN_HEIGHT)
			lit.Insert("CABIN|PRESS");
		if (state.m_eEngine == ISA_FC_EEngineState.RUNNING && switches.State("SUPPLY", 0) == 0)
			lit.Insert("OBOGS");
		foreach (string fault : lit)
		{
			if (!now.Contains(fault))
				now.Insert(fault);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! A switch is worked. \return false where the aircraft will not have it (the switch goes back)
	bool Allow(ISA_FC_AircraftComponent plane, ISA_FC_Switches switches, string id, int state)
	{
		ISA_FC_State flight = plane.GetState();
		if (id == "JFS" && state != 1 && flight.m_eEngine == ISA_FC_EEngineState.OFF)
		{
			string missing;
			if (switches.State("MASTER", 1) == 0)
				missing = "FUEL MASTER is OFF";
			else if (switches.State("ENG_FEED", 1) == 0)
				missing = "ENG FEED is OFF";
			else if (flight.m_bThrottleIdle)
				missing = "the throttle is not at OFF";
			if (!missing.IsEmpty())
			{
				PrintFormat("[ISA_FC] JFS does not start: %1", missing);
				return false;
			}
		}
		if (id == "THR_IDLE" && flight.m_eEngine == ISA_FC_EEngineState.STARTING && !flight.m_bThrottleIdle
			&& flight.m_fRpm < LIGHT_OFF_RPM)
		{
			m_bHotStart = true;
			m_fHotTimer = 0;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! After the hands have moved the throttle: on SEC the afterburner does not light
	void AfterInputs(ISA_FC_AircraftComponent plane)
	{
		if (!m_bSec)
			return;
		ISA_FC_Inputs inputs = plane.GetInputs();
		float detent = plane.GetData().m_Engine.m_fAfterburnerDetent;
		if (inputs.m_fThrottle > detent)
			inputs.m_fThrottle = detent;
	}
}

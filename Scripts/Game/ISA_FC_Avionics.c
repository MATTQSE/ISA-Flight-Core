//! A manual programme of the countermeasures dispenser: burst quantity and interval, salvo quantity and interval
class ISA_FC_Program
{
	int m_iChaffBurst;
	float m_fChaffGap;
	int m_iChaffSalvos;
	float m_fChaffRest;
	int m_iFlareBurst;
	float m_fFlareGap;
	int m_iFlareSalvos;
	float m_fFlareRest;

	void ISA_FC_Program(int chaff, int chaffSalvos, int flare, int flareSalvos)
	{
		m_iChaffBurst = chaff;
		m_fChaffGap = 0.1;
		m_iChaffSalvos = chaffSalvos;
		m_fChaffRest = 1;
		m_iFlareBurst = flare;
		m_fFlareGap = 0.1;
		m_iFlareSalvos = flareSalvos;
		m_fFlareRest = 1;
	}
}

//! What the F-16's electrics and avionics make of its switches, on the machine of its pilot: power, the panel of the
//! head up display, cautions and warnings, fuel indication, autopilot, countermeasures and the points of navigation.
//! After the DCS F-16C guide. It stays with the aircraft while the pilot is away.
class ISA_FC_Avionics
{
	static const float POUNDS = 2.2046;
	static const float FEET = 3.28084;
	static const int POINTS = 31;                 // steerpoints 1-20 for navigation, 26-30 marks
	static const int FIRST_MARK = 26;

	// countermeasure modes, as the positions of the knob
	static const int CMDS_OFF = 0;
	static const int CMDS_STBY = 1;
	static const int CMDS_MAN = 2;
	static const int CMDS_SEMI = 3;
	static const int CMDS_AUTO = 4;
	static const int CMDS_BYP = 5;

	ref ISA_FC_Ded m_Ded;

	// power
	bool m_bBattery = true;          // anything at all: lamps and the engine instruments
	float m_fDedBright = 1;              // the DED knob of the lighting panel
	int m_iLampBright = 2;               // 0 or 2, independent of the AoA indexer
	int m_iIndexerBright = 2;            // 0 dim, 1 centre, 2 bright
	bool m_bMain = true;             // the generator feeds the avionics
	bool m_bHudPower = true;
	bool m_bMfdPower = true;
	int m_iBaro = 2992;              // hundredths of an inch of mercury, local altimeter
	bool m_bStandbyCaged;
	int m_iStandbyTrim;              // half-degree steps
	// the ECM pod: powered with the aircraft, warmed up, given consent (CMS aft) it transmits by the XMIT switch:
	// 1 avionics priority, aft antenna only; 2 ECM priority, both antennas; both answer a radar that tracks us.
	// 3 jams on and on. CMS right, the RF switch out of NORM or the power lost takes the consent back
	int m_iEcm;               // what the jammer does now: 0 nothing, else the XMIT setting it transmits with
	bool m_bEcmEnable;        // the ECM ENABLE light: consent given, the pod ready
	float m_fEcmWarm;         // [s] the pod has had power
	protected bool m_bEcmConsent;
	protected bool m_bAutoConsent;    // CMS aft lets the CMDS dispense by itself in AUTO
	static const float ECM_WARM = 180;
	int m_iHmcs = 3;          // the helmet's symbols: 0 off (the SYMBOLOGY INT knob at OFF, or no power), 1 to 3 brighter
	bool m_bDedPower = true;

	// head up display
	int m_iScales = 2;               // 2 VV/VAH, 1 VAH, 0 off
	int m_iFpm = 2;                  // 2 ATT/FPM, 1 FPM, 0 off
	int m_iRepeat = 0;               // 2 DED, 1 PFL, 0 off
	int m_iReticle = 0;              // 2 standby, 1 primary, 0 off
	int m_iVelocity = 2;             // 2 CAS, 1 TAS, 0 ground speed
	int m_iAltitude = 1;             // 2 radar, 1 barometric, 0 automatic
	int m_iHudDetail;
	float m_fSymbology = 1;          // the SYM wheel
	float m_fBright = 1;             // that and DAY / NIGHT
	int m_iDepression = 60;          // [mil] of the depressible reticle
	bool m_bDrift;                   // drift cut out
	float m_fMostG = 1;
	bool m_bRadarAlt = true;

	// points of navigation
	ref array<vector> m_aPoints = {};
	int m_iPoint = 1;
	int m_iNextMark = FIRST_MARK;

	// numbers set on the data entry display
	int m_iBingo = 1500;             // [lb]
	int m_iCaraLow = 300;            // [ft] above ground
	int m_iFloor = 0;                // [ft] above the sea
	int m_iUhf = 6;
	int m_iVhf = 10;
	int m_iHeadingBug;
	int m_iCourse;
	float m_fHsiBrightness = 1;
	protected float m_fHsiBrightnessUntil;

	bool AdjustingHsiBrightness()
	{
		return ISA_FC_Sensor.Now() < m_fHsiBrightnessUntil;
	}

	// radio aids and the inertial set
	int m_iHsi = 1;                  // 0 PLS NAV, 1 NAV, 2 TCN, 3 PLS TCN
	int m_iTacan = 75;
	bool m_bTacanY;
	int m_iIls = 11030;              // hundredths of a megahertz
	float m_fAlign = 480;            // seconds of a normal alignment held: 90 will do (RDY), 240 is full accuracy
	int m_iInsKnob = 3;
	bool m_bNav = true;              // the aircraft knows where it is
	bool m_bAttitude = true;         // and which way is up: the ladder, the heading
	int m_iInsStatus = 10;           // the alignment's accuracy code, 99 down to 10; lower is better
	bool m_bInsReady;                // aligning, and good enough for NAV: ALIGN and RDY shown steady
	bool m_bInsFull;                 // full accuracy: ALIGN and RDY flash
	bool m_bAttOnly;                 // put to NAV before RDY: the alignment stopped, attitude only
	vector m_vInsError;              // [m] where the set thinks it is, less where it is; grows in NAV
	protected float m_fDrift;        // [m/s] how fast that grows: the worse the alignment, the faster
	protected vector m_vDriftWay;
	static const float ALIGN_READY = 90;   // [s] of a normal alignment
	static const float ALIGN_FULL = 240;
	static const float ALIGN_BEST = 480;
	protected static const float LEVELLED = 10;   // [s] of power on the set before it gives attitude

	// fuel as the quantity indicator has it [lb]
	float m_fTotal;
	float m_fAftLeft;                // the AL needle
	float m_fForwardRight;           // the FR needle
	float m_fFlow;                   // [lb/h]

	// the F-16's power, start and engine systems after the checklist
	ref ISA_FC_F16Systems m_F16;

	// cautions and warnings
	ref array<string> m_aFaults = {};       // lit on the caution panel
	ref array<string> m_aListed = {};       // on the pilot's fault list until acknowledged
	bool m_bMaster;                         // MASTER CAUTION
	bool m_bLampTest;
	bool m_bRefuelDoor;                     // AIR REFUEL OPEN: the receptacle door is open
	bool m_bFireTest;
	bool m_bFlcsWarn;
	bool m_bFuelWarn;                       // FUEL flashing on the head up display
	bool m_bFuelLow;                        // below bingo
	bool m_bHornOff;

	// countermeasures
	int m_iCmds = CMDS_MAN;
	int m_iProgram = 1;
	int m_iBingoChaff = 10;
	int m_iBingoFlare = 10;
	bool m_bParkingBrake;                   // for BRAKES on the head up display
	bool m_bDesignated;                     // the fire control's designated point, for the DED's VIP and VRP pages
	vector m_vDesignated;
	int m_iIff = -1;                        // what the radar's held target answered: -1 none, 0 unknown, 1 friend, 2 hostile
	int m_iChaffCount;                      // left in the dispensers, for the DED's EWS page
	int m_iFlareCount;
	bool m_bDispenseReady;
	bool m_bShowChaff = true;
	bool m_bShowFlare = true;
	ref array<ref ISA_FC_Program> m_aPrograms = {};
	protected int m_iChaffLeft;             // of the running programme
	protected int m_iFlareLeft;
	protected ref ISA_FC_Program m_Running;
	protected int m_iChaffSalvo;
	protected int m_iFlareSalvo;
	protected float m_fChaffWait;
	protected float m_fFlareWait;
	protected float m_fDumpWait;
	protected bool m_bThreatened;

	// radar warning receiver
	bool m_bRwrPriority;
	bool m_bRwrTest;
	float m_fRwrTestStart;                  // [s] its tones follow one another from here
	bool m_bRwrUnknown;                     // radars of no known kind are wanted on the scope
	int m_iHandoff;                         // how many places down the diamond has been handed
	float m_fHandoffTill;                   // [s]
	float m_fSeparateTill;                  // [s] symbols that lie on one another are drawn apart

	// autopilot
	bool m_bPilotEngaged;
	protected int m_iPitchAp = 1;           // the pitch mode the AP_ buttons set, where there is no PITCH_AP switch
	protected int m_iPitchWas = 1;
	protected int m_iRollWas = 1;
	protected float m_fHoldAltitude;
	protected float m_fHoldPitch;
	protected float m_fHoldBank;

	// timers [s]
	protected float m_fLockRelease;
	protected float m_fBitLeft;
	protected float m_fBitClock;
	protected float m_fRelease;
	protected float m_fTestLeft;
	protected bool m_bSays;                  // a "counter" is due

	// hack time of the TIME page
	float m_fHack;
	bool m_bHackRunning;

	//------------------------------------------------------------------------------------------------
	void ISA_FC_Avionics(vector home, float bingoPounds)
	{
		m_Ded = new ISA_FC_Ded(this);
		for (int i = 0; i < POINTS; i++)
			m_aPoints.Insert(vector.Zero);
		m_aPoints[1] = home;
		if (bingoPounds > 100)
			m_iBingo = Math.Round(bingoPounds / 100) * 100;
		m_aPrograms.Insert(new ISA_FC_Program(1, 4, 1, 4));
		m_aPrograms.Insert(new ISA_FC_Program(2, 5, 0, 0));
		m_aPrograms.Insert(new ISA_FC_Program(0, 0, 2, 4));
		m_aPrograms.Insert(new ISA_FC_Program(1, 1, 1, 1));
	}

	//! The inertial set: OFF, STOR HDG, NORM, NAV, CAL, INFLT ALIGN, ATT. It aligns standing still, quickly from a
	//! stored heading or in flight, and forgets all when turned off. As in the F-16: ALIGN on the HUD and RDY on the
	//! DED come on steady once the alignment is usable, and flash once it is fully accurate; then the knob goes to NAV.
	//! Moving the aircraft before RDY spoils the alignment. NAV before RDY stops it and leaves attitude only. In NAV
	//! the place the set gives drifts away from the true one, the faster the worse it was aligned.
	protected void Align(ISA_FC_State state, int knob, float dt)
	{
		int was = m_iInsKnob;
		m_iInsKnob = knob;
		bool still = state.m_bOnGround && state.m_vVelocity.LengthSq() < 0.25;
		bool aligning = knob == 1 || knob == 2;
		if (knob == 0 || !m_bBattery)
		{
			m_fAlign = 0;
			m_bAttOnly = false;
		}
		else if (aligning)
		{
			m_bAttOnly = false;
			// a new alignment begins from where it is now
			m_vInsError = vector.Zero;
			if (m_bMain && still)
			{
				float rate = 1;
				if (knob == 1)
					rate = ALIGN_BEST / 90;
				m_fAlign = Math.Min(ALIGN_BEST, m_fAlign + dt * rate);
			}
			else if (!still && m_fAlign < ALIGN_READY)
			{
				m_fAlign = 0;
			}
		}
		else if (knob == 5 && m_bMain && !state.m_bOnGround)
		{
			m_fAlign = Math.Min(ALIGN_BEST, m_fAlign + dt * ALIGN_BEST / 90);
		}
		// left the alignment for NAV too early
		if ((was == 1 || was == 2) && (knob == 3 || knob == 4) && m_fAlign < ALIGN_READY)
			m_bAttOnly = true;

		m_iInsStatus = Status(m_fAlign);
		m_bInsReady = aligning && m_fAlign >= ALIGN_READY;
		m_bInsFull = aligning && m_fAlign >= ALIGN_FULL;
		m_bAttitude = knob != 0 && m_bBattery && (m_fAlign >= LEVELLED || knob == 6 || m_bAttOnly);
		bool nav = (knob >= 3 && knob <= 5) && m_fAlign >= ALIGN_READY && !m_bAttOnly;
		if (nav && !m_bNav)
		{
			// the drift of an alignment of this accuracy code: 0.8 nautical miles an hour at 10
			m_fDrift = m_iInsStatus * 0.041;
			float a = Math.RandomFloat(0, Math.PI2);
			m_vDriftWay = Vector(Math.Cos(a), 0, Math.Sin(a));
		}
		m_bNav = nav;
		if (m_bNav)
			m_vInsError = m_vInsError + m_vDriftWay * (m_fDrift * dt);
	}

	//! The accuracy code after so long a normal alignment
	static int Status(float held)
	{
		if (held < ALIGN_READY)
			return Math.Round(99 - 29 * held / ALIGN_READY);
		if (held < ALIGN_FULL)
			return Math.Round(70 - 40 * (held - ALIGN_READY) / (ALIGN_FULL - ALIGN_READY));
		return Math.Round(30 - 20 * Math.Min(1, (held - ALIGN_FULL) / (ALIGN_BEST - ALIGN_FULL)));
	}

	//! Where the inertial set thinks a place of the world is: what is steered to and marked is in its reckoning
	vector Here(vector truly)
	{
		return truly + m_vInsError;
	}

	//! The aids shown by the situation indicator's mode: a TACAN to point at, or nothing
	ISA_FC_Station TunedTacan()
	{
		if (m_iHsi < 2)
			return null;
		return ISA_FC_Nav.Tacan(m_iTacan, m_bTacanY);
	}

	//! Whether the landing needles are wanted: one of the PLS modes
	bool Landing()
	{
		return m_iHsi == 0 || m_iHsi == 3;
	}

	vector Point()
	{
		return m_aPoints[m_iPoint];
	}

	//! The next point that has been set, either way
	void StepPoint(int way)
	{
		for (int i = 1; i < POINTS; i++)
		{
			int number = (m_iPoint + way * i + POINTS * 2) % POINTS;
			if (number > 0 && m_aPoints[number] != vector.Zero)
			{
				m_iPoint = number;
				return;
			}
		}
	}

	//! Overfly: the place below becomes the next mark
	void Mark(vector here)
	{
		m_aPoints[m_iNextMark] = here;
		m_iNextMark++;
		if (m_iNextMark >= POINTS)
			m_iNextMark = FIRST_MARK;
	}

	//! \return the place a switch stands, or the one it usually has where there are no switches
	protected int Read(ISA_FC_Switches switches, string id, int otherwise)
	{
		if (!switches)
			return otherwise;
		return switches.State(id, otherwise);
	}

	//------------------------------------------------------------------------------------------------
	static float HudLightScale(int mode, int seconds, float night = 0.35)
	{
		if (mode == 0) return night;
		if (mode == 1 && (seconds < 21600 || seconds >= 64800)) return 0.55;
		return 1;
	}

	void Update(ISA_FC_AircraftComponent plane, ISA_FC_Switches switches, ISA_FC_FireControl weapons, float dt)
	{
		ISA_FC_State state = plane.GetState();
		ISA_FC_Inputs inputs = plane.GetInputs();
		if (inputs)
			m_bParkingBrake = inputs.m_bParkingBrake;
		m_bDesignated = weapons && weapons.m_bDesignated;
		if (m_bDesignated)
			m_vDesignated = weapons.m_vTarget;
		m_iIff = -1;
		if (weapons)
		{
			ISA_FC_Track held = weapons.m_Radar.Bugged();
			if (held)
			{
				m_iIff = 0;
				if ((held.m_iFlags & ISA_FC_Target.FRIEND) != 0)
					m_iIff = 1;
				else if ((held.m_iFlags & ISA_FC_Target.HOSTILE) != 0)
					m_iIff = 2;
			}
		}
		if (!m_F16 && switches && ISA_FC_F16Systems.Fits(plane))
			m_F16 = new ISA_FC_F16Systems();
		if (m_F16 && switches)
			m_F16.Before(plane, switches, dt);

		int main = Read(switches, "MAIN_PWR", ISA_VC_Power.MAIN);
		bool generating = !switches || state.m_fRpm > 0.55;
		if (state.m_Twin)
			generating = state.m_Twin.Generating();
		ISA_VC_Power.Resolve(main, generating, m_bBattery, m_bMain);
		m_bHudPower = m_bMain && Read(switches, "MMC", 1) > 0;
		if (state.m_Twin && Read(switches, "FC_HUD_BRT", 10) == 0)
			m_bHudPower = false;
		m_bMfdPower = m_bMain && Read(switches, "MFD", 1) > 0;
		m_iHmcs = Read(switches, "SYMBOLOGY", 3);
		if (!m_bMain)
			m_iHmcs = 0;
		Ecm(switches, dt);
		m_bDedPower = m_bMain && Read(switches, "UFC", 1) > 0;
		// the knob has no CAL (as engraved): OFF STOR HDG NORM NAV INFLT ALIGN ATT, read here as 0 1 2 3 5 6
		int ins = Read(switches, "INS", 3);
		if (ins >= 4)
			ins++;
		Align(state, ins, dt);

		m_iScales = Read(switches, "VV_VAH", 2);
		m_iFpm = Read(switches, "ATT_FPM", 2);
		m_iRepeat = Read(switches, "DED_DATA", 0);
		m_iReticle = Read(switches, "DEPR_RET", 0);
		m_iVelocity = Read(switches, "SPEED", 2);
		m_iAltitude = Read(switches, "ALT", 1);
		m_iHudDetail = Read(switches, "FC_HUD_DETAIL", 0);
		int hudLevel = Read(switches, "FC_HUD_BRT", -1);
		if (hudLevel >= 0) m_fSymbology = Math.ClampInt(hudLevel, 0, 10) * 0.1;
		m_fBright = m_fSymbology;
		int hudDay = Read(switches, "FC_HUD_DAY", -1);
		if (hudDay >= 0)
			m_fBright *= HudLightScale(hudDay, ISA_FC_Math.TimeOfDay());
		else if (m_F16)
			m_fBright *= HudLightScale(Read(switches, "BRT", 2), ISA_FC_Math.TimeOfDay(), 0.5);
		m_bDrift = Read(switches, "DRIFT", 1) == 2;
		m_fMostG = Math.Max(m_fMostG, state.m_fLoad);
		int rf = Read(switches, "RF", 2);
		m_bRadarAlt = m_bMain && Read(switches, "RDR_ALT", 2) == 2 && rf > 0;

		// what flaps, brakes and stores the flight controls are set for
		inputs.m_bCat3 = Read(switches, "STORES_CFG", 1) == 0;

		// with the EPU running the essential buses keep their power
		if (m_F16 && switches)
			m_F16.After(this, plane, switches);

		Fuel(plane, switches);
		Cautions(plane, switches, dt);
		if (weapons)
			Weapons(plane, switches, weapons, rf);
		Countermeasures(plane, switches, dt);

		if (m_bHackRunning)
			m_fHack += dt;
		m_fLockRelease = Math.Max(0, m_fLockRelease - dt);
		m_fRelease = Math.Max(0, m_fRelease - dt);
		// the handle is held down while the weight is on the wheels
		if (switches && state.m_bOnGround && !inputs.m_bGearDown && m_fLockRelease <= 0)
			inputs.m_bGearDown = true;
		// fuel master off: the valve to the engine is shut
		if (Read(switches, "MASTER", 1) == 0 && state.m_eEngine != ISA_FC_EEngineState.OFF)
			plane.ToggleEngine();

		if (m_fTestLeft > 0)
		{
			m_fTestLeft -= dt;
			if (m_fTestLeft <= 0)
			{
				m_bLampTest = false;
				m_bFireTest = false;
			}
		}
		if (m_bRwrTest && ISA_FC_Sensor.Now() - m_fRwrTestStart >= 14.04)
			m_bRwrTest = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Radar power and emission control, the pod's station, master arm
	protected void Weapons(ISA_FC_AircraftComponent plane, ISA_FC_Switches switches, ISA_FC_FireControl weapons, int rf)
	{
		bool off = !m_bMain || Read(switches, "FCR", 1) == 0;
		bool near = weapons.m_Radar.m_eMode == ISA_FC_ERadar.ACM20;
		// silent lets only the close combat modes transmit, quiet those and a track already held
		if (rf == 0 && !near)
			off = true;
		if (rf == 1 && !near && weapons.m_Radar.m_Bug == RplId.Invalid())
			off = true;
		weapons.m_bRadarOff = off;
		weapons.m_bInhibit = !m_bMain || Read(switches, "ST_STA", 1) == 0 || Read(switches, "MMC", 1) == 0;
		weapons.m_bPodPower = m_bMain && Read(switches, "R_HDPT", 1) > 0;
		weapons.m_Hts.m_bPower = m_bMain && Read(switches, "L_HDPT", 1) > 0;
		if (m_fRelease > 0)
			weapons.m_bBackupRelease = true;
		else
			weapons.m_bBackupRelease = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Where the fuel is. External tanks empty first, then the wings, and last the fuselage
	protected void Fuel(ISA_FC_AircraftComponent plane, ISA_FC_Switches switches)
	{
		ISA_FC_State state = plane.GetState();
		ISA_FC_AircraftData data = plane.GetData();
		ISA_FC_Loadout loadout = plane.GetLoadout();
		float internal = data.m_Mass.m_fFuelCapacity * POUNDS;
		float total = state.m_fFuel * POUNDS;
		float centreCap = 0;
		float wingCap = 0;
		if (loadout && data.m_Combat)
		{
			for (int i = 0; i < loadout.m_aStores.Count(); i++)
			{
				ISA_FC_StoreData store = data.m_Combat.m_Arsenal.Store(loadout.m_aStores[i]);
				if (!store || store.m_fFuel <= 0)
					continue;
				if (Math.AbsFloat(data.m_Combat.m_aStations[i].m_vPosition[0]) < 0.5)
					centreCap += store.m_fFuel * POUNDS;
				else
					wingCap += store.m_fFuel * POUNDS;
			}
		}
		float outside = Math.Clamp(total - internal, 0, centreCap + wingCap);
		float centre;
		float outer;
		if (Read(switches, "EXT_TRANS", 0) == 0)
		{
			// the centre line goes first
			outer = Math.Min(outside, wingCap);
			centre = outside - outer;
		}
		else
		{
			centre = Math.Min(outside, centreCap);
			outer = outside - centre;
		}
		float inside = Math.Min(total, internal);
		float wings = Math.Clamp(inside - internal * 0.84, 0, internal * 0.16);
		float body = inside - wings;
		float forward = body * 0.535;
		float aft = body - forward;

		m_fTotal = total;
		switch (Read(switches, "FUEL_SEL", 1))
		{
			case 0:
				m_fTotal = 6000;
				m_fAftLeft = 2000;
				m_fForwardRight = 2000;
				break;
			case 2:
				m_fAftLeft = Math.Min(aft, 480);
				m_fForwardRight = Math.Min(forward, 480);
				break;
			case 3:
				m_fAftLeft = wings * 0.5;
				m_fForwardRight = wings * 0.5;
				break;
			case 4:
				m_fAftLeft = outer * 0.5;
				m_fForwardRight = outer * 0.5;
				break;
			case 5:
				m_fAftLeft = 0;
				m_fForwardRight = centre;
				break;
			default:
				m_fAftLeft = aft;
				m_fForwardRight = forward;
				break;
		}

		bool low = total < m_iBingo || body < m_iBingo && Read(switches, "FUEL_SEL", 1) == 1;
		if (low && !m_bFuelLow && !state.m_bOnGround && m_bMain)
			m_bFuelWarn = true;
		m_bFuelLow = low;
		if (!low)
			m_bFuelWarn = false;
	}

	//------------------------------------------------------------------------------------------------
	protected void Cautions(ISA_FC_AircraftComponent plane, ISA_FC_Switches switches, float dt)
	{
		ISA_FC_State state = plane.GetState();
		array<string> now = {};
		bool running = state.m_eEngine == ISA_FC_EEngineState.RUNNING;
		float knots = state.m_vVelocity.Length() * 1.94384;

		m_bFlcsWarn = switches && Read(switches, "LE_FLAPS", 0) == 1;
		if (m_bFlcsWarn)
			now.Insert("FLCS|FAULT");
		if (running && Read(switches, "MAIN_PWR", 2) < 2)
			now.Insert("ELEC SYS");
		if (state.m_fHook > 0.01 || switches && Read(switches, "HOOK", 0) == 1)
			now.Insert("HOOK");
		if (switches && !state.m_Twin && Read(switches, "PARKING", 2) == 0 && knots > 5 && state.m_bOnGround)
			now.Insert("ANTI|SKID");
		if (switches && NeedsCategory3(plane) != (Read(switches, "STORES_CFG", 1) == 0))
			now.Insert("STORES|CONFIG");
		bool test = switches && Read(switches, "FUEL_SEL", 1) == 0;
		float fuel = state.m_fFuel * POUNDS;
		if (test || fuel * 0.535 < 400)
			now.Insert("FWD|FUEL LOW");
		if (test || fuel * 0.465 < 250)
			now.Insert("AFT|FUEL LOW");
		if (m_bFireTest)
			now.Insert("OVERHEAT");
		if (m_F16 && switches)
			m_F16.Cautions(plane, switches, now);

		// a new one lights the master caution and goes on the fault list
		foreach (string fault : now)
		{
			if (m_aFaults.Contains(fault))
				continue;
			m_bMaster = true;
			if (!m_aListed.Contains(fault))
				m_aListed.Insert(fault);
		}
		for (int i = m_aListed.Count() - 1; i >= 0; i--)
		{
			if (!now.Contains(m_aListed[i]))
				m_aListed.RemoveOrdered(i);
		}
		m_aFaults.Copy(now);
		if (!m_bBattery)
			m_bMaster = false;
	}

	//! Air to ground weapons or three tanks want the stores configuration switch at CAT III
	protected bool NeedsCategory3(ISA_FC_AircraftComponent plane)
	{
		ISA_FC_Loadout loadout = plane.GetLoadout();
		ISA_FC_CombatData combat = plane.GetData().m_Combat;
		if (!loadout || !combat)
			return false;
		int tanks = 0;
		for (int i = 0; i < loadout.m_aStores.Count(); i++)
		{
			ISA_FC_StoreData store = combat.m_Arsenal.Store(loadout.m_aStores[i]);
			if (!store)
				continue;
			if (store.m_fFuel > 0)
				tanks++;
			ISA_FC_WeaponData weapon = combat.m_Arsenal.Weapon(loadout.WeaponOn(combat, i));
			if (weapon && !weapon.IsAirToAir())
				return true;
		}
		return tanks >= 3;
	}

	//------------------------------------------------------------------------------------------------
	//! \param id of a switch or key just worked. \param way +1 or -1 for what the wheel turned, 0 for a press
	void Worked(ISA_FC_AircraftComponent plane, ISA_FC_Switches switches, string id, int state, int way)
	{
		if (id == "FC_BARO")
			m_iBaro = 2800 + state;
		else if (id == "FC_QNH")
			m_iBaro = 2500 + state;
		else if (id == "FC_STBY_CAGE" || id == "DED_BRT")
			m_bStandbyCaged = state > 0;
		else if (id == "FC_STBY_TRIM")
			m_iStandbyTrim = state - 20;
		// autopilot push buttons, for cockpits that have them in place of the F-16's PITCH switch
		if (id == "AP_OFF")
		{
			SetPitchAp(switches, 1);
			if (switches && switches.Find("FC_CRANK") >= 0)
			{
				switches.Follow("AP_ATT", 0);
				switches.Follow("AP_ALT", 0);
			}
		}
		else if ((id == "AP_ATT" || id == "AP_ALT") && switches && switches.Find("FC_CRANK") >= 0)
		{
			// The ALT selector alone never engages the Tomcat's AFCS.
			int selected = 1;
			if (switches.State("AP_ATT", 0) != 0)
			{
				selected = 0;
				if (switches.State("AP_ALT", 0) != 0) selected = 2;
			}
			SetPitchAp(switches, selected);
		}
		else if (id == "AP_ATT")
		{
			if (PitchAp(switches) == 0)
				SetPitchAp(switches, 1);
			else
				SetPitchAp(switches, 0);
		}
		else if (id == "AP_ALT")
		{
			if (PitchAp(switches) == 2)
				SetPitchAp(switches, 1);
			else
				SetPitchAp(switches, 2);
		}
		else if (id == "CAUTION")
			m_bMaster = false;
		else if (id == "F_ACK")
		{
			// acknowledges the list, or brings back what is still wrong
			if (m_aListed.IsEmpty())
				m_aListed.Copy(m_aFaults);
			else
				m_aListed.Clear();
		}
		else if (id == "FLCS_RESET")
			m_bMaster = false;
		else if (id == "DRIFT" && state == 0)
		{
			// warning reset: the messages go and the largest g starts again
			m_bFuelWarn = false;
			m_fMostG = 1;
		}
		else if (id == "MAL_IND")
		{
			m_bLampTest = state == 1;
			m_fTestLeft = 3;
		}
		else if (id == "FIRE")
		{
			m_bFireTest = state == 1;
			m_fTestLeft = 3;
		}
		else if (id == "HORN")
			m_bHornOff = true;
		else if (id == "DN_LOCK")
			m_fLockRelease = 10;
		else if (id == "ALT_REL")
			m_fRelease = 0.4;
		else if (id == "BIT" && state == 1)
		{
			ISA_FC_State flight = plane.GetState();
			if (flight.m_bOnGround && flight.m_vVelocity.Length() < 14)
			{
				m_fBitLeft = 45;
				m_fBitClock = 0;
			}
		}
		else if (id == "EHSI_MODE")
			m_iHsi = (m_iHsi + 1) % 4;
		else if (id == "EHSI_HDG")
			m_iHeadingBug = (m_iHeadingBug + way + 360) % 360;
		else if (id == "EHSI_CRS")
		{
			if (way == 0 || AdjustingHsiBrightness())
			{
				m_fHsiBrightness = Math.Clamp(m_fHsiBrightness + way * 0.1, 0.15, 1);
				m_fHsiBrightnessUntil = ISA_FC_Sensor.Now() + 2;
			}
			else
				m_iCourse = (m_iCourse + way + 360) % 360;
		}
		else if (id == "WHEEL_SYM")
			m_fSymbology = Math.Clamp(m_fSymbology + way * 0.1, 0, 1);
		else if (id == "WHEEL_RET")
			m_iDepression = Math.ClampInt(m_iDepression + way * 5, 0, 260);
		else if (id == "RWR_PRI")
			m_bRwrPriority = !m_bRwrPriority;
		else if (id == "RWR_MODE")
		{
			// the first press listens to the worst, each further one hands the diamond one down;
			// left alone it goes back
			if (ISA_FC_Sensor.Now() >= m_fHandoffTill)
				m_iHandoff = 0;
			else
				m_iHandoff++;
			m_fHandoffTill = ISA_FC_Sensor.Now() + 8;
		}
		else if (id == "RWR_LAUNCH")
			ISA_FC_Threats.s_bLaunchSeen = true;
		else if (id == "RWR_UNK")
			m_bRwrUnknown = !m_bRwrUnknown;
		else if (id == "RWR_T")
			m_fSeparateTill = ISA_FC_Sensor.Now() + 5;
		else if (id == "RWR_TEST")
		{
			m_bRwrTest = true;
			m_fRwrTestStart = ISA_FC_Sensor.Now();
		}
		else if (id.IndexOf("ICP_") == 0)
		{
			if (m_bDedPower)
				m_Ded.Key(id.Substring(4, id.Length() - 4), plane.GetState());
		}
		else if (id.IndexOf("DCS_") == 0)
		{
			if (m_bDedPower)
				m_Ded.Dobber(id.Substring(4, id.Length() - 4));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Spring loaded switches go back; the flight control test moves the surfaces and then lets its switch go
	void Springs(ISA_FC_Switches switches, ISA_FC_State state, ISA_FC_Inputs inputs, float dt)
	{
		if (!switches)
			return;
		if (switches.State("DRIFT", 1) == 0)
			switches.Follow("DRIFT", 1);
		if (!m_bLampTest)
			switches.Follow("MAL_IND", 0);
		if (!m_bFireTest)
			switches.Follow("FIRE", 0);
		switches.Follow("FLCS_RESET", 0);
		if (switches.State("JETT", 0) == 1 && m_fDumpWait < -0.5)
			switches.Follow("JETT", 0);

		if (m_fBitLeft > 0)
		{
			m_fBitLeft -= dt;
			m_fBitClock += dt;
			if (!state.m_bOnGround || state.m_vVelocity.Length() > 14 || switches.State("BIT", 0) == 0)
				m_fBitLeft = 0;
			else
			{
				inputs.m_fPitch = Math.Sin(m_fBitClock * 2.1);
				inputs.m_fRoll = Math.Sin(m_fBitClock * 3.3);
				inputs.m_fYaw = Math.Sin(m_fBitClock * 1.4);
			}
		}
		if (m_fBitLeft <= 0)
			switches.Follow("BIT", 0);
	}

	//! Manual trim of the left console, on top of the stick
	void Trim(ISA_FC_Switches switches, ISA_FC_Inputs inputs)
	{
		if (!switches)
			return;
		inputs.m_fRoll = Math.Clamp(inputs.m_fRoll + (switches.State("ROLL", 5) - 5) * 0.02, -1, 1);
		inputs.m_fPitch = Math.Clamp(inputs.m_fPitch + (switches.State("PITCH", 5) - 5) * 0.02, -1, 1);
		inputs.m_fYaw = Math.Clamp(inputs.m_fYaw + (switches.State("YAW", 5) - 5) * 0.03, -1, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! The pitch autopilot's mode, 0 attitude hold, 1 off, 2 altitude hold: the PITCH_AP switch where the cockpit has one,
	//! else what its AP_OFF / AP_ATT / AP_ALT buttons last set
	int PitchAp(ISA_FC_Switches switches)
	{
		int mode = -1;
		if (switches)
			mode = switches.State("PITCH_AP", -1);
		if (mode < 0)
			return m_iPitchAp;
		return mode;
	}

	void SetPitchAp(ISA_FC_Switches switches, int mode)
	{
		m_iPitchAp = mode;
		if (switches)
			switches.Follow("PITCH_AP", mode);
	}

	//------------------------------------------------------------------------------------------------
	//! PITCH: altitude or attitude hold; ROLL: heading bug, attitude or steerpoint. Within +3 / -1 g, 20 degrees a
	//! second and 30 degrees of bank. A hand on the stick flies, and what it leaves is held
	void Autopilot(ISA_FC_Switches switches, ISA_FC_State state, ISA_FC_Inputs inputs, ISA_FC_AircraftData data)
	{
		m_bPilotEngaged = false;
		// The Tomcat uses a separate AFCS even though its flight controls are mechanical.
		if (!switches || (!data.m_Control.m_bFlyByWire && switches.Find("FC_CRANK") < 0))
			return;
		int pitchMode = PitchAp(switches);
		int rollMode = switches.State("ROLL_AP", 1);
		if (pitchMode == 1)
		{
			m_iPitchWas = 1;
			return;
		}

		m_bRefuelDoor = switches.State("AIR_REFUEL", 0) == 1;
		float bank = Math.Atan2(-state.m_vRight[1], state.m_vUp[1]) * Math.RAD2DEG;
		float theta = Math.Asin(Math.Clamp(state.m_vForward[1], -1, 1)) * Math.RAD2DEG;
		bool lets = !m_bMain || state.m_bOnGround || state.m_fAlpha * Math.RAD2DEG > 15 || Math.AbsFloat(bank) > 60
			|| inputs.m_bGearDown || switches.State("AP_DISC", 0) == 1 || switches.State("AIR_REFUEL", 0) == 1
			|| switches.State("OVRD", 0) == 1 || switches.State("ALT_FLAPS", 0) == 1 && state.m_fIndicated < 205
			|| state.m_fIndicated < 60;
		if (lets)
		{
			// the solenoid lets the switch spring back
			SetPitchAp(switches, 1);
			switches.Follow("AP_ATT", 0);
			switches.Follow("AP_ALT", 0);
			m_iPitchWas = 1;
			return;
		}

		bool hand = Math.AbsFloat(inputs.m_fPitch) > 0.1 || Math.AbsFloat(inputs.m_fRoll) > 0.1;
		if (hand || m_iPitchWas != pitchMode || m_iRollWas != rollMode)
		{
			m_fHoldAltitude = state.m_vPosition[1];
			m_fHoldPitch = theta;
			m_fHoldBank = Math.Clamp(bank, -30, 30);
			m_iPitchWas = pitchMode;
			m_iRollWas = rollMode;
		}
		if (hand)
			return;
		m_bPilotEngaged = true;

		float speed = Math.Max(state.m_vVelocity.Length(), 60);
		float gamma = Math.Asin(Math.Clamp(state.m_vVelocity[1] / speed, -1, 1)) * Math.RAD2DEG;
		float turn;        // [deg/s] of the flight path, up
		if (pitchMode == 2)
		{
			float sink = Math.Clamp((m_fHoldAltitude - state.m_vPosition[1]) * 0.15, -25, 25);
			float wanted = Math.Asin(Math.Clamp(sink / speed, -0.5, 0.5)) * Math.RAD2DEG;
			turn = (wanted - gamma) * 0.9;
		}
		else
			turn = (m_fHoldPitch - theta) * 0.9;
		float level = state.m_vUp[1];
		float load = 1 / Math.Max(0.5, Math.Cos(bank * Math.DEG2RAD)) + speed * turn * Math.DEG2RAD / ISA_FC_Math.GRAVITY;
		load = Math.Clamp(load, -1, 3);
		ISA_FC_ControlData control = data.m_Control;
		if (load >= level)
			inputs.m_fPitch = Math.Clamp((load - level) / Math.Max(0.5, control.m_fMaxG - level), 0, 1);
		else
			inputs.m_fPitch = -Math.Clamp((level - load) / Math.Max(0.5, level - control.m_fMinG), 0, 1);

		float aim = m_fHoldBank;
		if (rollMode != 1)
		{
			float heading = ISA_FC_Math.Heading(state.m_vForward);
			float wantedHeading = m_iHeadingBug;
			vector way = Point() - state.m_vPosition;
			way[1] = 0;
			if (rollMode == 0 && way.LengthSq() > 100 && m_bNav)
				wantedHeading = ISA_FC_Math.Heading(way);
			float off = wantedHeading - heading;
			if (off > 180)
				off -= 360;
			if (off < -180)
				off += 360;
			aim = Math.Clamp(off * 1.5, -30, 30);
		}
		float rate = Math.Clamp((aim - bank) * 1.2, -20, 20);
		inputs.m_fRoll = Math.Clamp(rate / Math.Max(1, control.m_fMaxRollRate), -1, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void Ecm(ISA_FC_Switches switches, float dt)
	{
		if (m_bMain)
			m_fEcmWarm += dt;
		else
			m_fEcmWarm = 0;
		if (!m_bMain || Read(switches, "RF", 2) != 2)
			m_bEcmConsent = false;
		m_bEcmEnable = m_bEcmConsent && m_fEcmWarm >= ECM_WARM;
		int xmit = Read(switches, "XMIT", 1) + 1;
		m_iEcm = 0;
		if (m_bEcmEnable && (xmit == 3 || m_bThreatened))
			m_iEcm = xmit;
	}

	//! CMS aft: consent for the jammer to transmit, and for the CMDS to dispense in SEMI and AUTO
	void CmsAft(ISA_FC_Switches switches)
	{
		if (!m_bBattery)
			return;
		if (m_bMain && Read(switches, "RF", 2) == 2)
			m_bEcmConsent = true;
		if (m_iCmds == CMDS_AUTO)
			m_bAutoConsent = true;
		if (m_iCmds == CMDS_SEMI && m_bDispenseReady)
		{
			Run(m_aPrograms[0]);
			m_bDispenseReady = false;
		}
	}

	//! CMS right: the jammer to standby, and no more dispensing by itself
	void CmsRight()
	{
		m_bEcmConsent = false;
		m_bAutoConsent = false;
	}

	//------------------------------------------------------------------------------------------------
	//! CMS forward, the key: the manual programme of the PRGM knob, one pair in bypass, or consent in semi
	void Dispense(ISA_FC_Switches switches)
	{
		if (!m_bBattery || m_iCmds == CMDS_OFF || m_iCmds == CMDS_STBY)
			return;
		if (m_iCmds == CMDS_BYP)
		{
			Run(new ISA_FC_Program(1, 1, 1, 1));
			return;
		}
		Run(m_aPrograms[Math.ClampInt(m_iProgram - 1, 0, 3)]);
	}

	protected void Run(ISA_FC_Program program)
	{
		if (m_Running)
			return;
		m_Running = program;
		m_iChaffSalvo = program.m_iChaffSalvos;
		m_iFlareSalvo = program.m_iFlareSalvos;
		m_iChaffLeft = program.m_iChaffBurst;
		m_iFlareLeft = program.m_iFlareBurst;
		m_fChaffWait = 0;
		m_fFlareWait = 0;
	}

	//! A "counter" the voice has still to say
	bool TakeCounterCall()
	{
		bool due = m_bSays;
		m_bSays = false;
		return due;
	}

	protected void Countermeasures(ISA_FC_AircraftComponent plane, ISA_FC_Switches switches, float dt)
	{
		m_iCmds = Read(switches, "MODE", CMDS_MAN);
		m_iProgram = Read(switches, "PRGM", 1);
		m_bShowChaff = Read(switches, "CH", 1) > 0;
		m_bShowFlare = Read(switches, "FL", 1) > 0;
		ISA_FC_Loadout loadout = plane.GetLoadout();
		if (!loadout)
			return;
		m_iChaffCount = loadout.m_iChaff;
		m_iFlareCount = loadout.m_iFlares;

		// all that is left, whatever the mode
		m_fDumpWait -= dt;
		if (Read(switches, "JETT", 0) == 1 && loadout.m_iFlares + loadout.m_iChaff > 0)
		{
			if (m_fDumpWait <= 0)
			{
				m_fDumpWait = 0.1;
				plane.RequestDecoys(true, true);
			}
			return;
		}

		// with the receiver's help the set asks, or in automatic does it by itself
		bool threatened = false;
		if (m_bMain && Read(switches, "RWR", 1) > 0)
		{
			foreach (ISA_FC_Threat threat : ISA_FC_Threats.s_aThreats)
			{
				if (threat.m_iLevel != ISA_FC_Threat.SEARCH)
					threatened = true;
			}
		}
		bool chaffLow = loadout.m_iChaff <= m_iBingoChaff;
		if (threatened && !m_bThreatened && (m_iCmds == CMDS_SEMI || m_iCmds == CMDS_AUTO))
			m_bSays = true;
		m_bThreatened = threatened;
		m_bDispenseReady = threatened && m_iCmds == CMDS_SEMI && !chaffLow;
		if (m_iCmds != CMDS_AUTO)
			m_bAutoConsent = false;
		if (threatened && m_iCmds == CMDS_AUTO && m_bAutoConsent && !chaffLow)
			Run(m_aPrograms[0]);

		if (!m_Running)
			return;
		bool flare = false;
		bool chaff = false;
		m_fChaffWait -= dt;
		m_fFlareWait -= dt;
		if (m_bShowChaff && m_iChaffSalvo > 0 && m_Running.m_iChaffBurst > 0 && m_fChaffWait <= 0)
		{
			chaff = true;
			m_iChaffLeft--;
			m_fChaffWait = m_Running.m_fChaffGap;
			if (m_iChaffLeft <= 0)
			{
				m_iChaffSalvo--;
				m_iChaffLeft = m_Running.m_iChaffBurst;
				m_fChaffWait = m_Running.m_fChaffRest;
			}
		}
		if (m_bShowFlare && m_iFlareSalvo > 0 && m_Running.m_iFlareBurst > 0 && m_fFlareWait <= 0)
		{
			flare = true;
			m_iFlareLeft--;
			m_fFlareWait = m_Running.m_fFlareGap;
			if (m_iFlareLeft <= 0)
			{
				m_iFlareSalvo--;
				m_iFlareLeft = m_Running.m_iFlareBurst;
				m_fFlareWait = m_Running.m_fFlareRest;
			}
		}
		if (flare || chaff)
			plane.RequestDecoys(flare, chaff);
		bool chaffDone = !m_bShowChaff || m_iChaffSalvo <= 0 || m_Running.m_iChaffBurst <= 0 || loadout.m_iChaff <= 0;
		bool flareDone = !m_bShowFlare || m_iFlareSalvo <= 0 || m_Running.m_iFlareBurst <= 0 || loadout.m_iFlares <= 0;
		if (chaffDone && flareDone)
			m_Running = null;
	}
}

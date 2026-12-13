//! The fire control computer on the pilot's machine: master modes, what is selected, what the sights are computed
//! from, and the orders to let weapons go. Modes and symbology after the F-16C.

enum ISA_FC_EMaster
{
	NAV,
	AA,
	AG,
	DGFT,
	MSL
}

enum ISA_FC_EDelivery
{
	CCIP,
	CCRP,
	STRF
}

//! A radar missile on its way, as the computer counts it
class ISA_FC_Flyout
{
	int m_iSerial;
	RplId m_Target;
	float m_fToActive;      // [s], 0 once the seeker is on
	float m_fToImpact;      // [s], -1 if it will not get there
	float m_fPole;          // [m] how far the target is when the next of the two happens
	float m_fEnded;         // when it was gone, 0 while it flies
}

class ISA_FC_FireControl
{
	protected static const float MILE = 1852;
	protected static const float GUN_RANGE = 1220;       // [m] effective, 4000 ft
	protected static const float BURST = 0.1;            // [s] between the orders to the gun

	protected ISA_FC_AircraftComponent m_Plane;
	protected ISA_FC_CombatData m_Combat;
	ref ISA_FC_Radar m_Radar;
	ref ISA_FC_MaverickSight m_Maverick = new ISA_FC_MaverickSight();
	ref ISA_FC_HarmSight m_Harm = new ISA_FC_HarmSight();
	ref ISA_FC_Hts m_Hts = new ISA_FC_Hts();
	ref ISA_FC_TargetPod m_Pod = new ISA_FC_TargetPod();
	ISA_FC_ESoi m_eSoi = ISA_FC_ESoi.FCR;
	bool m_bPodPage;                     // the right display keeps showing the pod
	bool m_bLaserArm;
	bool m_bRadarOff;                    // its power switch
	bool m_bLasing;                      // the pod's laser is firing
	protected static const float LASE_AFTER = 4;    // [s] and stays on past it
	protected float m_fLaseFrom;
	protected float m_fLaseUntil;
	protected float m_fLaseWait;
	protected float m_fFovPressed;
	protected float m_fTmsRight = -1;    // [s] how long the pod's area / inertial switch has been held

	protected ISA_FC_EMaster m_eBase = ISA_FC_EMaster.NAV;       // NAV, AA or AG
	protected ISA_FC_EMaster m_eOverride = ISA_FC_EMaster.NAV;   // DGFT or MSL, NAV: none
	bool m_bArm;
	bool m_bSimulate;                    // master arm at SIMULATE: all is shown, nothing leaves
	bool m_bInhibit;                     // the stores stations or the computer are without power
	bool m_bMavPower;                    // the Mavericks are powered from the stores page
	float m_fMavWarm;                    // [s] how long they have been
	bool m_bHarmPower;
	static const float MAV_WARM = 180;   // [s] gyro and detector of a Maverick coming up
	bool m_bPodPower = true;             // the right chin station
	protected bool m_bPodWasOn;
	protected string m_sPodLog;
	protected float m_fPodLog;
	bool m_bBackupRelease;               // the ALT REL button, a second pickle

	// how unguided bombs leave, as set on the stores display
	bool m_bPair;                        // from both sides at once
	int m_iPulses = 1;                   // releases for one press of the button
	int m_iSpacing = 150;                // [ft] between them on the ground
	int m_iFuze;                         // 0 NSTL, 1 NOSE, 2 TAIL
	protected int m_iPulsesLeft;
	protected float m_fPulseWait;

	// selective jettison
	bool m_bJettisonPage;
	int m_iJettison;                     // one bit for each station chosen
	bool m_bAaGun;                       // A-A: gun instead of missiles
	ISA_FC_EDelivery m_eDelivery = ISA_FC_EDelivery.CCIP;
	protected string m_sAaMissile = "AIM120C";
	protected string m_sMslMissile = "AIM120C";
	protected string m_sDgftMissile = "AIM9M";
	string m_sGround = "MK82";
	protected ref array<int> m_aRadarMode = {};     // each master mode keeps its radar mode

	// gun
	protected float m_fSpin;
	protected float m_fRounds;
	protected float m_fBurst;
	bool m_bFiring;
	protected bool m_bTriggerDown;
	protected bool m_bPickleDown;

	// what the sights show
	bool m_bImpact;                      // CCIP and strafe: where it would come down
	vector m_vImpact;
	float m_fImpactTime;
	bool m_bDesignated;                  // CCRP: a point has been designated
	bool m_bInZone;                      // satellite guided bomb: it can reach the point from here
	vector m_vTarget;
	float m_fToRelease = -1;             // [s]
	float m_fSteer;                      // [deg] to the right of the track
	protected float m_fAlong;            // [m] still short of the release point
	protected bool m_bReleased;
	RplId m_Seeker = RplId.Invalid();    // what the heat seeker has locked
	bool m_bSeekerLive;                  // a heat seeking missile is chosen and listening
	bool m_bUncaged;                     // let go of the nose, it follows what it had
	protected RplId m_Followed = RplId.Invalid();
	float m_fRangeMax;                   // launch zone against the target of interest [m]
	float m_fRangeEscape;
	float m_fRangeMin;
	protected float m_fZoneWait;
	float m_fPreActive = -1;             // [s] what a missile fired now would take
	float m_fPreImpact = -1;
	float m_fPrePole;                    // [m]
	ref array<ref ISA_FC_Flyout> m_aFlyouts = {};
	protected float m_fFlyoutWait;
	bool m_bPipper;
	vector m_vPipper;
	ref array<vector> m_aFunnel = {};    // where rounds fired now are, at rising distance

	//------------------------------------------------------------------------------------------------
	void ISA_FC_FireControl(ISA_FC_AircraftComponent plane)
	{
		m_Plane = plane;
		m_Combat = plane.GetData().m_Combat;
		m_Radar = new ISA_FC_Radar(m_Combat.m_Radar);
		m_aRadarMode = {ISA_FC_ERadar.RWS, ISA_FC_ERadar.RWS, ISA_FC_ERadar.GM, ISA_FC_ERadar.ACM20, ISA_FC_ERadar.RWS};
	}

	ISA_FC_EMaster Master()
	{
		if (m_eOverride != ISA_FC_EMaster.NAV)
			return m_eOverride;
		return m_eBase;
	}

	//! \return true while air to air missiles are what the release button and the sight are for
	bool Missiles()
	{
		ISA_FC_EMaster master = Master();
		return master == ISA_FC_EMaster.MSL || master == ISA_FC_EMaster.DGFT || master == ISA_FC_EMaster.AA && !m_bAaGun;
	}

	//! \return true while the gun is selected
	bool Gun()
	{
		ISA_FC_EMaster master = Master();
		return master == ISA_FC_EMaster.DGFT || master == ISA_FC_EMaster.AA && m_bAaGun
			|| master == ISA_FC_EMaster.AG && m_eDelivery == ISA_FC_EDelivery.STRF;
	}

	bool Bombs()
	{
		return Selected(ISA_FC_EWeapon.BOMB);
	}

	bool Maverick()
	{
		return Selected(ISA_FC_EWeapon.MAVERICK);
	}

	//! The PWR button of the stores page, for the missile selected
	void TogglePower()
	{
		if (m_bInhibit)
			return;
		if (Maverick())
			m_bMavPower = !m_bMavPower;
		else if (Harm())
			m_bHarmPower = !m_bHarmPower;
	}

	bool Harm()
	{
		return Selected(ISA_FC_EWeapon.HARM);
	}

	//! A-G with a store of this kind selected
	protected bool Selected(ISA_FC_EWeapon kind)
	{
		if (Master() != ISA_FC_EMaster.AG || m_eDelivery == ISA_FC_EDelivery.STRF)
			return false;
		ISA_FC_WeaponData weapon = GroundData();
		return weapon && weapon.m_eKind == kind;
	}

	ISA_FC_WeaponData GroundData()
	{
		return m_Combat.m_Arsenal.Weapon(m_sGround);
	}

	//! Where the pod's turret is
	vector PodEye()
	{
		ISA_FC_State state = m_Plane.GetState();
		int station = m_Plane.GetLoadout().PodStation(m_Combat);
		if (station < 0)
			return state.m_vPosition;
		vector at = m_Combat.m_aStations[station].m_vPosition - m_Plane.GetData().m_Mass.m_vCentreOfGravity;
		return state.m_vPosition + state.Turned(at + Vector(0, -0.35, 1.2));
	}

	protected bool AirMaster()
	{
		ISA_FC_EMaster master = Master();
		return master == ISA_FC_EMaster.AA || master == ISA_FC_EMaster.DGFT || master == ISA_FC_EMaster.MSL;
	}

	//! \return true while the keys speak to the pod
	bool PodSoi()
	{
		return m_eSoi == ISA_FC_ESoi.TGP;
	}

	//! \return true while they speak to the seeker of the weapon
	bool WeaponSoi()
	{
		return m_eSoi == ISA_FC_ESoi.WPN && (Maverick() || Harm());
	}

	//! \return true while they speak to the HARM targeting system
	bool HadSoi()
	{
		return m_eSoi == ISA_FC_ESoi.HAD && m_Hts.Active();
	}

	//! The next radar of the HARM targeting system becomes the target point, and a HARM goes to it as a place
	void HandOver()
	{
		ISA_FC_Target target = m_Hts.Step();
		if (!target)
			return;
		DropGroundTrack();
		m_Pod.Slave();
		m_vTarget = target.At(ISA_FC_Sensor.Now());
		m_bDesignated = true;
		m_Harm.m_Selected = target.m_Id;
		if (Harm())
			m_Harm.m_eMode = ISA_FC_EHarm.POS;
	}

	//! The sensor of interest: radar, pod, HARM targeting system, weapon, as far as there are any
	void CycleSoi()
	{
		if (m_eSoi == ISA_FC_ESoi.FCR && m_Pod.m_bAboard)
			m_eSoi = ISA_FC_ESoi.TGP;
		else if ((m_eSoi == ISA_FC_ESoi.FCR || m_eSoi == ISA_FC_ESoi.TGP) && m_Hts.Active())
			m_eSoi = ISA_FC_ESoi.HAD;
		else if (m_eSoi != ISA_FC_ESoi.WPN && (Maverick() || Harm()))
			m_eSoi = ISA_FC_ESoi.WPN;
		else
			m_eSoi = ISA_FC_ESoi.FCR;
		if (m_eSoi == ISA_FC_ESoi.TGP)
			m_bPodPage = true;
		else if (m_eSoi == ISA_FC_ESoi.WPN)
			m_bPodPage = false;
	}

	protected void WeaponSelected()
	{
		if (Maverick() || Harm())
		{
			m_eSoi = ISA_FC_ESoi.WPN;
			m_bPodPage = false;
		}
		else if (m_eSoi == ISA_FC_ESoi.WPN)
			m_eSoi = ISA_FC_ESoi.FCR;
	}

	//! The radar lets its ground target go: the system point is someone else's now
	protected void DropGroundTrack()
	{
		if (!m_Radar.IsAirMode())
			m_Radar.m_Bug = RplId.Invalid();
	}

	//! The air to air missile selected in this master mode
	string Missile()
	{
		if (Master() == ISA_FC_EMaster.DGFT)
			return m_sDgftMissile;
		if (Master() == ISA_FC_EMaster.MSL)
			return m_sMslMissile;
		return m_sAaMissile;
	}

	ISA_FC_WeaponData MissileData()
	{
		return m_Combat.m_Arsenal.Weapon(Missile());
	}

	protected void SetMissile(string weapon)
	{
		if (Master() == ISA_FC_EMaster.DGFT)
			m_sDgftMissile = weapon;
		else if (Master() == ISA_FC_EMaster.MSL)
			m_sMslMissile = weapon;
		else
			m_sAaMissile = weapon;
	}

	//------------------------------------------------------------------------------------------------
	protected void Remember()
	{
		if (m_Radar.m_eMode != ISA_FC_ERadar.AGR)
			m_aRadarMode[Master()] = m_Radar.m_eMode;
	}

	protected void Recall()
	{
		ISA_FC_ERadar mode = m_aRadarMode[Master()];
		// visual deliveries have the radar ranging on what is looked at
		if (Bombs() && m_eDelivery != ISA_FC_EDelivery.CCRP
			|| Master() == ISA_FC_EMaster.AG && m_eDelivery == ISA_FC_EDelivery.STRF)
			mode = ISA_FC_ERadar.AGR;
		m_Radar.SetMode(mode);
		m_fZoneWait = 0;
		// a weapon with a seeker takes the keys as it comes up
		WeaponSelected();
	}

	void PressAA()
	{
		m_bJettisonPage = false;
		Remember();
		if (m_eBase == ISA_FC_EMaster.AA)
			m_eBase = ISA_FC_EMaster.NAV;
		else
			m_eBase = ISA_FC_EMaster.AA;
		Recall();
	}

	void PressAG()
	{
		m_bJettisonPage = false;
		Remember();
		if (m_eBase == ISA_FC_EMaster.AG)
			m_eBase = ISA_FC_EMaster.NAV;
		else
			m_eBase = ISA_FC_EMaster.AG;
		Recall();
	}

	void PressOverride(ISA_FC_EMaster mode)
	{
		m_bJettisonPage = false;
		Remember();
		if (m_eOverride == mode)
			m_eOverride = ISA_FC_EMaster.NAV;
		else
			m_eOverride = mode;
		Recall();
	}

	//! Where the dogfight switch of the throttle stands. NAV: in the middle
	ISA_FC_EMaster OverrideMode()
	{
		return m_eOverride;
	}

	void ToggleArm()
	{
		m_bArm = !m_bArm;
		m_bSimulate = false;
	}

	//! A-A: missiles or gun. A-G: the next way of using what is selected, the gun being the last
	void CycleSubMode()
	{
		if (Master() == ISA_FC_EMaster.AA)
		{
			m_bAaGun = !m_bAaGun;
			return;
		}
		if (Master() != ISA_FC_EMaster.AG)
			return;
		Remember();
		if (Maverick() && m_Maverick.m_eMode != ISA_FC_EMaverick.BORE)
		{
			m_Maverick.CycleMode();
		}
		else if (Harm() && m_Harm.m_eMode == ISA_FC_EHarm.HAS)
		{
			m_Harm.m_eMode = ISA_FC_EHarm.POS;
		}
		else if (Maverick() || Harm())
		{
			m_Maverick.m_eMode = ISA_FC_EMaverick.PRE;
			m_Maverick.Reset();
			m_Harm.m_eMode = ISA_FC_EHarm.HAS;
			m_eDelivery = ISA_FC_EDelivery.STRF;
		}
		else
		{
			m_eDelivery = (m_eDelivery + 1) % 3;
		}
		Recall();
	}

	//! The next kind of missile or bomb
	void StepWeapon()
	{
		ISA_FC_Loadout loadout = m_Plane.GetLoadout();
		if (Master() == ISA_FC_EMaster.AG)
		{
			Remember();
			m_sGround = loadout.NextWeapon(m_Combat, m_sGround, false);
			m_Maverick.Reset();
			Recall();
		}
		else if (Master() != ISA_FC_EMaster.NAV)
			SetMissile(loadout.NextWeapon(m_Combat, Missile(), true));
	}

	void CycleRadarMode()
	{
		ISA_FC_ERadar mode = m_Radar.m_eMode;
		if (mode == ISA_FC_ERadar.AGR)
			return;
		if (mode == ISA_FC_ERadar.GM)
			mode = ISA_FC_ERadar.SAR;
		else if (mode == ISA_FC_ERadar.SAR)
			mode = ISA_FC_ERadar.GMT;
		else if (mode == ISA_FC_ERadar.GMT)
			mode = ISA_FC_ERadar.SEA;
		else if (mode == ISA_FC_ERadar.SEA)
			mode = ISA_FC_ERadar.GM;
		else if (mode == ISA_FC_ERadar.BORE)
			mode = ISA_FC_ERadar.RWS;
		else
			mode = mode + 1;
		// from navigation the ground modes are in reach too
		if (Master() == ISA_FC_EMaster.NAV && m_Radar.m_eMode == ISA_FC_ERadar.BORE)
			mode = ISA_FC_ERadar.GM;
		else if (Master() == ISA_FC_EMaster.NAV && m_Radar.m_eMode == ISA_FC_ERadar.SEA)
			mode = ISA_FC_ERadar.RWS;
		m_Radar.SetMode(mode);
	}

	float m_fBoresighted = -10;      // when the boresight button last took

	protected bool PodHolds()
	{
		return m_Pod.Active() && !m_Pod.m_bAir && m_Pod.m_eTrack != ISA_FC_EPodTrack.SLAVE;
	}

	//! BSGT: the pod holds a target and the missile has been walked onto the same one and locked. What is left between
	//! the two lines of sight is what this station's missile will be off by from now on
	void Boresight()
	{
		ISA_FC_Loadout loadout = m_Plane.GetLoadout();
		int station = loadout.NextStation(m_Combat, m_sGround);
		if (!Maverick() || station < 0 || !m_Maverick.m_bLocked || !PodHolds())
			return;
		loadout.SetBore(station, m_Maverick.OffFrom(m_Plane.GetState(), m_Pod.m_vPoint, PodEye()));
		m_fBoresighted = ISA_FC_Sensor.Now();
	}

	//! The picture and the boresight go over to the missile on the next station
	void StepStation()
	{
		m_Plane.GetLoadout().StepStation(m_Combat, m_sGround);
		m_Maverick.Reset();
	}

	//! The station number of the missile whose picture is shown
	int MaverickStation()
	{
		int station = m_Plane.GetLoadout().NextStation(m_Combat, m_sGround);
		if (station < 0)
			return 0;
		return m_Combat.m_aStations[station].m_iNumber;
	}

	//! Target management forward
	void Designate()
	{
		if (HadSoi())
		{
			HandOver();
			return;
		}
		if (PodSoi())
		{
			if (m_Pod.Active())
				m_Pod.TrackPoint(PodEye());
			return;
		}
		if (WeaponSoi() && Maverick())
		{
			m_Maverick.Lock(m_Plane.GetOwner().GetWorld(), m_Plane.GetState(), GroundData());
			// what the seeker holds is the target of everything else too
			// but not while the pod holds its own: that is what the missile is boresighted against
			if (m_Maverick.m_bLocked && !PodHolds())
			{
				m_vTarget = m_Maverick.m_vPoint;
				m_bDesignated = true;
			}
			return;
		}
		if (WeaponSoi() && Harm() && m_Harm.m_eMode == ISA_FC_EHarm.HAS)
		{
			m_Harm.Step();
			return;
		}
		// a ground target of the radar takes the pod off whatever it holds
		if (!m_Radar.IsAirMode())
			m_Pod.Slave();
		// on the image the cursor gives a place: the target point for the satellite guided bombs
		if (m_Radar.m_eMode == ISA_FC_ERadar.SAR)
		{
			if (!m_Radar.m_bImage || !m_Radar.m_Sar.Done())
				return;
			m_vTarget = m_Radar.PatchPoint();
			m_bDesignated = true;
			return;
		}
		bool took = m_Radar.Designate();
		if (m_Radar.IsAirMode() || took)
			return;
		// nothing under the cursor: the ground there is the target
		ISA_FC_State state = m_Plane.GetState();
		float azimuth = m_Radar.m_fCursorAzimuth * Math.DEG2RAD;
		vector ahead = ISA_FC_Radar.Level(state);
		vector aside = Vector(ahead[2], 0, -ahead[0]);
		float range = m_Radar.m_fCursorRange * m_Radar.ScaleMiles() * MILE;
		m_vTarget = state.m_vPosition + ahead * (Math.Cos(azimuth) * range) + aside * (Math.Sin(azimuth) * range);
		m_vTarget[1] = ISA_FC_Sensor.Surface(m_Plane.GetOwner().GetWorld(), m_vTarget);
		m_bDesignated = true;
	}

	//! Target management aft
	void Reject()
	{
		if (HadSoi())
		{
			m_Hts.m_Selected = RplId.Invalid();
			m_bDesignated = false;
		}
		else if (PodSoi())
		{
			// from a track back to slaved; slaved already, the system point is let go
			if (m_Pod.m_eTrack == ISA_FC_EPodTrack.SLAVE && !m_Pod.m_bSnowplow && !m_Pod.m_bLst)
			{
				DropGroundTrack();
				m_bDesignated = false;
			}
			m_Pod.m_bSnowplow = false;
			m_Pod.Slave();
		}
		else if (WeaponSoi() && Maverick())
			m_Maverick.Slaved();
		else if (WeaponSoi() && Harm() && m_Harm.m_eMode == ISA_FC_EHarm.HAS)
			m_Harm.m_Selected = RplId.Invalid();
		else if (Master() == ISA_FC_EMaster.AG && m_bDesignated && m_Radar.m_Bug == RplId.Invalid())
			m_bDesignated = false;
		else
			m_Radar.Reject();
	}

	//------------------------------------------------------------------------------------------------
	//! The cursor keys go to the sensor of interest
	void Slew(float across, float away, float dt)
	{
		BaseWorld world = m_Plane.GetOwner().GetWorld();
		if (PodSoi())
		{
			// slaved, moving the pod moves the system point with it
			if (m_Pod.Slew(world, PodEye(), across, away, dt) && !m_Pod.m_bAir && !m_Pod.m_bSnowplow)
			{
				DropGroundTrack();
				m_vTarget = m_Pod.m_vPoint;
				m_bDesignated = true;
			}
			return;
		}
		m_Pod.Slew(world, vector.Zero, 0, 0, dt);
		// the HARM targeting system has no cursor
		if (HadSoi())
			return;
		if (WeaponSoi() && Maverick())
			m_Maverick.Slew(world, m_Plane.GetState(), across, away, dt);
		else
			m_Radar.Slew(across, away, dt);
	}

	//! The next target. With the pod as sensor of interest this switch is TargetSwitch instead
	void StepTarget()
	{
		if (PodSoi())
			return;
		if (HadSoi())
		{
			HandOver();
			return;
		}
		if (WeaponSoi() && Harm() && m_Harm.m_eMode == ISA_FC_EHarm.HAS)
		{
			m_Harm.Step();
			return;
		}
		m_Radar.Retake();
		m_Radar.Step();
	}

	//! Pod: let go within half a second for area track, held longer for inertial track
	void TargetSwitch(bool held, float dt)
	{
		if (!PodSoi() || !m_Pod.Active())
		{
			m_fTmsRight = -1;
			return;
		}
		if (held)
		{
			if (m_fTmsRight < 0)
				m_fTmsRight = 0;
			bool short_ = m_fTmsRight < 0.5;
			m_fTmsRight += dt;
			if (short_ && m_fTmsRight >= 0.5)
				m_Pod.TrackInertial();
			return;
		}
		if (m_fTmsRight >= 0 && m_fTmsRight < 0.5)
			m_Pod.TrackArea();
		m_fTmsRight = -1;
	}

	void CycleSensorOrRadar()
	{
		if (PodSoi())
			m_Pod.CycleSensor();
		else
			CycleRadarMode();
	}

	//! Field of view: of the pod (twice quickly: extended range), of the seeker, or the radar's azimuth
	void NarrowOrWiden()
	{
		if (PodSoi())
		{
			float now = ISA_FC_Sensor.Now();
			if (now - m_fFovPressed < 0.5)
			{
				m_Pod.CycleFov(-1);
				m_Pod.ToggleXr();
				m_fFovPressed = 0;
			}
			else
			{
				m_Pod.CycleFov(1);
				m_fFovPressed = now;
			}
		}
		else if (WeaponSoi() && Maverick())
			m_Maverick.m_bNarrow = !m_Maverick.m_bNarrow;
		else
			m_Radar.CycleAzimuth();
	}

	void BarsOrSpotTracker()
	{
		if (PodSoi())
			m_Pod.ToggleSpotTracker();
		else
			m_Radar.CycleBars();
	}

	//! The antenna knob: with the pod as sensor of interest, its zoom
	void Knob(float way, float dt)
	{
		if (PodSoi())
			m_Pod.Zoom(way, dt);
		else
			m_Radar.Tilt(way, dt);
	}

	void ToggleSnowplow()
	{
		m_Pod.ToggleSnowplow();
	}

	void TogglePodStandby()
	{
		m_Pod.m_bOverride = !m_Pod.m_bOverride;
	}

	void ToggleLaser()
	{
		m_bLaserArm = !m_bLaserArm;
	}

	//------------------------------------------------------------------------------------------------
	//! To be read in the log while the picture is being got right: each change, and the warming every 20 s
	protected void PodLog(float dt)
	{
		string now = string.Format("aboard %1, power %2, page %3, soi %4, ready %5, standby %6",
			m_Pod.m_bAboard, m_bPodPower, m_bPodPage, m_eSoi, m_Pod.Ready(), m_Pod.m_bOverride);
		m_fPodLog -= dt;
		if (now == m_sPodLog && (m_fPodLog > 0 || m_Pod.Ready() || !m_bPodPower))
			return;
		m_sPodLog = now;
		m_fPodLog = 20;
		PrintFormat("[ISA_FC] tgp: %1, warm %2", now, m_Pod.Warm());
	}

	//! Keeps the pod and the system point of interest together
	protected void Pod(ISA_FC_State state, BaseWorld world, float dt)
	{
		ISA_FC_Loadout loadout = m_Plane.GetLoadout();
		int station = loadout.PodStation(m_Combat);
		m_Pod.m_bAboard = station >= 0;
		if (m_Pod.m_bAboard)
			m_Pod.m_fStartTime = m_Combat.m_Arsenal.Store(loadout.m_aStores[station]).m_fStartTime;
		else if (m_eSoi == ISA_FC_ESoi.TGP)
			m_eSoi = ISA_FC_ESoi.FCR;
		if (!m_Pod.m_bAboard)
			m_bPodPage = false;
		if (m_eSoi == ISA_FC_ESoi.WPN && !Maverick() && !Harm())
			m_eSoi = ISA_FC_ESoi.FCR;

		vector eye = PodEye();
		vector aim;
		bool free = false;
		bool target = false;
		ISA_FC_Track bug = m_Radar.Bugged();
		if (AirMaster())
		{
			// on the radar's target, else where the radar's cursor and antenna point
			if (bug && m_Radar.IsAirMode())
			{
				aim = bug.At(ISA_FC_Sensor.Now());
				target = true;
			}
			else
			{
				free = true;
				vector ahead = ISA_FC_Radar.Level(state);
				vector aside = Vector(ahead[2], 0, -ahead[0]);
				float turn = m_Radar.m_fCursorAzimuth * Math.DEG2RAD;
				float rise = m_Radar.m_fElevation * Math.DEG2RAD;
				vector way = (ahead * Math.Cos(turn) + aside * Math.Sin(turn)) * Math.Cos(rise) + vector.Up * Math.Sin(rise);
				aim = eye + way * 20000;
			}
		}
		else if (bug && !m_Radar.IsAirMode() && m_Pod.m_eTrack == ISA_FC_EPodTrack.SLAVE)
		{
			aim = bug.At(ISA_FC_Sensor.Now());
			target = true;
		}
		else if (m_bImpact)
			aim = m_vImpact;
		else if (m_bDesignated)
		{
			aim = m_vTarget;
			target = true;
		}
		else
		{
			// with nothing designated it starts looking straight ahead of the nose
			aim = eye + state.m_vForward * 2000;
			free = true;
		}
		m_Pod.m_bFree = free;
		m_Pod.m_bTarget = target;
		m_Pod.Update(world, state, eye, dt, AirMaster(), aim);

		// switching the pod on brings its page up, so that it is seen warming
		bool on = m_bPodPower && m_Pod.m_bAboard;
		if (on && !m_bPodWasOn)
			m_bPodPage = true;
		m_bPodWasOn = on;
		PodLog(dt);

		// a pod that holds something decides where the system point is
		if (m_Pod.Active() && !m_Pod.m_bAir && (m_Pod.m_eTrack != ISA_FC_EPodTrack.SLAVE || m_Pod.m_bSpotFound))
		{
			DropGroundTrack();
			m_vTarget = m_Pod.m_vPoint;
			m_bDesignated = true;
		}
	}

	//! The pod's laser: armed, it fires as long as the trigger is held, where the trigger has no gun or missile to fire,
	//! and by itself for the end of the fall of a laser guided bomb released on a designated point
	protected void Lase(BaseWorld world, ISA_FC_State state, bool trigger, float dt)
	{
		m_fLaseWait -= dt;
		float now = ISA_FC_Sensor.Now();
		bool held = trigger && !AirMaster() && !Gun();
		bool timed = now >= m_fLaseFrom && now < m_fLaseUntil;
		m_bLasing = (held || timed) && m_bLaserArm && m_bPodPower && !m_bInhibit && !state.m_bOnGround && !state.m_bCrashed
			&& m_Pod.CanLase(world, PodEye());
		if (!m_bLasing || m_fLaseWait > 0)
			return;
		m_fLaseWait = 0.2;
		m_Plane.RequestLase(m_Pod.m_vPoint);
	}

	void Update(float dt, bool trigger, bool pickle)
	{
		ISA_FC_State state = m_Plane.GetState();
		ISA_FC_Loadout loadout = m_Plane.GetLoadout();
		BaseWorld world = m_Plane.GetOwner().GetWorld();
		ISA_FC_Contacts.Prune();
		m_Radar.Update(state, dt, !state.m_bOnGround && !state.m_bCrashed && !m_bRadarOff);

		// a spent kind of weapon gives way to the next
		if (loadout.Count(m_Combat, Missile()) == 0)
			SetMissile(loadout.NextWeapon(m_Combat, Missile(), true));
		if (loadout.Count(m_Combat, m_sGround) == 0)
		{
			string next = loadout.NextWeapon(m_Combat, m_sGround, false);
			if (next != m_sGround)
			{
				m_sGround = next;
				m_Maverick.Reset();
				if (Master() == ISA_FC_EMaster.AG)
					Recall();
			}
		}

		Seeker(state);
		Zone(state, dt);
		CountDown(state, dt);
		Bombsight(state, world, dt);
		Gunsight(state, world);
		Pod(state, world, dt);
		m_Hts.Update(state, loadout.HasHts(m_Combat), dt);
		if (m_eSoi == ISA_FC_ESoi.HAD && !m_Hts.Active())
			m_eSoi = ISA_FC_ESoi.FCR;
		// without power at the stations nothing stays switched on, and a Maverick starts warming again
		if (m_bInhibit)
		{
			m_bMavPower = false;
			m_bHarmPower = false;
		}
		if (m_bMavPower)
			m_fMavWarm += dt;
		else
			m_fMavWarm = 0;
		m_Maverick.m_bOn = m_fMavWarm >= MAV_WARM;
		m_Harm.m_bOn = m_bHarmPower;
		if (!m_Maverick.m_bOn)
			m_Maverick.Reset();
		if (Maverick() && m_Maverick.m_bOn)
		{
			int station = loadout.NextStation(m_Combat, m_sGround);
			vector bore;
			if (station >= 0)
			{
				bore = loadout.Bore(station);
				m_Maverick.m_vRail = m_Combat.m_aStations[station].m_vPosition
					+ m_Combat.m_aStations[station].Canted(loadout.HangPoint(m_Combat, station, loadout.m_aLeft[station] - 1));
			}
			m_Maverick.Update(world, state, GroundData(), m_bDesignated, m_vTarget, bore, PodEye());
			if (PodHolds())
				m_Maverick.Handoff(world, state, GroundData(), m_Pod.m_vPoint, PodEye(), dt);
		}
		if (Harm())
			m_Harm.Update(state, GroundData(), m_bDesignated, m_vTarget);
		Lase(world, state, trigger, dt);

		bool free = !state.m_bOnGround && !state.m_bCrashed && m_bArm && !m_bInhibit;
		pickle = pickle || m_bBackupRelease;
		// on the jettison page the button throws off what is chosen, armed or not, with the wheels up
		if (m_bJettisonPage)
		{
			free = false;
			if (pickle && !m_bPickleDown && m_iJettison != 0 && !state.m_bOnGround && !state.m_bCrashed && state.m_fGear < 0.5)
			{
				m_Plane.RequestStationJettison(m_iJettison);
				m_iJettison = 0;
			}
		}
		Ripple(state, free && pickle, dt);
		bool pulled = trigger && !m_bTriggerDown;
		bool picked = pickle && !m_bPickleDown;
		m_bTriggerDown = trigger;
		m_bPickleDown = pickle;
		if (!pickle)
			m_bReleased = false;

		Shoot(dt, trigger && free && Gun() && loadout.m_iRounds > 0);

		if (!free)
			return;
		if (Missiles() && (picked || pulled && !Gun()))
			Launch(state);
		if (picked && (Maverick() || Harm()) && loadout.Count(m_Combat, m_sGround) > 0)
			LaunchGround();
		if (!Bombs() || loadout.Count(m_Combat, m_sGround) == 0)
			return;
		ISA_FC_WeaponData bomb = m_Combat.m_Arsenal.Weapon(m_sGround);
		if (bomb && bomb.m_bGps)
		{
			// told where to go, it can be let go from anywhere: whether it gets there is on the display (m_bInZone)
			if (picked && m_eDelivery == ISA_FC_EDelivery.CCRP && m_bDesignated)
				m_Plane.RequestLaunch(m_sGround, RplId.Invalid(), m_vTarget);
		}
		else if (m_eDelivery == ISA_FC_EDelivery.CCIP && picked)
			Release();
		// computed release: the button held gives consent, the computer picks the moment
		else if (m_eDelivery == ISA_FC_EDelivery.CCRP && pickle && !m_bReleased && m_bDesignated
			&& m_fToRelease >= 0 && m_fToRelease <= 0.05 && Math.AbsFloat(m_fSteer) < 10)
		{
			m_bReleased = true;
			Release();
		}
	}

	//! The first pulse of a release; the rest follow while the button is held
	protected void Release()
	{
		Pulse();
		m_iPulsesLeft = m_iPulses - 1;
		m_fPulseWait = 0;
	}

	//! A laser guided bomb has been let go: when the laser is to come on for it
	protected void TimeLaser()
	{
		ISA_FC_WeaponData bomb = m_Combat.m_Arsenal.Weapon(m_sGround);
		if (!bomb || bomb.m_eSeeker != ISA_FC_ESeeker.LASER || m_eDelivery != ISA_FC_EDelivery.CCRP || !m_bLaserArm)
			return;
		ISA_FC_State state = m_Plane.GetState();
		vector point;
		float time;
		ISA_FC_Ordnance.Impact(m_Plane.GetOwner().GetWorld(), bomb, null, state.m_vPosition, state.m_vVelocity, 90, point, time);
		float now = ISA_FC_Sensor.Now();
		float from = now + Math.Max(0, time - ISA_FC_Laser.s_iLaserTime);
		// with others still on the way it keeps the earliest start and the latest end
		if (now >= m_fLaseUntil || from < m_fLaseFrom)
			m_fLaseFrom = from;
		m_fLaseUntil = Math.Max(m_fLaseUntil, now + time + LASE_AFTER);
	}

	protected void Pulse()
	{
		TimeLaser();
		m_Plane.RequestBomb(m_sGround);
		if (m_bPair && m_Plane.GetLoadout().Count(m_Combat, m_sGround) > 1)
			m_Plane.RequestBomb(m_sGround);
	}

	protected void Ripple(ISA_FC_State state, bool held, float dt)
	{
		if (m_iPulsesLeft <= 0)
			return;
		if (!held || !Bombs() || m_Plane.GetLoadout().Count(m_Combat, m_sGround) == 0)
		{
			m_iPulsesLeft = 0;
			return;
		}
		// so far apart on the ground at this speed over it
		float over = Math.Sqrt(state.m_vVelocity[0] * state.m_vVelocity[0] + state.m_vVelocity[2] * state.m_vVelocity[2]);
		float apart = Math.Clamp(m_iSpacing * 0.3048 / Math.Max(50, over), 0.03, 3);
		m_fPulseWait += dt;
		if (m_fPulseWait < apart)
			return;
		m_fPulseWait -= apart;
		m_iPulsesLeft--;
		Pulse();
	}

	//! May the stores of this station be thrown off: tanks and what is used against the ground
	bool Jettisonable(int station)
	{
		ISA_FC_StoreData store = m_Combat.m_Arsenal.Store(m_Plane.GetLoadout().m_aStores[station]);
		if (!store)
			return false;
		if (store.m_fFuel > 0)
			return true;
		ISA_FC_WeaponData weapon = m_Combat.m_Arsenal.Weapon(store.m_sWeapon);
		return weapon && !weapon.IsAirToAir();
	}

	void ToggleJettisonPage()
	{
		m_bJettisonPage = !m_bJettisonPage;
		m_iJettison = 0;
	}

	//! Chooses or drops the station of this number, if there is something on it to throw off
	void ChooseJettison(int number)
	{
		for (int i = 0; i < m_Combat.m_aStations.Count(); i++)
		{
			if (m_Combat.m_aStations[i].m_iNumber != number || !Jettisonable(i))
				continue;
			int bit = 1 << i;
			if (m_iJettison & bit)
				m_iJettison &= ~bit;
			else
				m_iJettison |= bit;
		}
	}

	protected void Launch(ISA_FC_State state)
	{
		ISA_FC_WeaponData missile = MissileData();
		if (!missile || m_Plane.GetLoadout().Count(m_Combat, missile.m_sId) == 0)
			return;
		RplId target = RplId.Invalid();
		if (missile.m_eKind == ISA_FC_EWeapon.IR_MISSILE)
		{
			target = m_Seeker;
			// the next missile on the rail starts caged
			m_bUncaged = false;
		}
		else
		{
			ISA_FC_Track bug = m_Radar.Bugged();
			if (bug && m_Radar.IsAirMode())
				target = bug.m_Id;
		}
		m_Plane.RequestLaunch(missile.m_sId, target, vector.Zero);
	}

	protected void LaunchGround()
	{
		if (Maverick())
		{
			if (!m_Maverick.Ready())
				return;
			m_Plane.RequestLaunch(m_sGround, m_Maverick.m_Lock, m_Maverick.m_vPoint);
			m_Maverick.Break();
			return;
		}
		if (!m_Harm.m_bOn)
			return;
		// IN RNG is advice: it goes from any distance, given somewhere or something to go to
		if (m_Harm.m_eMode == ISA_FC_EHarm.POS)
		{
			if (m_bDesignated)
				m_Plane.RequestLaunch(m_sGround, RplId.Invalid(), m_vTarget);
			return;
		}
		ISA_FC_Target chosen = m_Harm.Chosen();
		if (chosen)
			m_Plane.RequestLaunch(m_sGround, chosen.m_Id, chosen.m_vPosition);
	}

	protected void Shoot(float dt, bool fire)
	{
		m_bFiring = fire;
		if (!fire)
		{
			m_fSpin = 0;
			m_fRounds = 0;
			m_fBurst = 0;
			return;
		}
		m_fSpin += dt;
		float speed = Math.Min(1, m_fSpin / Math.Max(0.01, m_Combat.m_Gun.m_fSpinUp));
		m_fRounds += m_Combat.m_Gun.m_fRate * speed * dt;
		m_fBurst += dt;
		if (m_fBurst < BURST || m_fRounds < 1)
			return;
		int count = m_fRounds;
		m_fRounds -= count;
		m_fBurst = 0;
		m_Plane.RequestGun(count);
	}

	//------------------------------------------------------------------------------------------------
	//! The button on the throttle: lets the seeker follow what it has caught, and cages it again
	void ToggleUncage()
	{
		if (m_bUncaged)
			m_bUncaged = false;
		else if (m_bSeekerLive && m_Seeker != RplId.Invalid())
		{
			m_bUncaged = true;
			m_Followed = m_Seeker;
		}
	}

	//! Whether the seeker can still follow it: hot enough, near enough and within what its head can turn
	protected bool Follows(ISA_FC_WeaponData missile, ISA_FC_State state, ISA_FC_Target target, float now)
	{
		vector way = target.At(now) - state.m_vPosition;
		vector sight = way.Normalized();
		float behind = vector.Dot(target.m_vForward, sight);
		if (!missile.m_bAllAspect && behind < 0.4)
			return false;
		float reach = missile.m_fSeekerRange * (0.7 + 0.3 * behind);
		if ((target.m_iFlags & ISA_FC_Target.HOT) != 0)
			reach *= 1.4;
		return way.Length() <= reach && vector.Dot(sight, state.m_vForward) > Math.Cos(missile.m_fSeekerGimbal * Math.DEG2RAD);
	}

	//! The heat seeker: laid on the radar's target if it can be, else on what stands before the nose
	protected void Seeker(ISA_FC_State state)
	{
		m_Seeker = RplId.Invalid();
		m_bSeekerLive = false;
		ISA_FC_WeaponData missile = MissileData();
		if (!Missiles() || !missile || missile.m_eKind != ISA_FC_EWeapon.IR_MISSILE
			|| m_Plane.GetLoadout().Count(m_Combat, missile.m_sId) == 0)
		{
			m_bUncaged = false;
			return;
		}
		m_bSeekerLive = true;
		float now = ISA_FC_Sensor.Now();
		if (m_bUncaged)
		{
			foreach (ISA_FC_Target followed : ISA_FC_Contacts.s_aTargets)
			{
				if (followed.m_Id == m_Followed && Follows(missile, state, followed, now))
				{
					m_Seeker = m_Followed;
					return;
				}
			}
			// lost: caged again, and searching
			m_bUncaged = false;
		}
		// with the pod holding an aircraft as sensor of interest, that is the one
		bool podded = PodSoi() && m_Pod.m_bAir && m_Pod.m_eTrack == ISA_FC_EPodTrack.POINT;
		float best = Math.Cos(Math.Max(1, missile.m_fSeekerView) * Math.DEG2RAD);
		vector bore = state.m_vForward - state.m_vUp * 0.05;     // three degrees below the nose
		bore.Normalize();
		foreach (ISA_FC_Target target : ISA_FC_Contacts.s_aTargets)
		{
			if (!target.IsAir())
				continue;
			vector way = target.At(now) - state.m_vPosition;
			float range = way.Length();
			vector sight = way.Normalized();
			// from behind it sees farthest, hot engines farther still
			float behind = vector.Dot(target.m_vForward, sight);
			if (!missile.m_bAllAspect && behind < 0.4)
				continue;
			float reach = missile.m_fSeekerRange * (0.7 + 0.3 * behind);
			if ((target.m_iFlags & ISA_FC_Target.HOT) != 0)
				reach *= 1.4;
			if (range > reach)
				continue;
			RplId wanted = m_Radar.m_Bug;
			if (podded)
				wanted = m_Pod.m_Target;
			if (target.m_Id == wanted && vector.Dot(sight, state.m_vForward) > Math.Cos(missile.m_fSeekerGimbal * Math.DEG2RAD))
			{
				m_Seeker = target.m_Id;
				return;
			}
			float on = vector.Dot(sight, bore);
			if (on > best)
			{
				best = on;
				m_Seeker = target.m_Id;
			}
		}
	}

	//! The launch zone, from the same motor and drag the missile flies with
	protected void Zone(ISA_FC_State state, float dt)
	{
		ISA_FC_Track bug = m_Radar.Bugged();
		ISA_FC_WeaponData missile = MissileData();
		if (!Missiles() || !bug || !m_Radar.IsAirMode() || !missile)
		{
			m_fRangeMax = 0;
			m_fPreActive = -1;
			m_fPreImpact = -1;
			return;
		}
		m_fZoneWait -= dt;
		if (m_fZoneWait > 0)
			return;
		m_fZoneWait = 0.5;

		vector sight = bug.At(ISA_FC_Sensor.Now()) - state.m_vPosition;
		float distance = sight.Length();
		sight.Normalize();
		float own = vector.Dot(state.m_vVelocity, sight);
		float theirs = -vector.Dot(bug.m_vVelocity, sight);      // positive: coming
		float targetSpeed = bug.m_vVelocity.Length();
		float height = (state.m_vPosition[1] + bug.m_vPosition[1]) * 0.5;

		// the same flight as the missile will make, loft and all. For the escape range the target turns away at once
		float most = ISA_FC_Ordnance.MaxRange(missile, state.m_vPosition[1], own, bug.m_vPosition[1], theirs);
		float escape = ISA_FC_Ordnance.MaxRange(missile, state.m_vPosition[1], own, bug.m_vPosition[1], -targetSpeed);
		m_fRangeMax = most;
		m_fRangeEscape = escape;
		m_fRangeMin = Math.Max(500, Math.Max(0, own + theirs) * missile.m_fArmTime * 1.5);

		m_fPreActive = -1;
		m_fPreImpact = -1;
		if (missile.m_eKind != ISA_FC_EWeapon.RADAR_MISSILE)
			return;
		ISA_FC_Ordnance.Predict(missile, 0, Math.Max(50, own) + 15, distance, theirs, height, m_fPreActive, m_fPreImpact);
		float until = m_fPreActive;
		if (m_fPreActive <= 0)
			until = m_fPreImpact;
		m_fPrePole = Apart(state, bug.At(ISA_FC_Sensor.Now()), bug.m_vVelocity, Math.Max(0, until));
	}

	//! How far apart the target and this aircraft will be, both going on as they are
	protected float Apart(ISA_FC_State state, vector target, vector velocity, float after)
	{
		return vector.Distance(target + velocity * after, state.m_vPosition + state.m_vVelocity * after);
	}

	//! Follows the radar missiles in the air
	protected void CountDown(ISA_FC_State state, float dt)
	{
		m_fFlyoutWait -= dt;
		if (m_fFlyoutWait > 0)
			return;
		m_fFlyoutWait = 0.2;
		float now = ISA_FC_Sensor.Now();
		array<ISA_FC_Shot> flying = {};
		ISA_FC_Ordnance.Flying(m_Plane.GetOwner(), flying);
		foreach (ISA_FC_Shot shot : flying)
		{
			ISA_FC_Flyout flyout = FlyoutOf(shot.m_iSerial);
			if (!flyout)
			{
				flyout = new ISA_FC_Flyout();
				flyout.m_iSerial = shot.m_iSerial;
				m_aFlyouts.Insert(flyout);
			}
			flyout.m_Target = shot.m_Target;
			vector sight = shot.m_vAim - shot.m_vPosition;
			float range = sight.Length();
			sight.Normalize();
			ISA_FC_Ordnance.Predict(shot.m_Weapon, shot.m_fTime, shot.m_vVelocity.Length(), range,
				-vector.Dot(shot.m_vAimVelocity, sight), (shot.m_vPosition[1] + shot.m_vAim[1]) * 0.5,
				flyout.m_fToActive, flyout.m_fToImpact);
			float until = flyout.m_fToActive;
			if (until <= 0)
				until = flyout.m_fToImpact;
			flyout.m_fPole = Apart(state, shot.m_vAim, shot.m_vAimVelocity, Math.Max(0, until));
		}
		for (int i = m_aFlyouts.Count() - 1; i >= 0; i--)
		{
			ISA_FC_Flyout old = m_aFlyouts[i];
			bool there = false;
			foreach (ISA_FC_Shot still : flying)
			{
				if (still.m_iSerial == old.m_iSerial)
					there = true;
			}
			if (there)
				continue;
			if (old.m_fEnded == 0)
				old.m_fEnded = now;
			else if (now - old.m_fEnded > 5)
				m_aFlyouts.Remove(i);
		}
	}

	protected ISA_FC_Flyout FlyoutOf(int serial)
	{
		foreach (ISA_FC_Flyout flyout : m_aFlyouts)
		{
			if (flyout.m_iSerial == serial)
				return flyout;
		}
		return null;
	}

	//! The one whose times are shown: of those flying, the one with longest to go to its next event. Null if none
	ISA_FC_Flyout MissileOfInterest()
	{
		ISA_FC_Flyout best;
		float longest = -2;
		foreach (ISA_FC_Flyout flyout : m_aFlyouts)
		{
			if (flyout.m_fEnded != 0)
				continue;
			float left = flyout.m_fToActive;
			if (left <= 0)
				left = flyout.m_fToImpact;
			if (left > longest)
			{
				best = flyout;
				longest = left;
			}
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	protected void Bombsight(ISA_FC_State state, BaseWorld world, float dt)
	{
		m_bImpact = false;
		float before = m_fAlong;
		float previous = m_fToRelease;
		m_fToRelease = -1;
		m_bInZone = false;
		if (!Bombs() || state.m_bOnGround)
			return;
		ISA_FC_WeaponData bomb = m_Combat.m_Arsenal.Weapon(m_sGround);
		if (!bomb)
			return;

		vector point;
		float time;
		bool falls = ISA_FC_Ordnance.Impact(world, bomb, null, state.m_vPosition, state.m_vVelocity, 60, point, time);
		if (m_eDelivery == ISA_FC_EDelivery.CCIP)
		{
			m_bImpact = falls;
			m_vImpact = point;
			m_fImpactTime = time;
			return;
		}

		// a radar track on the ground carries the designation along
		ISA_FC_Track bug = m_Radar.Bugged();
		if (bug && !m_Radar.IsAirMode())
		{
			m_vTarget = bug.At(ISA_FC_Sensor.Now());
			m_bDesignated = true;
		}
		if (!m_bDesignated)
			return;

		vector way = m_vTarget - state.m_vPosition;
		way[1] = 0;
		vector track = Vector(state.m_vVelocity[0], 0, state.m_vVelocity[2]);
		float speed = track.Length();
		if (speed < 20 || !falls)
			return;
		track = track * (1 / speed);
		vector aside = Vector(track[2], 0, -track[0]);
		m_fSteer = Math.Atan2(vector.Dot(way, aside), vector.Dot(way, track)) * Math.RAD2DEG;

		vector carry = point - state.m_vPosition;
		carry[1] = 0;
		if (bomb.m_bGps)
		{
			float along = vector.Dot(way, track);
			m_bInZone = Math.AbsFloat(m_fSteer) < 45 && along > carry.Length() * 0.4 && along < carry.Length() * 1.3;
		}
		m_fAlong = vector.Dot(way, track) - carry.Length();
		if (m_fAlong > 0)
			m_fToRelease = m_fAlong / speed;
		else if (before > 0 && previous >= 0)
			m_fToRelease = 0;
	}

	protected void Gunsight(ISA_FC_State state, BaseWorld world)
	{
		m_bPipper = false;
		m_aFunnel.Clear();
		if (!Gun() || state.m_bOnGround)
			return;
		ISA_FC_AmmoData ammo = m_Combat.m_Arsenal.Ammo(m_Plane.GetLoadout().m_iAmmo);
		vector muzzle = m_Plane.MuzzlePosition();
		vector velocity = state.m_vVelocity + state.m_vForward * ammo.m_fMuzzleSpeed;

		if (Master() == ISA_FC_EMaster.AG)
		{
			vector point;
			float time;
			m_bImpact = ISA_FC_Ordnance.Impact(world, null, ammo, muzzle, velocity, 5, point, time);
			m_vImpact = point;
			m_fImpactTime = time;
			return;
		}

		ISA_FC_Track bug = m_Radar.Bugged();
		float want = -1;
		if (bug && m_Radar.IsAirMode())
		{
			float range = vector.Distance(bug.At(ISA_FC_Sensor.Now()), muzzle);
			if (range < GUN_RANGE * 1.5)
				want = range;
		}

		// rounds fired now, as seen from where the aircraft will be: where to hold the target
		vector place = muzzle;
		vector flight = velocity;
		float elapsed = 0;
		float mark = 150;
		while (elapsed < 2 && mark <= 900)
		{
			ISA_FC_Ordnance.Fall(null, ammo, place, flight, 0.02);
			elapsed += 0.02;
			vector seen = place - state.m_vVelocity * elapsed;
			float distance = vector.Distance(seen, muzzle);
			if (distance < mark)
				continue;
			// turning, the older rounds lag behind
			vector curl = state.m_vUp * state.m_fPitchRate + state.m_vRight * state.m_fYawRate;
			m_aFunnel.Insert(seen - curl * (elapsed * distance));
			mark += 150;
		}

		if (want < 0)
			return;
		place = muzzle;
		flight = velocity;
		elapsed = 0;
		while (elapsed < 3 && vector.Distance(place - bug.m_vVelocity * elapsed, muzzle) < want)
		{
			ISA_FC_Ordnance.Fall(null, ammo, place, flight, 0.02);
			elapsed += 0.02;
		}
		// the target moves on while the rounds fly
		m_vPipper = place - bug.m_vVelocity * elapsed;
		m_bPipper = true;
	}
}

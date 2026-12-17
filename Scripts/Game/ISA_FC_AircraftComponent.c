//! An aircraft in the world: loads its data, runs the flight model on the machine that owns the motion and shows it
//! on all the others.
//!
//! Who simulates: the machine of the pilot, and the server when nobody sits in the pilot seat (or nothing has come
//! from the pilot for a while). The pilot sends the motion to the server, the server passes it on.

[ComponentEditorProps(category: "ISA FC", description: "Aircraft flown by the ISA Flight Core model")]
class ISA_FC_AircraftComponentClass : ScriptComponentClass
{
}

class ISA_FC_AircraftComponent : ScriptComponent
{
	[Attribute(desc: "Data of the airframe (Configs/Aircraft)", uiwidget: UIWidgets.ResourceNamePicker, params: "conf")]
	protected ResourceName m_sData;

	static const string PILOT_SLOT = "Pilot";

	// bits of the packed state
	protected static const int FLAG_ENGINE = 3;       // two bits
	protected static const int FLAG_GEAR_DOWN = 4;
	protected static const int FLAG_AIRBRAKE = 8;
	protected static const int FLAG_PARKING = 16;
	protected static const int FLAG_CRASHED = 32;
	protected static const int FLAG_ON_GROUND = 64;
	protected static const int FLAG_FLAPS = 128;      // two bits from here
	protected static const int FLAG_LIGHTS = 512;     // six bits from here
	protected static const int FLAG_HOOK = 32768;
	protected static const int FLAG_CANOPY = 65536;
	protected static const int FLAG_PROBE = 131072;
	protected static const int FLAG_SWEEP = 262144;
	protected static const int FLAG_GEAR_TRAVEL = 33554432;
	protected static const int FLAG_DISPLAY_OFF = 1073741824;

	protected static const float SEND_TIME = 0.05;    // [s] between the states sent

	// damage: below these shares of the hit points she smokes, then burns until she blows up
	protected static const float SMOKING = 0.6;
	protected static const float BURNING = 0.3;
	protected static const float BURN_SHARE = 0.012;  // of the hit points lost each second of fire
	protected static const ResourceName HURT_SMOKE = "{3F7B398D4D154CC9}Particles/Vehicle/Vehicle_smoke_damaged_medium_01.ptc";
	protected static const ResourceName HURT_FIRE = "{93CAB5E5559B5C32}Particles/Vehicle/Vehicle_fire_engine_big.ptc";
	protected static const ResourceName FIREBALL = "{7406A7D9F088C38D}Particles/Vehicle/Helicopter/Helicopter_Explosion.ptc";
	protected static const ResourceName WARHEAD = "{D6EF54367CECE1D9}Prefabs/Weapons/Explosives/Mine_TM62M/Mine_TM62M.et";
	protected static const float SILENCE = 2;         // [s] without word from the pilot, the server takes over
	protected static const float SNAP = 50;           // [m] a copy this far off jumps instead of gliding
	protected static const float LONGEST = 0.1;       // [s] longest frame simulated

	protected ref ISA_FC_AircraftData m_Data;
	protected ref ISA_FC_FlightModel m_Model;
	protected ref ISA_FC_State m_State = new ISA_FC_State();
	protected ISA_FC_TwinSystemsComponent m_TwinComponent;
	protected ref ISA_FC_Inputs m_Inputs = new ISA_FC_Inputs();
	protected ref ISA_FC_Environment m_Environment = new ISA_FC_Environment();
	protected ref array<IEntity> m_aOwn = {};      // what the rays pass by (Own)
	protected float m_fOwnTime = -10000;           // [ms] when it was gathered
	protected ref ISA_FC_PilotController m_Controller;
	protected ref ISA_FC_Cockpit m_ObserverPanel;
	protected ref ISA_FC_ObserverPanel m_ObserverControls;
	protected BaseCompartmentSlot m_ObserverSlot;
	// View selection is local. It must never move the character or reserve the second compartment.
	protected bool m_bSoloRear;
	protected ref array<int> m_aSwitchStates = {};
	protected ref ISA_FC_Avionics m_Avionics;

	protected RplComponent m_Rpl;
	protected BaseCompartmentManagerComponent m_Compartments;
	protected SignalsManagerComponent m_Signals;
	protected ref array<int> m_aSignals = {};

	protected float m_fRest;              // time not yet stepped
	protected float m_fSendElapsed = SEND_TIME;
	protected float m_fSilent = 1000;     // server: since the last word of the pilot
	protected float m_fStill;             // how long she has been parked and quiet
	protected ref ISA_FC_Lights m_Lights;
	protected float m_fMovementWait;
	protected vector m_vSetPosition;      // where the script last put the entity
	protected bool m_bPlaced;
	protected float m_fMovedAt = -100;    // [s] when she was last put elsewhere from outside (Game Master)
	protected vector m_vMovedTo;
	protected static const float MOVED_HOLD = 1.5;   // [s] after that, word of her old place is not believed
	protected bool m_bWreckShown;

	// armament
	protected static ref array<ISA_FC_AircraftComponent> s_aAll = {};
	protected ref ISA_FC_Loadout m_Loadout;
	protected float m_fFrontalSection;
	protected ref ISA_FC_Sensor m_Sensor;
	protected ref ISA_FC_Audio m_Audio;
	protected ref ISA_FC_Effects m_Effects;
	protected ref ISA_FC_Rwr m_Rwr;
	protected bool m_bRadarOn;                // server: as its pilot last said
	protected RplId m_RadarLock = RplId.Invalid();
	protected float m_fRadarHeard = -10;
	protected int m_iJamming;                 // server: how its jammer transmits (0 not, 1 aft only, 2 or 3 all round), as its pilot last said
	protected float m_fHealth;
	protected bool m_bShotDown;
	protected int m_iDamage;              // 0 sound, 1 smoking, 2 on fire
	protected bool m_bBlown;              // this machine has seen her blow up
	protected ref ISA_FC_Effect m_HurtSmoke;
	protected ref ISA_FC_Effect m_HurtFire;
	protected string m_sLoadMessage;      // a loadout that came with the replication
	protected ref array<IEntity> m_aHung = {};        // models on the stations
	protected ref array<string> m_aHungModel = {};    // what each of them is
	protected bool m_bStoresDirty;
	protected ref ISA_FC_Airframe m_Airframe;         // the moving parts as seen
	protected bool m_bEvents;             // the frame event has reached this one
	protected bool m_bDriving;            // this frame comes from the call queue
	protected float m_fDriven;            // [ms] when it last did

	// a copy: where the last word put her
	protected bool m_bHasTarget;
	protected bool m_bReceivedInstruments;
	protected int m_iInitialNozzles;
	protected vector m_vTargetPosition;
	protected vector m_vTargetForward;
	protected vector m_vTargetUp;

	//------------------------------------------------------------------------------------------------
	ISA_FC_AircraftData GetData()
	{
		return m_Data;
	}

	ISA_FC_State GetState()
	{
		return m_State;
	}

	ISA_FC_Inputs GetInputs()
	{
		return m_Inputs;
	}

	ISA_FC_Loadout GetLoadout()
	{
		return m_Loadout;
	}

	float FrontalSection()
	{
		if (!m_Loadout)
			return m_Data.m_Structure.m_fRadarSection;
		return m_fFrontalSection;
	}

	//! Every aircraft of this mod in the world
	static array<ISA_FC_AircraftComponent> All()
	{
		return s_aAll;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_Data = ISA_FC_AircraftData.Load(m_sData);
		if (!m_Data)
		{
			PrintFormat("[ISA_FC] cannot load aircraft data '%1'", m_sData);
			return;
		}
		BuildMesh(owner);
		SetEventMask(owner, EntityEvent.INIT | EntityEvent.FRAME | EntityEvent.POSTFRAME);
		owner.SetFlags(EntityFlags.ACTIVE, true);
		// one put into a running game has been seen to stand dead: no legs, no controls, no view
		GetGame().GetCallqueue().CallLater(Awaken, 500);
	}

	//------------------------------------------------------------------------------------------------
	//! In Game Master an aircraft put into the running game gets no frame events at all, however often it asks (seen
	//! in the log: initialised, frames 0). Then the game's call queue runs it, once a frame
	protected void Awaken()
	{
		IEntity owner = GetOwner();
		if (!owner || !m_Data || !GetGame().InPlayMode() || m_bEvents)
			return;
		PrintFormat("[ISA_FC] aircraft at %1 gets no frame events (initialised %2): running it from the call queue",
			owner.GetOrigin(), m_Model != null);
		if (!m_Model)
			EOnInit(owner);
		m_fDriven = owner.GetWorld().GetWorldTime();
		GetGame().GetCallqueue().CallLater(Drive, 0, true);
	}

	protected void Drive()
	{
		IEntity owner = GetOwner();
		// the events have come after all: they take over
		if (!owner || m_bEvents)
		{
			GetGame().GetCallqueue().Remove(Drive);
			return;
		}
		float now = owner.GetWorld().GetWorldTime();
		float timeSlice = Math.Min((now - m_fDriven) * 0.001, 0.1);
		if (timeSlice <= 0)
			return;
		m_fDriven = now;
		m_bDriving = true;
		EOnFrame(owner, timeSlice);
		EOnPostFrame(owner, timeSlice);
		m_bDriving = false;
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		if (!m_Data || !GetGame().InPlayMode())
			return;

		m_Rpl = RplComponent.Cast(owner.FindComponent(RplComponent));
		m_Compartments = BaseCompartmentManagerComponent.Cast(owner.FindComponent(BaseCompartmentManagerComponent));
		m_Signals = SignalsManagerComponent.Cast(owner.FindComponent(SignalsManagerComponent));
		if (m_Compartments && m_Data.m_Cockpit && !m_Data.m_Cockpit.m_sObserverSlot.IsEmpty())
			m_ObserverSlot = m_Compartments.FindCompartmentByName(m_Data.m_Cockpit.m_sObserverSlot);
		if (m_Data.m_Engine.m_iCount == 2)
		{
			m_TwinComponent = ISA_FC_TwinSystemsComponent.Cast(owner.FindComponent(ISA_FC_TwinSystemsComponent));
			if (m_TwinComponent)
			{
				m_State.m_Twin = m_TwinComponent.m_Systems;
				m_State.m_Twin.m_fIdleRpm = m_Data.m_Engine.m_fIdleRpm;
				if (m_iInitialNozzles) ISA_FC_FlightFrame.RestoreNozzles(m_State, m_iInitialNozzles);
			}
		}
		m_Model = new ISA_FC_FlightModel(m_Data);

		for (int i = 0; i < m_Data.m_Gear.m_aWheels.Count(); i++)
			m_Environment.m_aWheels.Insert(new ISA_FC_Contact());
		for (int p = 0; p < m_Data.m_Structure.m_aPoints.Count(); p++)
			m_Environment.m_aPoints.Insert(new ISA_FC_Contact());

		// a state that came with the replication is kept
		if (!m_bHasTarget)
			m_State.m_fFuel = m_Data.m_Mass.m_fFuelCapacity;
		if (m_Data.m_Cockpit && m_Data.m_Cockpit.m_aSwitches)
		{
			foreach (ISA_FC_SwitchData fitted : m_Data.m_Cockpit.m_aSwitches)
			{
				if (fitted.m_sId == "THR_IDLE")
					m_State.m_bDetent = true;
			}
		}
		s_aAll.Insert(this);
		m_fHealth = m_Data.m_Structure.m_fHitPoints;
		if (m_Data.m_Combat)
		{
			m_Loadout = new ISA_FC_Loadout();
			m_Loadout.Init(m_Data.m_Combat, m_Data.m_Mass.m_fFuelCapacity);
			if (!m_bHasTarget)
				m_State.m_fFuel = m_Loadout.m_fFuel;
			if (!m_sLoadMessage.IsEmpty())
				m_Loadout.Decode(m_Data.m_Combat, m_sLoadMessage, m_Data.m_Mass.m_fFuelCapacity);
			m_Sensor = new ISA_FC_Sensor();
			m_Rwr = new ISA_FC_Rwr();
			Weigh();
		}
		ReadTransform(owner);
		m_vSetPosition = owner.GetOrigin();
		m_bPlaced = true;

		BuildBody(owner);
		RegisterSignals();
		if (!System.IsConsoleApp())
		{
			m_Audio = new ISA_FC_Audio(owner);
			if (m_State.m_Twin)
				m_Audio.ConnectEngines(owner);
			m_Effects = new ISA_FC_Effects(m_Data);
			m_Lights = new ISA_FC_Lights();
			m_Lights.m_sPresentationId = m_Data.m_sPresentationId;
			m_Lights.m_aLayout = m_Data.m_aLights;
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame().GetCallqueue())
		{
			GetGame().GetCallqueue().Remove(Awaken);
			GetGame().GetCallqueue().Remove(Drive);
		}
		if (m_Controller)
			m_Controller.Deactivate();
		m_Controller = null;
		CloseObserverPanel();
		if (m_Audio)
			m_Audio.Stop();
		if (m_Effects)
			m_Effects.Stop();
		if (m_HurtSmoke)
			m_HurtSmoke.Stop();
		if (m_HurtFire)
			m_HurtFire.Stop();
		if (m_Lights)
			m_Lights.Delete();
		s_aAll.RemoveItem(this);
		foreach (IEntity hung : m_aHung)
		{
			if (hung)
				SCR_EntityHelper.DeleteEntityAndChildren(hung);
		}
		m_aHung.Clear();
		m_aHungModel.Clear();
		if (m_Airframe)
			m_Airframe.Delete();
		m_Airframe = null;
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	bool IsServer()
	{
		return !m_Rpl || !m_Rpl.IsProxy();
	}

	IEntity GetPilot()
	{
		return ISA_VC_Crew.Occupant(m_Compartments, PILOT_SLOT);
	}

	bool IsObserver(IEntity person)
	{
		return m_ObserverSlot && person && m_ObserverSlot.GetOccupant() == person;
	}

	bool SoloRear()
	{
		return m_bSoloRear;
	}

	bool CanViewRear()
	{
		if (!m_Controller || !m_ObserverSlot || m_ObserverSlot.GetOccupant() || m_State.m_bCrashed)
			return false;
		ISA_FC_CockpitData layout = m_Data.m_Cockpit;
		return layout.m_vObserverEye != vector.Zero && layout.m_aObserverSwitches && !layout.m_aObserverSwitches.IsEmpty() && IsLocalPilot(GetPilot());
	}

	bool RearView(IEntity person)
	{
		return IsObserver(person) || (m_bSoloRear && person && person == GetPilot() && !m_ObserverSlot.GetOccupant());
	}

	bool SwitchSeat()
	{
		if (!CanViewRear())
			return false;
		if (!m_bSoloRear)
		{
			OpenObserverPanel();
			if (!m_ObserverPanel.IsValid() || !m_ObserverControls)
			{
				CloseObserverPanel();
				return false;
			}
		}
		SetSoloRear(!m_bSoloRear);
		return true;
	}

	protected void SetSoloRear(bool rear)
	{
		if (m_bSoloRear == rear) return;
		m_bSoloRear = rear;
		ISA_FC_CockpitMenu.Shut();
		if (m_Controller)
			m_Controller.SeatChanged();
		if (!rear && m_ObserverPanel)
		{
			m_ObserverPanel.Show(false);
			if (m_ObserverControls) m_ObserverControls.Suspend();
		}
	}

	protected void OpenObserverPanel()
	{
		if (m_ObserverPanel) return;
		IEntity owner = GetOwner();
		ISA_FC_CockpitData layout = m_Data.m_Cockpit;
		m_ObserverPanel = new ISA_FC_Cockpit(owner, layout, owner.GetOrigin(), true);
		if (m_ObserverPanel.IsValid() && layout.m_aObserverSwitches && !layout.m_aObserverSwitches.IsEmpty())
		{
			ISA_FC_DisplayStation station = m_ObserverPanel.GetMfd().Station();
			if (station) m_ObserverControls = new ISA_FC_ObserverPanel(this, station);
		}
	}

	protected ref ISA_FC_SeatInput m_SeatInput;

	bool ConfirmedExit()
	{
		return m_SeatInput && m_SeatInput.m_bLeaving;
	}

	protected bool IsLocalPilot(IEntity pilot)
	{
		return ISA_VC_Crew.IsLocal(pilot);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (!m_Model || timeSlice <= 0)
			return;
		if (!m_bDriving)
			m_bEvents = true;

		IEntity pilot = GetPilot();
		bool mine = IsLocalPilot(pilot);
		if (m_ObserverSlot && !System.IsConsoleApp())
		{
			IEntity passenger = m_ObserverSlot.GetOccupant();
			// Retain local rear instruments on a solo round trip, never across a crew change.
			if (m_ObserverPanel && (mine != (m_Controller != null) || (mine && (passenger || m_State.m_bCrashed))))
				CloseObserverPanel();
			if (!mine)
			{
				if (IsLocalPilot(passenger)) OpenObserverPanel();
				else if (m_ObserverPanel) CloseObserverPanel();
			}
		}
		UpdateController(mine);

		// One physical occupant owns this hold, also when looking through the other seat.
		if (mine || (m_ObserverSlot && IsLocalPilot(m_ObserverSlot.GetOccupant())))
		{
			if (!m_SeatInput) m_SeatInput = new ISA_FC_SeatInput();
			m_SeatInput.Update(owner, SCR_PlayerController.GetLocalControlledEntity(), m_State);
		}
		else
			m_SeatInput = null;

		bool server = IsServer();
		bool simulates = mine;
		if (server && !mine)
		{
			m_fSilent += timeSlice;
			int player = 0;
			if (pilot)
				player = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(pilot);
			simulates = player == 0 || m_fSilent > SILENCE;
			if (player == 0)
				m_Inputs.Neutral();
		}

		if (server)
			TakeDamage(owner, timeSlice);
		if (m_bShotDown)
			m_State.m_bCrashed = true;

		if (m_Controller)
			m_Controller.Update(timeSlice);

		if (server && m_Sensor && pilot)
			Scan(owner, pilot, timeSlice);

		if (m_bStoresDirty)
			ShowStores(owner);

		// the server has her placed elsewhere, as by the Game Master, whoever flies her: that is where she is now,
		// on every machine, the pilot's own included
		if (server && Displaced(owner))
		{
			Relocate(owner);
			Rpc(RpcDo_Moved, m_State.m_vPosition, m_State.m_vVelocity, m_State.m_vForward, m_State.m_vUp);
		}

		if (simulates)
		{
			m_bHasTarget = false;
			Simulate(owner, pilot, timeSlice);
		}
		else
		{
			Follow(owner, timeSlice);
			Derive(owner, timeSlice);
		}

		if (mine && m_Avionics && m_ObserverSlot)
			m_State.m_bPanelOff = !m_Avionics.m_bMfdPower;
		Send(owner, mine, simulates, timeSlice);
		PublishSignals();
		ShowParts(owner);
		Hold(owner, pilot);
		ShowWreck(owner);
		ShowDamage(owner);
		if (m_Audio)
		{
			bool seated = false;
			if (m_ObserverPanel && (!m_Controller || m_bSoloRear))
				seated = ObserverInside();
			else if (m_Controller)
				seated = m_Controller.Seated();
			m_Audio.Update(owner, m_State, m_Inputs, m_Data, seated, mine || m_ObserverPanel != null, timeSlice);
		}
		if (m_Effects)
			m_Effects.Update(owner, m_State, m_Data);
		if (m_Lights)
			m_Lights.Update(owner, m_State, m_Inputs.m_iLights);
	}

	//------------------------------------------------------------------------------------------------
	//! Puts the pilot's right hand on the stick and the left on the throttle, through the arm targets of the
	//! seated animation. On every machine, so that others see it too.
	protected void Hold(IEntity owner, IEntity pilot)
	{
		ISA_FC_HandsData hands = m_Data.m_Hands;
		if (!hands || !pilot || System.IsConsoleApp())
			return;
		CharacterAnimationComponent body = CharacterAnimationComponent.Cast(pilot.FindComponent(CharacterAnimationComponent));
		if (!body)
			return;

		// the side stick hardly moves: a centimetre each way is enough to see it worked
		vector stick = hands.m_vStick + Vector(m_Inputs.m_fRoll * 0.01, 0, -m_Inputs.m_fPitch * 0.01);

		float angle = (ISA_FC_Engine.Lever(m_State, m_Inputs.m_fThrottle) - 0.5) * hands.m_fThrottleSwing * Math.DEG2RAD;
		vector arm = hands.m_vThrottle - hands.m_vThrottleAxle;
		vector throttle = hands.m_vThrottleAxle + Vector(arm[0], arm[1] * Math.Cos(angle) - arm[2] * Math.Sin(angle),
			arm[2] * Math.Cos(angle) + arm[1] * Math.Sin(angle));

		body.SetIKTarget("RHandIKTarget", "righthand", pilot.CoordToLocal(owner.CoordToParent(stick)),
			hands.m_vStickTurn * Math.DEG2RAD);
		body.SetIKTarget("LHandIKTarget", "lefthand", pilot.CoordToLocal(owner.CoordToParent(throttle)),
			hands.m_vThrottleTurn * Math.DEG2RAD);
	}

	//------------------------------------------------------------------------------------------------
	protected bool ObserverInside()
	{
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		IEntity passenger = m_ObserverSlot.GetOccupant();
		if (!camera || (!m_bSoloRear && !passenger))
			return false;
		vector eye = m_Data.m_Cockpit.m_vObserverEye;
		if (eye != vector.Zero)
		{
			// A moving aircraft can be several metres ahead of the camera's world position.
			if (ISA_FC_PilotController.s_EyeIn == GetOwner() && ISA_FC_Sensor.Now() - ISA_FC_PilotController.s_fEyeTold < 0.25
				&& vector.Distance(ISA_FC_PilotController.s_vEyeThere, eye) < 0.9)
				return true;
			return vector.Distance(camera.GetOrigin(), GetOwner().CoordToParent(eye)) < 0.9;
		}
		return vector.Distance(camera.GetOrigin(), passenger.GetOrigin()) < 1.8;
	}

	//! The instruments are drawn after everything has moved
	override void EOnPostFrame(IEntity owner, float timeSlice)
	{
		if (m_Controller)
			m_Controller.DrawInstruments();
		if (m_ObserverControls)
			m_ObserverControls.UpdateSystems(m_State);
		if (m_ObserverPanel && m_ObserverPanel.IsValid() && (!m_Controller || m_bSoloRear))
		{
			bool inside = ObserverInside();
			m_ObserverPanel.Show(inside);
			if (m_ObserverControls)
				m_ObserverControls.Update(inside, timeSlice);
			if (inside)
			{
				BaseWorld world = owner.GetWorld();
				float sea = ISA_VC_Environment.SeaLevel(world);
				m_ObserverPanel.Draw(m_State, m_Inputs, m_Data, owner.GetOrigin(), sea, null, null);
			}
		}
	}

	protected void CloseObserverPanel()
	{
		SetSoloRear(false);
		if (m_ObserverControls)
			m_ObserverControls.Delete();
		m_ObserverControls = null;
		if (m_ObserverPanel)
			m_ObserverPanel.Delete();
		m_ObserverPanel = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateController(bool mine)
	{
		if (mine && !m_Controller)
		{
			m_Controller = new ISA_FC_PilotController(this);
			m_Controller.Activate();
		}
		else if (!mine && m_Controller)
		{
			m_Controller.Deactivate();
			m_Controller = null;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Retain the original measurements on a copy. Only older frames need an estimate.
	protected void Derive(IEntity owner, float dt)
	{
		if (m_State.m_Twin)
			m_State.m_fFuelRate = m_State.m_Twin.m_Left.m_fFuelRate + m_State.m_Twin.m_Right.m_fFuelRate;
		if (m_bHasTarget && m_bReceivedInstruments)
			return;

		float density, sound;
		ISA_FC_Math.Atmosphere(m_State.m_vPosition[1] - ISA_FC_Sensor.SeaLevel(owner.GetWorld()), density, sound);
		m_State.m_fMach = m_State.m_fSpeed / Math.Max(1, sound);
		m_State.m_fIndicated = m_State.m_fSpeed * Math.Sqrt(density / ISA_FC_Math.SEA_DENSITY);

		ISA_FC_EngineData engine = m_Data.m_Engine;
		float detent = engine.m_fAfterburnerDetent;
		float burner = 0;
		if (m_State.m_eEngine == ISA_FC_EEngineState.RUNNING && engine.m_fThrustAfterburner > 0
			&& m_Inputs.m_fThrottle > detent + 0.005 && m_State.m_fRpm > 0.95)
			burner = engine.m_fAfterburnerLeast + (1 - engine.m_fAfterburnerLeast) * ISA_FC_Math.Share(m_Inputs.m_fThrottle, detent, 1);
		if (m_State.m_Twin)
			m_State.m_fAfterburner = Math.Max(m_State.m_Twin.m_Left.m_fAfterburner, m_State.m_Twin.m_Right.m_fAfterburner);
		else
			m_State.m_fAfterburner = ISA_FC_Math.Lag(m_State.m_fAfterburner, burner, engine.m_fAfterburnerTime, dt);

		if (m_State.m_bOnGround || m_State.m_fSpeed < 30)
		{
			m_State.m_fAlpha = 0;
			m_State.m_fLoad = 1;
			return;
		}
		m_State.m_fAlpha = Math.Asin(Math.Clamp(-vector.Dot(m_State.m_vUp, m_State.m_vVelocity) / m_State.m_fSpeed, -1, 1));
		m_State.m_fLoad = m_State.m_fPitchRate * m_State.m_fSpeed / 9.81 + m_State.m_vUp[1];
	}

	//------------------------------------------------------------------------------------------------
	ISA_FC_Audio GetAudio()
	{
		return m_Audio;
	}

	//! Server: does the radar radiate, and whom does it hold
	bool RadarOn()
	{
		return m_bRadarOn && ISA_FC_Sensor.Now() - m_fRadarHeard < 3 && !m_State.m_bCrashed;
	}

	//! Server: how its jammer transmits, 0 not
	int Jamming()
	{
		if (ISA_FC_Sensor.Now() - m_fRadarHeard >= 3 || m_State.m_bCrashed)
			return 0;
		return m_iJamming;
	}

	RplId RadarLock()
	{
		return m_RadarLock;
	}

	void ServerRadar(bool on, RplId held, int jamming)
	{
		m_bRadarOn = on;
		m_iJamming = jamming;
		m_RadarLock = held;
		m_fRadarHeard = ISA_FC_Sensor.Now();
	}

	void RequestRadar(bool on, RplId held, int jamming)
	{
		SCR_PlayerController controller = AskThrough();
		if (controller)
			controller.ISA_FC_AskRadar(m_Rpl.Id(), on, held, jamming);
		else if (IsServer())
			ServerRadar(on, held, jamming);
	}

	//! Server: what the warning receiver hears, told to the pilot
	protected void Listen(IEntity owner, IEntity pilot, int player, float timeSlice)
	{
		array<ref ISA_FC_Threat> heard = {};
		if (!m_Rwr || !m_Rwr.Look(owner, m_State, timeSlice, heard))
			return;
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(player));
		foreach (ISA_FC_Threat threat : heard)
		{
			if (IsLocalPilot(pilot))
				ISA_FC_Threats.Put(threat.m_iId, threat.m_vPosition, threat.m_sSymbol.ToInt(), threat.m_iLevel);
			else if (controller)
				controller.ISA_FC_SendThreat(threat.m_iId, threat.m_vPosition, threat.m_sSymbol.ToInt(), threat.m_iLevel);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Where the cockpit's switches stand on this machine, kept while the pilot is away
	//! The local pilot's light switches: told to the others even from a parked aircraft
	void SetLights(int lights)
	{
		if (m_Inputs.m_iLights == lights)
			return;
		m_Inputs.m_iLights = lights;
		m_fStill = 0;
	}

	ISA_FC_Lights GetLights()
	{
		return m_Lights;
	}

	array<int> SwitchStates()
	{
		return m_aSwitchStates;
	}

	//------------------------------------------------------------------------------------------------
	//! What the cockpit remembers on this machine; the first steerpoint is where she stood when first sat in
	ISA_FC_Avionics GetAvionics()
	{
		if (!m_Avionics)
			m_Avionics = new ISA_FC_Avionics(GetOwner().GetOrigin(), m_Data.m_Fx.m_fBingoFuel * ISA_FC_Avionics.POUNDS);
		return m_Avionics;
	}

	//------------------------------------------------------------------------------------------------
	//! Switches: from the keys of the local pilot
	//! The throttle over its stop: CUTOFF to IDLE and back. A running engine is shut down only with the lever at idle
	void ThrottleDetent()
	{
		if (m_State.m_eEngine == ISA_FC_EEngineState.RUNNING)
		{
			if (m_Inputs.m_fThrottle < 0.05)
				ToggleEngine();
			return;
		}
		m_State.m_bThrottleIdle = !m_State.m_bThrottleIdle;
	}

	void ToggleEngine()
	{
		if (m_State.m_Twin)
			m_State.m_Twin.ToggleBoth(m_State);
		else
			ISA_FC_Engine.Toggle(m_State);
		m_fStill = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void Simulate(IEntity owner, IEntity pilot, float timeSlice)
	{
		// put elsewhere from outside, as by the Game Master: take that place
		if (Displaced(owner))
			Relocate(owner);

		// parked, cold and nobody aboard: nothing to compute
		if (!pilot && m_State.m_eEngine == ISA_FC_EEngineState.OFF && m_State.m_bOnGround && m_State.m_vVelocity.LengthSq() < 0.01)
			m_fStill += timeSlice;
		else
			m_fStill = 0;
		if (m_fStill > 3)
		{
			m_State.m_vVelocity = vector.Zero;
			m_vSetPosition = owner.GetOrigin();
			return;
		}

		vector before = m_State.m_vPosition;
		SampleGround(owner, pilot);

		m_fRest = Math.Min(m_fRest + timeSlice, LONGEST);
		while (m_fRest >= ISA_FC_FlightModel.STEP)
		{
			m_Model.Step(m_State, m_Inputs, m_Environment, ISA_FC_FlightModel.STEP);
			m_fRest -= ISA_FC_FlightModel.STEP;
		}

		if (!m_State.m_bCrashed)
			SweepAirframe(owner, pilot, before);

		WriteTransform(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! The ground under every wheel and every point of the airframe, once a frame
	protected void SampleGround(IEntity owner, IEntity pilot)
	{
		BaseWorld world = owner.GetWorld();
		vector position = m_State.m_vPosition;
		m_Environment.m_fSeaLevel = 0;
		m_Environment.m_bOverSea = false;
		float surface = world.GetSurfaceY(position[0], position[2]);
		m_Environment.m_fGroundHeight = surface;
		if (world.IsOcean())
		{
			float sea = world.GetOceanBaseHeight();
			m_Environment.m_fSeaLevel = sea;
			if (surface < sea - 0.5)
			{
				m_Environment.m_bOverSea = true;
				m_Environment.m_fGroundHeight = sea;
			}
		}

		// high up nothing can be touched but what the sweep finds
		bool near = position[1] - surface < 150;
		array<IEntity> exclude = Own(owner, pilot);

		for (int i = 0; i < m_Environment.m_aWheels.Count(); i++)
			Probe(world, exclude, position + m_State.Turned(m_Model.WheelOffset(i)), near, m_Environment.m_aWheels[i]);
		for (int p = 0; p < m_Environment.m_aPoints.Count(); p++)
			Probe(world, exclude, position + m_State.Turned(m_Model.PointOffset(p)), near, m_Environment.m_aPoints[p]);
	}

	//------------------------------------------------------------------------------------------------
	protected void Probe(BaseWorld world, array<IEntity> exclude, vector point, bool near, ISA_FC_Contact contact)
	{
		contact.m_bValid = false;
		if (!near)
			return;

		TraceParam trace = new TraceParam();
		trace.Start = point + Vector(0, 1.5, 0);
		trace.End = point - Vector(0, 4, 0);
		trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		trace.LayerMask = EPhysicsLayerPresets.Projectile;
		trace.ExcludeArray = exclude;
		float share = world.TraceMove(trace, null);
		if (share >= 1)
			return;

		contact.m_bValid = true;
		contact.m_vPoint = trace.Start + (trace.End - trace.Start) * share;
		contact.m_vNormal = trace.TraceNorm;
		if (contact.m_vNormal[1] < 0.3)
			contact.m_vNormal = vector.Up;
	}

	//------------------------------------------------------------------------------------------------
	//! What the rays must pass by: the aircraft with all it carries (its parts, stores and switches) and the pilot with
	//! his kit. Gathered again once a second
	protected array<IEntity> Own(IEntity owner, IEntity pilot)
	{
		float now = owner.GetWorld().GetWorldTime();
		if (now - m_fOwnTime < 1000 && !m_aOwn.IsEmpty())
			return m_aOwn;
		m_fOwnTime = now;
		m_aOwn.Clear();
		m_aOwn.Insert(owner);
		Carried(owner, 0);
		if (pilot)
		{
			m_aOwn.Insert(pilot);
			Carried(pilot, 0);
		}
		return m_aOwn;
	}

	protected void Carried(IEntity entity, int depth)
	{
		if (depth > 5)
			return;
		IEntity child = entity.GetChildren();
		while (child)
		{
			m_aOwn.Insert(child);
			Carried(child, depth + 1);
			child = child.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Flying into a wall, a tree or a mountain side: what a point of the airframe passed through in this frame
	protected void SweepAirframe(IEntity owner, IEntity pilot, vector before)
	{
		vector moved = m_State.m_vPosition - before;
		if (m_State.m_vVelocity.Length() < m_Data.m_Structure.m_fCrashImpactSpeed || moved.LengthSq() < 0.0001)
			return;

		array<IEntity> exclude = Own(owner, pilot);
		BaseWorld world = owner.GetWorld();
		for (int i = 0; i < m_Data.m_Structure.m_aPoints.Count(); i++)
		{
			vector offset = m_State.Turned(m_Model.PointOffset(i));
			TraceParam trace = new TraceParam();
			trace.Start = before + offset;
			trace.End = m_State.m_vPosition + offset;
			trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
			trace.LayerMask = EPhysicsLayerPresets.Projectile;
			trace.ExcludeArray = exclude;
			float share = world.TraceMove(trace, null);
			if (share >= 1)
				continue;

			// sliding over the ground is the model's business, only running into it counts here
			float into = -vector.Dot(m_State.m_vVelocity, trace.TraceNorm);
			if (into < m_Data.m_Structure.m_fCrashImpactSpeed * 2)
				continue;

			string what = "the ground";
			if (trace.TraceEnt)
				what = trace.TraceEnt.ToString();
			PrintFormat("[ISA_FC] crashed: point %1 of the airframe %2 ran into %3 at %4 m/s (surface facing %5)", i,
				m_Data.m_Structure.m_aPoints[i].m_vPosition, what, into, trace.TraceNorm);
			m_State.m_bCrashed = true;
			m_State.m_vPosition = before + moved * share;
			m_State.m_vVelocity = vector.Zero;
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The entity is not where the script last put it: something outside has moved it
	protected bool Displaced(IEntity owner)
	{
		return m_bPlaced && vector.DistanceSq(owner.GetOrigin(), m_vSetPosition) > 1;
	}

	//! Takes the place and the heading the entity has been given. Standing she stays standing; in the air she keeps her
	//! speed along the new heading, so that she does not drop out of the sky
	protected void Relocate(IEntity owner)
	{
		float speed = m_State.m_vVelocity.Length();
		bool flying = !m_State.m_bOnGround && speed > 30;
		ReadTransform(owner);
		m_State.m_vVelocity = vector.Zero;
		if (flying)
			m_State.m_vVelocity = m_State.m_vForward * speed;
		m_State.m_fSpeed = m_State.m_vVelocity.Length();
		m_State.m_fPitchRate = 0;
		m_State.m_fRollRate = 0;
		m_State.m_fYawRate = 0;
		m_fStill = 0;
		m_fRest = 0;
		m_bHasTarget = false;
		m_vSetPosition = owner.GetOrigin();
		m_fMovedAt = ISA_FC_Sensor.Now();
		m_vMovedTo = m_State.m_vPosition;
		PrintFormat("[ISA_FC] %1 was moved from outside to %2, %3 m/s", owner, m_vMovedTo, Math.Round(m_State.m_fSpeed));
	}

	//! From the server: she has been put somewhere else. The pilot's machine flies on from there
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_Moved(vector position, vector velocity, vector forward, vector up)
	{
		m_State.m_vPosition = position;
		m_State.Orient(forward, up);
		m_State.m_vVelocity = velocity;
		m_State.m_fSpeed = velocity.Length();
		m_State.m_fPitchRate = 0;
		m_State.m_fRollRate = 0;
		m_State.m_fYawRate = 0;
		m_fStill = 0;
		m_fRest = 0;
		m_bHasTarget = false;
		m_fMovedAt = ISA_FC_Sensor.Now();
		m_vMovedTo = position;
		if (m_bPlaced)
			WriteTransform(GetOwner());
	}

	//! Word of where she is that was sent before she was moved, and would carry her back
	protected bool Stale(vector position)
	{
		return ISA_FC_Sensor.Now() - m_fMovedAt < MOVED_HOLD && vector.DistanceSq(position, m_vMovedTo) > SNAP * SNAP;
	}

	//------------------------------------------------------------------------------------------------
	protected void ReadTransform(IEntity owner)
	{
		vector mat[4];
		owner.GetWorldTransform(mat);
		m_State.Orient(mat[2], mat[1]);
		m_State.m_vPosition = mat[3] + m_State.Turned(m_Data.m_Mass.m_vCentreOfGravity);
	}

	protected void WriteTransform(IEntity owner)
	{
		vector mat[4];
		mat[0] = m_State.m_vRight;
		mat[1] = m_State.m_vUp;
		mat[2] = m_State.m_vForward;
		mat[3] = m_State.m_vPosition - m_State.Turned(m_Data.m_Mass.m_vCentreOfGravity);
		owner.SetWorldTransform(mat);
		owner.Update();
		m_vSetPosition = mat[3];

		Physics physics = owner.GetPhysics();
		if (physics)
			physics.SetVelocity(m_State.m_vVelocity);
	}

	//------------------------------------------------------------------------------------------------
	//! A copy: carried on by the last known velocity and drawn toward what was said
	protected void Follow(IEntity owner, float timeSlice)
	{
		if (!m_bHasTarget)
			return;

		m_vTargetPosition = ISA_VC_Motion.Predict(m_vTargetPosition, m_State.m_vVelocity, timeSlice);
		float share = ISA_VC_Motion.Blend(m_State.m_vPosition, m_vTargetPosition, timeSlice, SNAP);
		if (share >= 1)
		{
			m_State.m_vPosition = m_vTargetPosition;
			m_State.Orient(m_vTargetForward, m_vTargetUp);
		}
		else
		{
			m_State.m_vPosition = ISA_VC_Motion.Predict(m_State.m_vPosition, m_State.m_vVelocity, timeSlice);
			vector gap = m_vTargetPosition - m_State.m_vPosition;
			m_State.m_vPosition = m_State.m_vPosition + gap * share;
			m_State.Orient(m_State.m_vForward + (m_vTargetForward - m_State.m_vForward) * share,
				m_State.m_vUp + (m_vTargetUp - m_State.m_vUp) * share);
		}
		WriteTransform(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected int Flags()
	{
		int flags = m_State.m_eEngine;
		if (m_Inputs.m_bGearDown)
			flags |= FLAG_GEAR_DOWN;
		if (m_Inputs.m_bAirbrake)
			flags |= FLAG_AIRBRAKE;
		if (m_Inputs.m_bParkingBrake)
			flags |= FLAG_PARKING;
		if (m_State.m_bCrashed)
			flags |= FLAG_CRASHED;
		if (m_State.m_bOnGround)
			flags |= FLAG_ON_GROUND;
		flags |= m_Inputs.m_iFlaps * FLAG_FLAPS;
		flags |= m_Inputs.m_iLights * FLAG_LIGHTS;
		if (m_Inputs.m_bHook)
			flags |= FLAG_HOOK;
		if (m_Inputs.m_bCanopy)
			flags |= FLAG_CANOPY;
		if (m_Inputs.m_bProbe)
			flags |= FLAG_PROBE;
		// Bits 18..24 and 25..29 carry the moving geometry to passengers and late joiners.
		if (m_ObserverSlot || (m_Data && m_Data.m_aParts && !m_Data.m_aParts.IsEmpty()))
		{
			int swept = Math.Round(Math.Clamp(m_State.m_fSweep, 0, 1) * 127);
			// Zero represents a leg at its commanded end, as in an older snapshot.
			int travel = Math.Round(Math.Clamp(m_State.m_fGear, 0, 1) * 31);
			if (m_Inputs.m_bGearDown)
				travel = 31 - travel;
			flags |= (swept * FLAG_SWEEP) | (travel * FLAG_GEAR_TRAVEL);
		}
		// Observer displays are independent of wing geometry.
		if (m_State.m_bPanelOff)
			flags |= FLAG_DISPLAY_OFF;
		return flags;
	}

	protected void Unpack(int flags)
	{
		m_State.m_eEngine = flags & FLAG_ENGINE;
		m_Inputs.m_bGearDown = (flags & FLAG_GEAR_DOWN) != 0;
		m_Inputs.m_bAirbrake = (flags & FLAG_AIRBRAKE) != 0;
		m_Inputs.m_bParkingBrake = (flags & FLAG_PARKING) != 0;
		m_State.m_bCrashed = (flags & FLAG_CRASHED) != 0;
		m_State.m_bOnGround = (flags & FLAG_ON_GROUND) != 0;
		m_Inputs.m_iFlaps = (flags / FLAG_FLAPS) & 3;
		m_Inputs.m_iLights = (flags / FLAG_LIGHTS) & 63;
		m_Inputs.m_bHook = (flags & FLAG_HOOK) != 0;
		m_Inputs.m_bCanopy = (flags & FLAG_CANOPY) != 0;
		m_Inputs.m_bProbe = (flags & FLAG_PROBE) != 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void Send(IEntity owner, bool mine, bool simulates, float timeSlice)
	{
		if (!m_Rpl)
			return;

		bool server = IsServer();

		if (server)
		{
			// lets the network keep her relevant to those near where she is now, not where she spawned
			m_fMovementWait -= timeSlice;
			if (m_fMovementWait <= 0)
			{
				m_fMovementWait = 1;
				m_Rpl.ForceNodeMovement(owner.GetOrigin() - m_State.m_vVelocity);
			}
		}

		if (!ISA_VC_Motion.Due(m_fSendElapsed, timeSlice, SEND_TIME, simulates && m_fStill <= 3))
			return;

		if (m_TwinComponent && simulates)
			m_TwinComponent.Send(server, m_Rpl.Id());
		vector rates = Vector(m_State.m_fPitchRate, m_State.m_fYawRate, m_State.m_fRollRate);
		vector engine = Vector(m_Inputs.m_fThrottle, m_State.m_fRpm, m_State.m_fFuel);
		array<int> frame = {};
		ISA_FC_FlightFrame.Pack(frame, Flags(), m_Inputs, m_State);

		if (server)
		{
			Rpc(RpcDo_State, m_State.m_vPosition, m_State.m_vVelocity, m_State.m_vForward, m_State.m_vUp, rates, engine, frame);
		}
		else if (mine)
		{
			SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (controller)
				controller.ISA_FC_SendState(m_Rpl.Id(), m_State.m_vPosition, m_State.m_vVelocity, m_State.m_vForward, m_State.m_vUp, rates, engine, frame);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: word from the pilot
	void ReceiveFromPilot(vector position, vector velocity, vector forward, vector up, vector rates, vector engine, array<int> frame)
	{
		if (!ISA_FC_FlightFrame.Valid(frame) || Stale(position))
			return;
		m_fSilent = 0;
		m_fStill = 0;
		Apply(position, velocity, forward, up, rates, engine, frame);
		Rpc(RpcDo_State, position, velocity, forward, up, rates, engine, frame);
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Broadcast)]
	protected void RpcDo_State(vector position, vector velocity, vector forward, vector up, vector rates, vector engine, array<int> frame)
	{
		// the pilot knows better than what comes back to them
		if (!ISA_FC_FlightFrame.Valid(frame) || IsLocalPilot(GetPilot()) || Stale(position))
			return;
		Apply(position, velocity, forward, up, rates, engine, frame);
	}

	protected void Apply(vector position, vector velocity, vector forward, vector up, vector rates, vector engine, array<int> frame)
	{
		int flags = frame[0];
		m_bHasTarget = true;
		m_vTargetPosition = position;
		m_vTargetForward = forward;
		m_vTargetUp = up;
		m_State.m_vVelocity = velocity;
		m_State.m_fPitchRate = rates[0];
		m_State.m_fYawRate = rates[1];
		m_State.m_fRollRate = rates[2];
		m_Inputs.m_fThrottle = engine[0];
		m_State.m_fRpm = engine[1];
		m_State.m_fFuel = engine[2];
		Unpack(flags);
		m_State.m_fSpeed = velocity.Length();
		// RplLoad can run before OnPostInit. Decoding must not depend on the aircraft config.
		int sweepValue = (flags / FLAG_SWEEP) & 127;
		m_State.m_fSweep = sweepValue / 127.0;
		// The pilot drives the actuators. On transfer, hold the last received position.
		m_State.m_fSelectedSweep = m_State.m_fSweep;
		int travel = (flags / FLAG_GEAR_TRAVEL) & 31;
		if (m_Inputs.m_bGearDown)
			travel = 31 - travel;
		m_State.m_fGear = travel / 31.0;
		m_State.m_bPanelOff = (flags & FLAG_DISPLAY_OFF) != 0;
		m_bReceivedInstruments = ISA_FC_FlightFrame.Restore(frame, m_Inputs, m_State);
		if (m_bReceivedInstruments) return;
		if (frame.Count() == 1) m_State.m_fFlaps = m_Inputs.m_iFlaps * 0.5;
		m_State.m_fHook = 0;
		if (m_Inputs.m_bHook)
			m_State.m_fHook = 1;
		m_State.m_fCanopy = 0;
		if (m_Inputs.m_bCanopy)
			m_State.m_fCanopy = 1;
		m_State.m_fProbe = 0;
		if (m_Inputs.m_bProbe)
			m_State.m_fProbe = 1;
		if (frame.Count() == 3) return;
		m_State.m_fAirbrake = 0;
		if (m_Inputs.m_bAirbrake)
			m_State.m_fAirbrake = 1;
	}

	//------------------------------------------------------------------------------------------------
	override bool RplSave(ScriptBitWriter writer)
	{
		string load = "";
		if (m_Loadout)
			load = m_Loadout.Encode();
		writer.WriteString(load);
		writer.WriteBool(m_bShotDown);
		writer.WriteVector(m_State.m_vPosition);
		writer.WriteVector(m_State.m_vVelocity);
		writer.WriteVector(m_State.m_vForward);
		writer.WriteVector(m_State.m_vUp);
		writer.WriteVector(Vector(m_Inputs.m_fThrottle, m_State.m_fRpm, m_State.m_fFuel));
		// The first three sign bits announce controls, instruments and nozzle travel respectively.
		array<int> frame = {};
		ISA_FC_FlightFrame.Pack(frame, Flags(), m_Inputs, m_State);
		writer.WriteInt(~frame[0]);
		writer.WriteInt(~frame[1]);
		writer.WriteInt(~frame[2]);
		for (int word = 3; word < frame.Count(); word++)
			writer.WriteInt(frame[word]);
		// not yet set up: nothing worth taking over
		writer.WriteBool(m_bPlaced);
		writer.WriteInt(m_iDamage);
		return true;
	}

	override bool RplLoad(ScriptBitReader reader)
	{
		vector position, velocity, forward, up, engine;
		int flags;
		bool placed;
		reader.ReadString(m_sLoadMessage);
		reader.ReadBool(m_bShotDown);
		reader.ReadVector(position);
		reader.ReadVector(velocity);
		reader.ReadVector(forward);
		reader.ReadVector(up);
		reader.ReadVector(engine);
		reader.ReadInt(flags);
		array<int> frame = {};
		if (flags < 0)
		{
			frame.Insert(~flags);
			int controls;
			reader.ReadInt(controls);
			int count = 3;
			if (controls < 0)
			{
				controls = ~controls;
				count = ISA_FC_FlightFrame.INSTRUMENT_WORDS;
			}
			frame.Insert(controls);
			for (int word = 2; word < count; word++)
			{
				int value;
				reader.ReadInt(value);
				if (word == 2 && count == ISA_FC_FlightFrame.INSTRUMENT_WORDS && value < 0)
				{
					value = ~value;
					count = ISA_FC_FlightFrame.WORDS;
				}
				frame.Insert(value);
			}
		}
		else
			frame.Insert(flags);
		reader.ReadBool(placed);
		reader.ReadInt(m_iDamage);
		if (placed)
		{
			// The twin component may not be attached until OnPostInit.
			if (!m_State.m_Twin && frame.Count() == ISA_FC_FlightFrame.WORDS) m_iInitialNozzles = frame[7];
			Apply(position, velocity, forward, up, vector.Zero, engine, frame);
		}
		// one who joins late sees the wreck burn, not blow up again
		m_bBlown = m_bShotDown || m_State.m_bCrashed;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Armament. The pilot's machine asks, the server decides and tells everybody

	//! The weight and drag of what hangs, for the flight model
	protected void Weigh()
	{
		if (!m_Loadout)
			return;
		m_State.m_fStoresMass = m_Loadout.Mass(m_Data.m_Combat);
		m_State.m_fStoresDrag = m_Loadout.Drag(m_Data.m_Combat);
		m_fFrontalSection = m_Data.m_Structure.FrontalSection(m_Loadout.ExternalShare(m_Data.m_Combat));
		m_bStoresDirty = true;
	}

	//! Rudders, flaps, brakes and legs as they stand now
	protected void ShowParts(IEntity owner)
	{
		if (System.IsConsoleApp() || !m_Data.m_aParts || m_Data.m_aParts.IsEmpty())
			return;
		if (!m_Airframe)
		{
			ISA_FC_ParkedParts.Remove(owner);
			m_Airframe = new ISA_FC_Airframe();
			m_Airframe.Build(owner, m_Data.m_aParts);
		}
		m_Airframe.Update(owner, m_Data.m_Gear, m_Environment, m_State, m_Inputs,
			ISA_FC_Engine.Nozzle(m_State, m_Data.m_Engine.m_fIdleRpm), m_Data.m_Engine.m_fIdleRpm,
			m_Controller != null, m_ObserverControls != null);
		if (m_Data.m_Cockpit && !m_Data.m_Cockpit.m_sLampSheet.IsEmpty())
		{
			ISA_FC_DisplayStation station;
			if (m_ObserverControls && (!m_Controller || m_bSoloRear))
				station = m_ObserverPanel.GetMfd().Station();
			else if (m_Controller)
				station = m_Controller.Station();
			m_Airframe.ShowLegends(m_Data.m_Cockpit, station);
		}
	}

	//! The weapons seen on their stations, with their racks
	protected void ShowStores(IEntity owner)
	{
		m_bStoresDirty = false;
		if (System.IsConsoleApp())
			return;
		ISA_FC_CombatData combat = m_Data.m_Combat;
		for (int i = 0; i < m_Loadout.m_aStores.Count(); i++)
		{
			if (i >= m_aHung.Count())
			{
				m_aHung.Insert(null);
				m_aHungModel.Insert("");
			}
			ResourceName rack;
			ResourceName model;
			ResourceName mount = m_Loadout.MountModel(combat, i);
			int count = 0;
			ISA_FC_StoreData store = combat.m_Arsenal.Store(m_Loadout.m_aStores[i]);
			if (store)
			{
				rack = store.m_sRack;
				ISA_FC_WeaponData weapon = combat.m_Arsenal.Weapon(store.m_sWeapon);
				if (!weapon)
				{
					model = store.m_sModel;
					count = 1;
				}
				else
				{
					model = weapon.m_sModel;
					count = m_Loadout.m_aLeft[i];
					// only a rack shows more than one
					if (rack.IsEmpty())
						count = Math.MinInt(count, 1);
				}
				if (model.IsEmpty())
					count = 0;
			}
			string shown = "";
			// a rail or pylon stays after what hung on it has gone
			if (!rack.IsEmpty() || count > 0 || !mount.IsEmpty())
				shown = string.Format("%1 %2 %3 %4", mount, rack, model, count);
			if (shown == m_aHungModel[i])
				continue;
			if (m_aHung[i])
				SCR_EntityHelper.DeleteEntityAndChildren(m_aHung[i]);
			m_aHung[i] = null;
			m_aHungModel[i] = shown;
			if (shown.IsEmpty())
				continue;

			// the rail or pylon at the station's point, square to the skin there, the rest hung on it
			ISA_FC_StationData spot = combat.m_aStations[i];
			vector frame[4];
			spot.Frame(frame);
			IEntity root = null;
			if (!mount.IsEmpty())
				root = Mount(owner, owner, mount, frame);
			vector place[4];
			if (rack.IsEmpty())
			{
				if (count > 0)
				{
					if (root)
					{
						Offset(place, m_Loadout.HangPoint(combat, i, 0));
						Mount(owner, root, model, place);
					}
					else
					{
						Along(frame, place, m_Loadout.HangPoint(combat, i, 0));
						root = Mount(owner, owner, model, place);
					}
				}
				m_aHung[i] = root;
				continue;
			}
			vector foot = m_Loadout.Foot(combat, i);
			IEntity carrier;
			if (root)
			{
				Offset(place, foot);
				carrier = Mount(owner, root, rack, place);
			}
			else
			{
				Along(frame, place, foot);
				carrier = Mount(owner, owner, rack, place);
			}
			if (!root)
				root = carrier;
			m_aHung[i] = root;
			if (!carrier)
				continue;
			for (int k = 0; k < count; k++)
			{
				Offset(place, m_Loadout.HangPoint(combat, i, k) - foot);
				Mount(owner, carrier, model, place);
			}
		}
	}

	//! No turn, moved by v
	protected static void Offset(out vector mat[4], vector v)
	{
		Math3D.MatrixIdentity4(mat);
		mat[3] = v;
	}

	//! The frame moved by v in its own space
	protected static void Along(vector frame[4], out vector mat[4], vector v)
	{
		mat[0] = frame[0];
		mat[1] = frame[1];
		mat[2] = frame[2];
		mat[3] = frame[3] + frame[0] * v[0] + frame[1] * v[1] + frame[2] * v[2];
	}

	//! A model hung on another entity, placed by a transform in that one's own space
	protected IEntity Mount(IEntity owner, IEntity parent, ResourceName model, vector mat[4])
	{
		IEntity hung = ISA_FC_Ordnance.Model(owner.GetWorld(), model, owner.GetOrigin());
		if (!hung)
			return null;
		ISA_FC_Ordnance.Attach(parent, hung);
		hung.SetLocalTransform(mat);
		hung.Update();
		return hung;
	}

	protected SCR_PlayerController AskThrough()
	{
		if (IsServer() || !m_Rpl)
			return null;
		return SCR_PlayerController.Cast(GetGame().GetPlayerController());
	}

	vector MuzzlePosition()
	{
		return m_State.m_vPosition + m_State.Turned(m_Data.m_Combat.m_Gun.m_vMuzzle - m_Data.m_Mass.m_vCentreOfGravity);
	}

	//! \param aim target point of a satellite guided bomb
	void RequestLaunch(string weapon, RplId target, vector aim)
	{
		SCR_PlayerController controller = AskThrough();
		if (controller)
			controller.ISA_FC_AskLaunch(m_Rpl.Id(), weapon, target, m_State.m_vPosition, m_State.m_vVelocity, m_State.m_vForward, aim, ISA_FC_Laser.s_iBombCode + (m_Loadout.m_iWanted + 1) * 10000);
		else if (IsServer())
			ServerLaunch(weapon, target, m_State.m_vPosition, m_State.m_vVelocity, m_State.m_vForward, aim, ISA_FC_Laser.s_iBombCode + (m_Loadout.m_iWanted + 1) * 10000);
	}

	//! The aircraft's own laser, laid on a point by its pilot
	void RequestLase(vector spot)
	{
		if (ISA_FC_Laser.s_bTrainAg)
			return;
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (controller)
			controller.ISA_FC_Lase(spot, ISA_FC_Laser.s_iTgpCode);
	}

	void RequestBomb(string weapon)
	{
		RequestLaunch(weapon, RplId.Invalid(), vector.Zero);
	}

	void RequestGun(int count)
	{
		SCR_PlayerController controller = AskThrough();
		if (controller)
			controller.ISA_FC_AskGun(m_Rpl.Id(), m_State.m_vPosition, m_State.m_vVelocity, m_State.m_vForward, count);
		else if (IsServer())
			ServerGun(m_State.m_vPosition, m_State.m_vVelocity, m_State.m_vForward, count);
	}

	void RequestRearm(string load)
	{
		SCR_PlayerController controller = AskThrough();
		if (controller)
			controller.ISA_FC_AskRearm(m_Rpl.Id(), load);
		else if (IsServer())
			ServerRearm(load);
	}

	//! Everything but the air to air missiles and the pod off the stations
	//! \param onGround the ground jettison switch allows it with the wheels down
	void RequestJettison(bool onGround)
	{
		SCR_PlayerController controller = AskThrough();
		if (controller)
			controller.ISA_FC_AskJettison(m_Rpl.Id(), onGround);
		else if (IsServer())
			ServerJettison(onGround);
	}

	void ServerJettison(bool onGround)
	{
		if (!m_Loadout || m_State.m_bCrashed || m_State.m_bOnGround && !onGround)
			return;
		Jettisoned(-1);
		Rpc(RpcDo_Jettison, -1);
	}

	//! The stations chosen on the jettison page, one bit each
	void RequestStationJettison(int stations)
	{
		SCR_PlayerController controller = AskThrough();
		if (controller)
			controller.ISA_FC_AskStationJettison(m_Rpl.Id(), stations);
		else if (IsServer())
			ServerStationJettison(stations);
	}

	void ServerStationJettison(int stations)
	{
		if (!m_Loadout || m_State.m_bCrashed || m_State.m_bOnGround)
			return;
		Jettisoned(stations);
		Rpc(RpcDo_Jettison, stations);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_Jettison(int stations)
	{
		Jettisoned(stations);
	}

	protected void Jettisoned(int stations)
	{
		if (!m_Loadout)
			return;
		ISA_FC_CombatData combat = m_Data.m_Combat;
		int pod = m_Loadout.PodStation(combat);
		for (int i = 0; i < m_Loadout.m_aStores.Count(); i++)
		{
			string id = m_Loadout.m_aStores[i];
			if (id.IsEmpty() || i == pod || (stations & (1 << i)) == 0)
				continue;
			ISA_FC_StoreData store = combat.m_Arsenal.Store(id);
			if (!store)
				continue;
			ISA_FC_WeaponData weapon = combat.m_Arsenal.Weapon(store.m_sWeapon);
			if (weapon && (weapon.m_eKind == ISA_FC_EWeapon.IR_MISSILE || weapon.m_eKind == ISA_FC_EWeapon.RADAR_MISSILE))
				continue;
			m_Loadout.Hang(combat, i, "");
		}
		// what was in the tanks that left is gone
		m_State.m_fFuel = Math.Min(m_State.m_fFuel, m_Loadout.FuelCapacity(combat, m_Data.m_Mass.m_fFuelCapacity));
		Weigh();
	}

	void RequestDecoys(bool flare, bool chaff)
	{
		SCR_PlayerController controller = AskThrough();
		if (controller)
			controller.ISA_FC_AskDecoys(m_Rpl.Id(), flare, chaff);
		else if (IsServer())
			ServerDecoys(flare, chaff);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the pilot's words are only believed near where the aircraft is known to be
	protected bool Believable(vector position)
	{
		return !m_State.m_bCrashed && m_Loadout && vector.DistanceSq(position, m_State.m_vPosition) < 300 * 300;
	}

	void ServerLaunch(string weapon, RplId target, vector position, vector velocity, vector forward, vector aim, int code)
	{
		if (!Believable(position) || m_State.m_bOnGround)
			return;
		// above the code comes the station the pilot stepped to, counted from 1
		m_Loadout.m_iWanted = code / 10000 - 1;
		code = code % 10000;
		int station = m_Loadout.NextStation(m_Data.m_Combat, weapon);
		if (station < 0)
			return;
		int serial = ISA_FC_Ordnance.NextSerial();
		// a message carries eight things: the station and the laser code go as one
		int packed = station + code * 32;
		Launched(serial, weapon, packed, position, velocity, forward, target, aim);
		Rpc(RpcDo_Launch, serial, weapon, packed, position, velocity, forward, target, aim);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_Launch(int serial, string weapon, int station, vector position, vector velocity, vector forward, RplId target, vector aim)
	{
		Launched(serial, weapon, station, position, velocity, forward, target, aim);
	}

	//! Every machine: one weapon has left a station
	protected void Launched(int serial, string weapon, int packed, vector position, vector velocity, vector forward, RplId target, vector aim)
	{
		int station = packed % 32;
		if (!m_Loadout || station < 0 || station >= m_Loadout.m_aLeft.Count())
			return;
		ISA_FC_WeaponData data = m_Data.m_Combat.m_Arsenal.Weapon(weapon);
		if (!data)
			return;
		m_Loadout.m_aLeft[station] = Math.MaxInt(0, m_Loadout.m_aLeft[station] - 1);
		Weigh();

		ISA_FC_Shot shot = new ISA_FC_Shot();
		shot.m_iSerial = serial;
		shot.m_Weapon = data;
		shot.m_iCode = packed / 32;
		shot.m_bAuthority = IsServer();
		shot.m_Shooter = GetOwner();
		shot.m_Pilot = GetPilot();
		// from the place on the station that has just come free
		ISA_FC_StationData spot = m_Data.m_Combat.m_aStations[station];
		vector from = spot.m_vPosition - m_Data.m_Mass.m_vCentreOfGravity
			+ spot.Canted(m_Loadout.HangPoint(m_Data.m_Combat, station, m_Loadout.m_aLeft[station]));
		shot.m_vPosition = position + m_State.Turned(from);
		// a missile leaves its rail ahead, a bomb is pushed off downward
		if (data.m_eKind == ISA_FC_EWeapon.BOMB)
			shot.m_vVelocity = velocity - m_State.m_vUp * 1.5;
		else
			shot.m_vVelocity = velocity + forward * 15;
		shot.m_Target = target;
		if (data.m_bGps || data.m_eKind == ISA_FC_EWeapon.MAVERICK || data.m_eKind == ISA_FC_EWeapon.HARM)
		{
			shot.m_vAim = aim;
			shot.m_bHasAim = true;
		}
		ISA_FC_Ordnance.Add(shot);
		if (m_Audio && data.m_eKind != ISA_FC_EWeapon.BOMB)
			m_Audio.Play("missile");
	}

	void ServerGun(vector position, vector velocity, vector forward, int count)
	{
		if (!Believable(position) || m_State.m_bOnGround)
			return;
		count = Math.ClampInt(count, 0, Math.MinInt(40, m_Loadout.m_iRounds));
		if (count == 0)
			return;
		int left = m_Loadout.m_iRounds - count;
		Fired(position, velocity, forward, count, left);
		Rpc(RpcDo_Gun, position, velocity, forward, count, left);
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Broadcast)]
	protected void RpcDo_Gun(vector position, vector velocity, vector forward, int count, int left)
	{
		Fired(position, velocity, forward, count, left);
	}

	protected void Fired(vector position, vector velocity, vector forward, int count, int left)
	{
		if (!m_Loadout)
			return;
		m_Loadout.m_iRounds = left;
		Weigh();
		ISA_FC_AmmoData ammo = m_Data.m_Combat.m_Arsenal.Ammo(m_Loadout.m_iAmmo);
		ISA_FC_GunData gun = m_Data.m_Combat.m_Gun;
		vector muzzle = position + m_State.Turned(gun.m_vMuzzle - m_Data.m_Mass.m_vCentreOfGravity);
		float spread = gun.m_fDispersion * 0.001;
		if (m_Audio)
			m_Audio.Gun(count / Math.Max(1, gun.m_fRate) + 0.08);
		for (int i = 0; i < count; i++)
		{
			ISA_FC_Shot shot = new ISA_FC_Shot();
			shot.m_iSerial = ISA_FC_Ordnance.NextSerial();
			shot.m_Ammo = ammo;
			shot.m_bAuthority = IsServer();
			shot.m_Shooter = GetOwner();
			shot.m_Pilot = GetPilot();
			vector way = forward + m_State.m_vRight * Math.RandomFloat(-spread, spread) * 1.7
				+ m_State.m_vUp * Math.RandomFloat(-spread, spread) * 1.7;
			way.Normalize();
			shot.m_vVelocity = velocity + way * ammo.m_fMuzzleSpeed;
			// the rounds of one order leave one after the other, from where the muzzle will be by then
			shot.m_fDelay = i / Math.Max(1, gun.m_fRate);
			shot.m_vPosition = muzzle + velocity * shot.m_fDelay;
			ISA_FC_Ordnance.Add(shot);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: new load, on the ground and standing only
	void ServerRearm(string load)
	{
		if (!m_State.m_bOnGround || m_State.m_bCrashed || m_State.m_vVelocity.LengthSq() > 4)
			return;
		Rearmed(load);
		Rpc(RpcDo_Rearm, load);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_Rearm(string load)
	{
		Rearmed(load);
	}

	protected void Rearmed(string load)
	{
		// unarmed: the message is the fuel alone
		if (!m_Loadout)
		{
			m_State.m_fFuel = Math.Clamp(load.ToFloat(), 0, m_Data.m_Mass.m_fFuelCapacity);
			m_fStill = 0;
			return;
		}
		m_Loadout.Decode(m_Data.m_Combat, load, m_Data.m_Mass.m_fFuelCapacity);
		m_Loadout.ForgetBore();
		m_State.m_fFuel = m_Loadout.m_fFuel;
		m_fStill = 0;
		Weigh();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one flare and one bundle of chaff
	void ServerDecoys(bool wantFlare, bool wantChaff)
	{
		if (!m_Loadout || m_State.m_bCrashed)
			return;
		bool flare = wantFlare && m_Loadout.m_iFlares > 0;
		bool chaff = wantChaff && m_Loadout.m_iChaff > 0;
		if (!flare && !chaff)
			return;
		int flares = m_Loadout.m_iFlares;
		if (flare)
			flares--;
		int bundles = m_Loadout.m_iChaff;
		if (chaff)
			bundles--;
		Dropped(flares, bundles);
		Rpc(RpcDo_Decoys, flares, bundles);
		vector away = m_State.m_vVelocity * 0.5 - m_State.m_vUp * 30;
		ISA_FC_Ordnance.Decoy(GetOwner(), m_State.m_vPosition - m_State.m_vUp * 3, away, flare, chaff);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_Decoys(int flares, int bundles)
	{
		Dropped(flares, bundles);
	}

	protected void Dropped(int flares, int bundles)
	{
		if (!m_Loadout)
			return;
		if (m_Audio && (flares < m_Loadout.m_iFlares || bundles < m_Loadout.m_iChaff))
			m_Audio.Play("flare");
		if (m_State)
			ISA_FC_Flares.Drop(GetOwner(), m_State.m_vVelocity, Math.Max(0, m_Loadout.m_iFlares - flares),
				Math.Max(0, m_Loadout.m_iChaff - bundles));
		m_Loadout.m_iFlares = flares;
		m_Loadout.m_iChaff = bundles;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: struck by a weapon
	void Hit(float damage)
	{
		if (!IsServer() || m_bShotDown || damage <= 0)
			return;
		m_fHealth = ISA_VC_Condition.Remaining(m_fHealth, damage);
		m_fStill = 0;
		if (m_fHealth > 0)
		{
			int stage = ISA_VC_Condition.Stage(m_fHealth, m_Data.m_Structure.m_fHitPoints, SMOKING, BURNING);
			if (stage != m_iDamage)
			{
				m_iDamage = stage;
				Rpc(RpcDo_Damage, stage);
			}
			return;
		}
		m_bShotDown = true;
		m_State.m_bCrashed = true;
		Print("[ISA_FC] crashed: shot down, no hit points left");
		Rpc(RpcDo_ShotDown);
	}

	//! Server: what the game's own weapons have done, and what the fire does. The hit zone only measures: it is
	//! filled up again each time, and the aircraft's own hit points decide
	protected void TakeDamage(IEntity owner, float dt)
	{
		SCR_DamageManagerComponent manager = SCR_DamageManagerComponent.Cast(owner.FindComponent(SCR_DamageManagerComponent));
		if (manager)
		{
			HitZone zone = manager.GetDefaultHitZone();
			if (zone && zone.GetHealth() < zone.GetMaxHealth())
			{
				float lost = zone.GetMaxHealth() - zone.GetHealth();
				zone.SetHealth(zone.GetMaxHealth());
				Hit(lost);
			}
		}
		if (m_iDamage >= 2)
			Hit(m_Data.m_Structure.m_fHitPoints * BURN_SHARE * dt);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_Damage(int stage)
	{
		m_iDamage = stage;
	}

	//! Smoke, fire and the fireball, on every machine that draws
	protected void ShowDamage(IEntity owner)
	{
		if (System.IsConsoleApp())
			return;
		if (!m_HurtSmoke)
		{
			vector engine = m_Data.m_Mass.m_vCentreOfGravity - Vector(0, 0, 3);
			m_HurtSmoke = new ISA_FC_Effect(HURT_SMOKE, engine);
			m_HurtFire = new ISA_FC_Effect(HURT_FIRE, engine);
		}
		float smoke = 0;
		float fire = 0;
		if (m_State.m_bCrashed || m_iDamage >= 2)
			fire = 1;
		if (m_iDamage >= 1 || m_State.m_bCrashed)
			smoke = 1;
		m_HurtSmoke.Show(owner, smoke);
		m_HurtFire.Show(owner, fire);

		if (!m_State.m_bCrashed || m_bBlown)
			return;
		m_bBlown = true;
		// what hits the ground stops there; shot down high up, what is left of her still falls
		if (m_State.m_bOnGround || m_State.m_vPosition[1] - m_Environment.m_fGroundHeight < 8)
			m_State.m_vVelocity = vector.Zero;
		ParticleEffectEntitySpawnParams params = new ParticleEffectEntitySpawnParams();
		params.TargetWorld = owner.GetWorld();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = m_State.m_vPosition;
		ParticleEffectEntity fireball = ParticleEffectEntity.SpawnParticleEffect(FIREBALL, params);
		if (fireball)
			fireball.SetUseFrameEvent(true);
	}

	//! Server: the explosion itself, deadly to whoever is aboard or close by
	protected void BlowUp(IEntity owner)
	{
		IEntity pilot = GetPilot();
		if (pilot)
		{
			SCR_CharacterDamageManagerComponent body = SCR_CharacterDamageManagerComponent.Cast(pilot.FindComponent(SCR_CharacterDamageManagerComponent));
			if (body)
				body.Kill(Instigator.CreateInstigator(owner));
		}
		Resource resource = Resource.Load(WARHEAD);
		if (!resource || !resource.IsValid())
			return;
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = m_State.m_vPosition;
		IEntity charge = GetGame().SpawnEntityPrefab(resource, owner.GetWorld(), params);
		if (!charge)
			return;
		BaseTriggerComponent trigger = BaseTriggerComponent.Cast(charge.FindComponent(BaseTriggerComponent));
		if (!trigger)
			return;
		trigger.SetLive();
		trigger.OnUserTrigger(charge);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_ShotDown()
	{
		m_bShotDown = true;
		m_State.m_bCrashed = true;
	}

	//! Server: a weapon of this aircraft has burst, for all to see
	void ShowBurst(int serial, vector point, bool blast)
	{
		if (blast && !System.IsConsoleApp())
			ISA_FC_Ordnance.Flash(GetOwner().GetWorld(), point);
		Rpc(RpcDo_Burst, serial, point, blast);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_Burst(int serial, vector point, bool blast)
	{
		ISA_FC_Ordnance.Remove(serial);
		if (blast)
			ISA_FC_Ordnance.Flash(GetOwner().GetWorld(), point);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: looks around for the pilot and tells their machine
	protected void Scan(IEntity owner, IEntity pilot, float timeSlice)
	{
		int player = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(pilot);
		if (player == 0)
			return;
		Listen(owner, pilot, player, timeSlice);
		array<ref ISA_FC_Target> found = {};
		if (!m_Sensor.Look(owner, m_State, timeSlice, found))
			return;
		if (IsLocalPilot(pilot))
		{
			foreach (ISA_FC_Target seen : found)
				ISA_FC_Contacts.Put(seen.m_Id, seen.m_vPosition, seen.m_vVelocity, seen.m_vForward, seen.m_iFlags);
			ISA_FC_Laser.s_Server.Prune();
			foreach (ISA_FC_Spot lit : ISA_FC_Laser.s_Server.m_aSpots)
				ISA_FC_Laser.s_Heard.Put(lit.m_iOwner, lit.m_vPosition, lit.m_iCode);
			return;
		}
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(player));
		if (!controller)
			return;
		foreach (ISA_FC_Target target : found)
			controller.ISA_FC_SendContact(target.m_Id, target.m_vPosition, target.m_vVelocity, target.m_vForward, target.m_iFlags);
		ISA_FC_Laser.s_Server.Prune();
		foreach (ISA_FC_Spot spot : ISA_FC_Laser.s_Server.m_aSpots)
			controller.ISA_FC_SendSpot(spot.m_iOwner, spot.m_vPosition, spot.m_iCode);
	}

	//------------------------------------------------------------------------------------------------
	protected void RegisterSignals()
	{
		if (!m_Signals)
			return;
		array<string> names = {"ISA_FC_RPM", "ISA_FC_AB", "ISA_FC_Gear", "ISA_FC_Flaps", "ISA_FC_Airbrake", "ISA_FC_Elevator",
			"ISA_FC_Aileron", "ISA_FC_Rudder", "ISA_FC_Speed", "ISA_FC_Mach", "ISA_FC_G", "ISA_FC_AoA"};
		foreach (string name : names)
			m_aSignals.Insert(m_Signals.AddOrFindSignal(name, 0));
	}

	//! For animations, sounds and instruments of an airframe. Same order as the names above
	protected void PublishSignals()
	{
		if (m_aSignals.Count() < 12)
			return;
		m_Signals.SetSignalValue(m_aSignals[0], m_State.m_fRpm);
		m_Signals.SetSignalValue(m_aSignals[1], m_State.m_fAfterburner);
		m_Signals.SetSignalValue(m_aSignals[2], m_State.m_fGear);
		m_Signals.SetSignalValue(m_aSignals[3], m_State.m_fFlaps);
		m_Signals.SetSignalValue(m_aSignals[4], m_State.m_fAirbrake);
		m_Signals.SetSignalValue(m_aSignals[5], m_Inputs.m_fPitch);
		m_Signals.SetSignalValue(m_aSignals[6], m_Inputs.m_fRoll);
		m_Signals.SetSignalValue(m_aSignals[7], m_Inputs.m_fYaw);
		m_Signals.SetSignalValue(m_aSignals[8], m_State.m_fSpeed);
		m_Signals.SetSignalValue(m_aSignals[9], m_State.m_fMach);
		m_Signals.SetSignalValue(m_aSignals[10], m_State.m_fLoad);
		m_Signals.SetSignalValue(m_aSignals[11], m_State.m_fAlpha * Math.RAD2DEG);
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowWreck(IEntity owner)
	{
		if (!m_State.m_bCrashed || m_bWreckShown || !IsServer())
			return;
		m_bWreckShown = true;
		PrintFormat("[ISA_FC] %1 destroyed at %2", m_Data.m_sName, m_State.m_vPosition);
		BlowUp(owner);
		if (m_Data.m_Structure.m_sWreckEffect.IsEmpty())
			return;
		Resource resource = Resource.Load(m_Data.m_Structure.m_sWreckEffect);
		if (!resource || !resource.IsValid())
			return;
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = m_State.m_vPosition;
		GetGame().SpawnEntityPrefab(resource, owner.GetWorld(), params);
	}

	//------------------------------------------------------------------------------------------------
	//! The collision body: moved by script, never by the physics engine
	protected void BuildBody(IEntity owner)
	{
		if (owner.GetPhysics())
			owner.GetPhysics().Destroy();

		float length = m_Data.m_Placeholder.m_fLength;
		vector centre = m_Data.m_Mass.m_vCentreOfGravity;
		PhysicsGeom box = PhysicsGeom.CreateBox(Vector(length * 0.12, length * 0.1, length * 0.8));
		PhysicsGeomDef hull = new PhysicsGeomDef("hull", box, "{D745FD8FC67DB26A}Common/Materials/Game/stone.gamemat", EPhysicsLayerPresets.Vehicle);
		hull.Frame[3] = centre;
		PhysicsGeomDef geoms[] = {hull};
		Physics physics = Physics.CreateDynamicEx(owner, centre, m_Model.Mass(m_State), geoms);
		if (!physics)
		{
			Print("[ISA_FC] failed to create the collision body", LogLevel.ERROR);
			return;
		}
		physics.ChangeSimulationState(SimulationState.COLLISION);
	}

	//------------------------------------------------------------------------------------------------
	//! Stand-in until the airframe has a model: boxes for fuselage, wings, tail and the legs
	protected void BuildMesh(IEntity owner)
	{
		if (!m_Data.m_Placeholder.m_bShow)
			return;

		float length = m_Data.m_Placeholder.m_fLength;
		float span = m_Data.m_Aero.m_fWingSpan;
		vector cg = m_Data.m_Mass.m_vCentreOfGravity;

		array<vector> centres = {};
		array<vector> sizes = {};
		centres.Insert(Vector(0, cg[1], 0));
		sizes.Insert(Vector(length * 0.1, length * 0.09, length));
		centres.Insert(Vector(0, cg[1], -length * 0.06));
		sizes.Insert(Vector(span, 0.2, length * 0.18));
		centres.Insert(Vector(0, cg[1], -length * 0.42));
		sizes.Insert(Vector(span * 0.55, 0.15, length * 0.09));
		centres.Insert(Vector(0, cg[1] + length * 0.11, -length * 0.4));
		sizes.Insert(Vector(0.2, length * 0.16, length * 0.12));
		foreach (ISA_FC_Wheel wheel : m_Data.m_Gear.m_aWheels)
		{
			vector bottom = wheel.m_vPosition;
			float leg = Math.Max(0.2, cg[1] - bottom[1]);
			centres.Insert(Vector(bottom[0], bottom[1] + leg * 0.5, bottom[2]));
			sizes.Insert(Vector(0.25, leg, 0.45));
		}

		// always ten boxes of 24 corners and 36 indices: unused ones collapse into the middle of the fuselage
		vector verts[240];
		float uvs[480];
		int indices[360];
		for (int box = 0; box < 10; box++)
		{
			vector centre = centres[0];
			vector half = vector.Zero;
			if (box < centres.Count())
			{
				centre = centres[box];
				half = sizes[box] * 0.5;
			}
			AddBox(verts, uvs, indices, box, centre, half);
		}

		int numVertices[] = {240};
		int numIndices[] = {360};
		string materials[1] = {m_Data.m_Placeholder.m_sMaterial};
		Resource resource = MeshObject.Create(1, numVertices, numIndices, materials, 0);
		if (!resource)
			return;
		MeshObject mesh = resource.GetResource().ToMeshObject();
		if (!mesh)
			return;
		mesh.UpdateVerts(0, verts, uvs);
		mesh.UpdateIndices(0, indices);
		owner.SetObject(mesh, "");
	}

	//------------------------------------------------------------------------------------------------
	//! 24 corners and 36 indices of box number b
	protected void AddBox(vector verts[240], float uvs[480], int indices[360], int b, vector centre, vector half)
	{
		float x = half[0];
		float y = half[1];
		float z = half[2];
		vector c[8];
		c[0] = centre + Vector(-x, -y, -z);
		c[1] = centre + Vector( x, -y, -z);
		c[2] = centre + Vector( x, -y,  z);
		c[3] = centre + Vector(-x, -y,  z);
		c[4] = centre + Vector(-x,  y, -z);
		c[5] = centre + Vector( x,  y, -z);
		c[6] = centre + Vector( x,  y,  z);
		c[7] = centre + Vector(-x,  y,  z);

		int corners[24] = {2, 3, 0, 1, 7, 6, 5, 4, 4, 5, 1, 0, 6, 7, 3, 2, 7, 4, 0, 3, 5, 6, 2, 1};
		for (int i = 0; i < 24; i++)
		{
			int at = b * 24 + i;
			verts[at] = c[corners[i]];
			int side = i % 4;
			float u = 0;
			float v = 0;
			if (side == 1 || side == 2)
				u = 1;
			if (side >= 2)
				v = 1;
			uvs[at * 2] = u;
			uvs[at * 2 + 1] = v;
		}
		for (int face = 0; face < 6; face++)
		{
			int first = b * 24 + face * 4;
			int to = b * 36 + face * 6;
			indices[to] = first;
			indices[to + 1] = first + 1;
			indices[to + 2] = first + 2;
			indices[to + 3] = first + 2;
			indices[to + 4] = first + 3;
			indices[to + 5] = first;
		}
	}
}

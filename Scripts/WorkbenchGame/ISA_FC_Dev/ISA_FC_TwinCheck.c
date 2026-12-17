//! Exercises the opt-in twin engine solver with an unmodified two-engine preset or an addon's own data.
class ISA_FC_TwinTests
{
	int m_iChecks;
	int m_iFailures;

	protected void Check(bool ok, string item)
	{
		m_iChecks++;
		if (!ok)
		{
			m_iFailures++;
			PrintFormat("ISA_FC_TWIN failed %1", item);
		}
	}

	// Compare one undisturbed solver tick to the torque at the two exhaust centres.
	protected void CheckYaw(ISA_FC_AircraftData data, ISA_FC_FlightModel model, ISA_FC_Environment air)
	{
		vector a = data.m_Fx.m_aNozzles[0].m_vPosition;
		vector b = data.m_Fx.m_aNozzles[1].m_vPosition;
		float arm = Math.AbsFloat(b[0] - a[0]) * 0.5;
		Check(arm > 0, "separate exhaust positions");
		ISA_FC_Inputs input = new ISA_FC_Inputs();
		input.m_fThrottle = 0.8;
		input.m_bGearDown = false;
		float first;
		for (int side = 0; side < 3; side++)
		{
			ISA_FC_State s = new ISA_FC_State();
			s.m_vPosition = Vector(0, 3050, 0);
			s.m_vVelocity = Vector(0, 0, 140);
			s.m_fFuel = 5000;
			s.m_Twin = new ISA_FC_TwinSystems();
			s.m_Twin.ToggleBoth(s);
			ISA_FC_JetEngine jet = new ISA_FC_JetEngine();
			jet.Step(s, data.m_Engine, 0, ISA_FC_Math.SEA_DENSITY, 0, data.m_Engine.m_fStartTime + 1);
			jet.Step(s, data.m_Engine, 0, ISA_FC_Math.SEA_DENSITY, 0, data.m_Engine.m_fStartTime + 1);
			if (side == 0) s.m_Twin.Worked(s, "FC_ENGINE_R", 0);
			if (side == 1) s.m_Twin.Worked(s, "FC_ENGINE_L", 0);
			model.Step(s, input, air, ISA_FC_FlightModel.STEP);
			float expected = s.m_fThrust * arm * ISA_FC_FlightModel.STEP / data.m_Mass.m_fInertiaYaw;
			if (side == 0)
			{
				first = s.m_fYawRate;
				Check(first > 0 && Math.AbsFloat(first - expected) < 0.000001, "left engine yaw moment");
			}
			if (side == 1)
				Check(s.m_fYawRate < 0 && Math.AbsFloat(s.m_fYawRate + first) < 0.000001, "right engine mirrors left");
			if (side == 2)
				Check(s.m_fThrust > 0 && Math.AbsFloat(s.m_fYawRate) < 0.000001, "balanced pair holds heading");
		}
	}

	protected void CheckSound(ISA_FC_EngineData engine)
	{
		ISA_FC_State left = new ISA_FC_State();
		ISA_FC_State right = new ISA_FC_State();
		ISA_FC_EngineMix port = new ISA_FC_EngineMix();
		ISA_FC_EngineMix starboard = new ISA_FC_EngineMix();
		float dt = ISA_FC_FlightModel.STEP;
		left.m_eEngine = ISA_FC_EEngineState.RUNNING;
		left.m_fRpm = 1;
		left.m_fAfterburner = 0.8;
		right.m_eEngine = ISA_FC_EEngineState.STARTING;
		right.m_fStartTimer = Math.Max(0.5, engine.m_fJfsTime);
		right.m_fRpm = 0.15;
		port.Sample(left, engine, true, 0, 0, 1, 1, dt);
		starboard.Sample(right, engine, true, 0, 0, 1, 1, dt);
		Check(port.m_iEvents == 0 && starboard.m_iEvents == 0, "no transient on joining");
		Check(port.m_fStarter == 0 && Math.AbsFloat(starboard.m_fStarter - 0.2) < 0.001, "starter in closed cabin with other engine running");
		Check(port.m_fWhinePitch > starboard.m_fWhinePitch && port.m_fCabinPitch > starboard.m_fCabinPitch, "separate pitches");
		Check(port.m_fCabin > starboard.m_fCabin && port.m_fDistant == 0 && starboard.m_fDistant == 0, "cabin mix");
		float closed = port.m_fWhine;
		right.m_fRpm = 0.21;
		starboard.Sample(right, engine, true, 0, 0, 1, 1, dt);
		port.Sample(left, engine, true, 1, 0, 1, 1, dt);
		Check(port.m_iEvents == 0 && starboard.m_iEvents == ISA_FC_EngineMix.IGNITION, "second lightoff");
		Check(port.m_fWhine > closed, "open canopy");
		starboard.Sample(right, engine, true, 0, 0, 1, 1, dt);
		Check(starboard.m_iEvents == 0, "lightoff only once");
		right.m_eEngine = ISA_FC_EEngineState.RUNNING;
		right.m_fRpm = 0.9;
		right.m_fAfterburner = 0.5;
		starboard.Sample(right, engine, false, 0, -1, 1, 1, dt);
		Check(starboard.m_iEvents == ISA_FC_EngineMix.POWER_UP && starboard.m_fDistant > 0 && starboard.m_fCabin == 0, "outside transition");
		float rear = starboard.m_fRoar;
		float pitch = starboard.m_fRoarPitch;
		starboard.Sample(right, engine, false, 0, 1, 1.2, 1, dt);
		Check(starboard.m_fRoar < rear && starboard.m_fRoarPitch > pitch, "direction and motion");
		left.m_eEngine = ISA_FC_EEngineState.OFF;
		left.m_fAfterburner = 0;
		port.Sample(left, engine, false, 0, 0, 1, 1, dt);
		Check(port.m_iEvents == ISA_FC_EngineMix.SHUTDOWN && starboard.m_iEvents == 0, "one shutdown");
		left.m_fRpm = 0;
		port.Sample(left, engine, false, 0, 0, 1, 1, dt);
		Check(port.m_fWhine == 0 && port.m_fRoar == 0 && port.m_fDistant == 0 && starboard.m_fWhine > 0, "isolated silent side");
		starboard.Reset();
		right.m_eEngine = ISA_FC_EEngineState.OFF;
		right.m_fAfterburner = 0;
		starboard.Sample(right, engine, false, 0, 0, 1, 1, dt);
		Check(starboard.m_iEvents == 0, "listeners returning after shutdown");
	}

	protected void CheckFlight(ISA_FC_AircraftData data)
	{
		ISA_FC_State flight = new ISA_FC_State();
		flight.m_fFuel = 5000;
		flight.m_vPosition = Vector(0, 3050, 0);
		flight.m_vVelocity = Vector(0, 0, 140);
		flight.m_Twin = new ISA_FC_TwinSystems();
		flight.m_Twin.ToggleBoth(flight);
		ISA_FC_Inputs inputs = new ISA_FC_Inputs();
		inputs.m_iFlaps = 2;
		inputs.m_bAirbrake = true;
		inputs.m_bGearDown = false;
		ISA_FC_Environment air = new ISA_FC_Environment();
		air.m_fSeaLevel = 50;
		for (int w = 0; w < data.m_Gear.m_aWheels.Count(); w++)
			air.m_aWheels.Insert(new ISA_FC_Contact());
		for (int p = 0; p < data.m_Structure.m_aPoints.Count(); p++)
			air.m_aPoints.Insert(new ISA_FC_Contact());
		ISA_FC_FlightModel model = new ISA_FC_FlightModel(data);
		CheckYaw(data, model, air);
		ISA_FC_JetEngine engine = new ISA_FC_JetEngine();
		engine.Step(flight, data.m_Engine, 0, ISA_FC_Math.SEA_DENSITY, 0, data.m_Engine.m_fStartTime + 0.1);
		engine.Step(flight, data.m_Engine, 0, ISA_FC_Math.SEA_DENSITY, 0, data.m_Engine.m_fStartTime + 0.1);
		flight.m_Twin.Worked(flight, "FC_HYD_L", 0);
		flight.m_Twin.Worked(flight, "FC_HYD_R", 0);
		for (int i = 0; i < 12; i++)
			model.Step(flight, inputs, air, ISA_FC_FlightModel.STEP);
		Check(flight.m_fFlaps == 0 && flight.m_fAirbrake == 0, "flight model without pumps");
		Check(flight.m_fThrust > 0 && flight.m_fFuel < 5000 && !flight.m_bCrashed, "flight model thrust and burn");
		Check(Math.AbsFloat(flight.m_Twin.m_fCabinFeet - 8000) < 1, "flight model cabin");
		flight.m_Twin.Worked(flight, "FC_HYD_R", 1);
		for (int j = 0; j < 12; j++)
			model.Step(flight, inputs, air, ISA_FC_FlightModel.STEP);
		Check(flight.m_fFlaps > 0 && flight.m_fAirbrake > 0 && flight.m_fGear < 1, "flight model with one pump");
	}

	protected vector BrakeRoll(ISA_FC_AircraftData data, float left, float right, bool parking = false)
	{
		ISA_FC_FlightModel model = new ISA_FC_FlightModel(data);
		ISA_FC_Environment ground = new ISA_FC_Environment();
		ISA_FC_State state = new ISA_FC_State();
		state.m_vVelocity = Vector(0, 0, 12);
		state.m_fFuel = 1000;
		ISA_FC_Inputs input = new ISA_FC_Inputs();
		input.m_bParkingBrake = parking;
		input.SetBrakes(left, right);
		for (int w = 0; w < data.m_Gear.m_aWheels.Count(); w++)
		{
			ISA_FC_Contact wheel = new ISA_FC_Contact();
			wheel.m_bValid = true;
			wheel.m_vPoint = model.WheelOffset(w) + vector.Up * data.m_Gear.m_fStaticCompression;
			ground.m_aWheels.Insert(wheel);
		}
		for (int p = 0; p < data.m_Structure.m_aPoints.Count(); p++)
			ground.m_aPoints.Insert(new ISA_FC_Contact());
		model.Step(state, input, ground, ISA_FC_FlightModel.STEP);
		return Vector(state.m_vVelocity[2], state.m_fYawRate, 0);
	}

	protected void CheckFlightFrame(ISA_FC_Inputs input, ISA_FC_State s)
	{
		ISA_FC_State peer = new ISA_FC_State();
		ISA_FC_Inputs controls = new ISA_FC_Inputs();
		array<int> frame = {};
		s.m_fSpeed = 379.37;
		s.m_fIndicated = 228.491;
		s.m_fMach = 1.10522;
		s.m_fLoad = -2.864;
		s.m_fAlpha = -0.25704;
		s.m_fBeta = 0.03547;
		s.m_fHook = 0.21;
		s.m_fCanopy = 0.43;
		s.m_fProbe = 0.62;
		s.m_fAfterburner = 0.91;
		s.m_fNozzlePosition = 0.37;
		ISA_FC_FlightFrame.Pack(frame, 17, input, s);
		Check(frame.Count() == ISA_FC_FlightFrame.WORDS && frame[0] == 17 && ISA_FC_FlightFrame.Restore(frame, controls, peer), "flight frame");
		Check(Math.AbsFloat(ISA_FC_Engine.Nozzle(peer, 0.6) - 0.37) < 0.00001, "single engine mid-travel");
		Check(Math.AbsFloat(peer.m_fSpeed - s.m_fSpeed) < 0.011 && Math.AbsFloat(peer.m_fIndicated - s.m_fIndicated) < 0.011
			&& Math.AbsFloat(peer.m_fMach - s.m_fMach) < 0.00006, "airspeed indications");
		Check(Math.AbsFloat(peer.m_fLoad - s.m_fLoad) < 0.0006 && Math.AbsFloat(peer.m_fAlpha - s.m_fAlpha) < 0.00006
			&& Math.AbsFloat(peer.m_fBeta - s.m_fBeta) < 0.00006, "negative load and signed airflow angles");
		Check(Math.AbsFloat(peer.m_fHook - s.m_fHook) < 0.002 && Math.AbsFloat(peer.m_fCanopy - s.m_fCanopy) < 0.002
			&& Math.AbsFloat(peer.m_fProbe - s.m_fProbe) < 0.002 && Math.AbsFloat(peer.m_fAfterburner - s.m_fAfterburner) < 0.002,
			"intermediate actuator positions");
		s.m_fLoad = 5.21;
		s.m_fAlpha = 2.41;
		s.m_fBeta = -0.31;
		s.m_fIndicated = 704;
		s.m_fCanopy = 1;
		s.m_fProbe = 0;
		ISA_FC_FlightFrame.Pack(frame, 0, input, s);
		ISA_FC_FlightFrame.Restore(frame, controls, peer);
		Check(Math.AbsFloat(peer.m_fLoad - s.m_fLoad) < 0.0006 && Math.AbsFloat(peer.m_fAlpha - s.m_fAlpha) < 0.00006
			&& Math.AbsFloat(peer.m_fBeta - s.m_fBeta) < 0.00006 && peer.m_fIndicated == 704 && peer.m_fCanopy == 1
			&& peer.m_fProbe == 0, "positive load, negative slip and sign bits");
		s.m_Twin = new ISA_FC_TwinSystems();
		peer.m_Twin = new ISA_FC_TwinSystems();
		s.m_Twin.m_Left.m_fNozzlePosition = 0.31;
		s.m_Twin.m_Right.m_fNozzlePosition = 1;
		ISA_FC_FlightFrame.Pack(frame, 0, input, s);
		ISA_FC_FlightFrame.Restore(frame, controls, peer);
		Check(Math.AbsFloat(peer.m_Twin.m_Left.m_fNozzlePosition - 0.31) < 0.00001
			&& peer.m_Twin.m_Right.m_fNozzlePosition == 1, "independent nozzle positions");
		frame.Resize(ISA_FC_FlightFrame.INSTRUMENT_WORDS);
		Check(ISA_FC_FlightFrame.Restore(frame, controls, peer) && peer.m_fNozzlePosition < 0
			&& peer.m_Twin.m_Left.m_fNozzlePosition < 0 && peer.m_Twin.m_Right.m_fNozzlePosition < 0,
			"previous instruments without nozzle travel");
		frame.Resize(4);
		Check(!ISA_FC_FlightFrame.Valid(frame), "truncated instruments rejected");
		frame.Resize(3);
		controls.Neutral();
		Check(ISA_FC_FlightFrame.Valid(frame) && !ISA_FC_FlightFrame.Restore(frame, controls, peer)
			&& controls.m_fPitch == input.m_fPitch && peer.m_fFlaps == s.m_fFlaps, "previous controls-only packet");
	}

	void CheckIndicators(ISA_FC_CockpitData panel)
	{
		ISA_FC_PanelBindings bindings = new ISA_FC_PanelBindings(panel, false);
		int found;
		bool cage;
		foreach (ISA_FC_PanelBinding binding : bindings.m_aEntries)
		{
			ISA_FC_SwitchData sw = panel.m_aSwitches[binding.m_iIndex];
			if (sw.m_sId == "DED_BRT")
				cage = binding.m_sAction == "ISA_FC_StandbyCage" && sw.m_iPositions == 2 && sw.m_iStart == 0 && sw.m_aSlides[1] > sw.m_aSlides[0];
			if (sw.m_sId == "MAL")
			{
				Check(sw.m_iPositions == 2 && sw.m_iStart == 1 && sw.m_aTurns.Count() == 2 && binding.m_iWay == 0, "warning lamp selector");
				found++;
			}
			if (sw.m_sId == "AOA")
			{
				Check(sw.m_iPositions == 3 && sw.m_iStart == 2 && sw.m_aTurns.Count() == 3 && binding.m_iWay != 0, "indexer selector");
				found++;
			}
			if (sw.m_sId == "MAL_IND" && binding.m_sAction == "ISA_FC_LampTest") found++;
		}
		Check(found == 4, "indicator bindings");
		Check(cage, "standby attitude cage and travel");
		int rolls, pitches;
		foreach (ISA_FC_GaugeData gauge : panel.m_aGauges)
		{
			foreach (ISA_FC_GaugeTerm term : gauge.m_aTerms)
			{
				if (term.m_iValue == ISA_FC_EGauge.STANDBY_PITCH) pitches++;
				else if (term.m_iValue == ISA_FC_EGauge.STANDBY_ROLL) rolls++;
				else continue;
				Resource model = Resource.Load(gauge.m_sModel);
				Check(model && model.IsValid(), gauge.m_sName);
			}
		}
		Check(rolls == 2 && pitches == 1, "standby drum and bank pointer");
		Check(ISA_FC_Avionics.HudLightScale(1, 21599, 0.5) == 0.55 && ISA_FC_Avionics.HudLightScale(1, 21600, 0.5) == 1
			&& ISA_FC_Avionics.HudLightScale(1, 64799, 0.5) == 1 && ISA_FC_Avionics.HudLightScale(1, 64800, 0.5) == 0.55, "F16 HUD auto");
		Check(ISA_FC_Avionics.HudLightScale(0, 43200, 0.5) == 0.5 && ISA_FC_Avionics.HudLightScale(2, 0, 0.5) == 1, "F16 HUD manual");
		Check(ISA_FC_Mfd.IndicatorInk(0xFFFFB020, 0) == 0xFF724F0E && ISA_FC_Mfd.IndicatorInk(0xFFFFB020, 1) == 0xFFB27B16
			&& ISA_FC_Mfd.IndicatorInk(0xFFFFB020, 2) == 0xFFFFB020, "indicator colour levels");
	}

	void CheckControls(ISA_FC_AircraftData data)
	{
		vector free = BrakeRoll(data, 0, 0);
		vector left = BrakeRoll(data, 1, 0);
		vector right = BrakeRoll(data, 0, 1);
		vector both = BrakeRoll(data, 1, 1);
		Check(left[1] < free[1] && right[1] > free[1], "brake yaw directions");
		Check(both[0] < Math.Min(left[0], right[0]) && Math.Max(left[0], right[0]) < free[0], "wheel deceleration");
		Check(BrakeRoll(data, 0, 0.3, true) == both, "parking holds both wheels");
		ISA_FC_Inputs input = new ISA_FC_Inputs();
		ISA_FC_State state = new ISA_FC_State();
		input.m_fPitch = -1;
		input.m_fYaw = 0.82;
		input.SetBrakes(0.48, 0.19);
		state.m_fSurfacePitch = 1;
		state.m_fSurfaceRoll = -1;
		state.m_bSurfaces = true;
		state.m_bEpu = true;
		state.m_fFlaps = 0.5;
		state.m_fAirbrake = 0.8;
		int controls = ISA_FC_ControlPose.Controls(input);
		int surfaces = ISA_FC_ControlPose.Surfaces(state);
		input.Neutral();
		Check(input.Pedal(-1) == 0 && input.Pedal(1) == 0 && input.m_fYaw == 0, "release both pedals");
		ISA_FC_State peer = new ISA_FC_State();
		ISA_FC_ControlPose.Restore(input, peer, controls, surfaces);
		Check(input.m_fPitch == -1 && input.m_fRoll == 0 && Math.AbsFloat(input.m_fYaw - 0.82) < 0.008, "pilot axes");
		Check(Math.AbsFloat(input.Pedal(-1) - 0.48) < 0.017 && Math.AbsFloat(input.Pedal(1) - 0.19) < 0.017, "pedal channels");
		Check(peer.m_bSurfaces && peer.m_bEpu && peer.m_fSurfacePitch == 1 && peer.m_fSurfaceRoll == -1 && peer.m_fSurfaceYaw == 0, "independent surface axes");
		Check(peer.m_fFlaps == 0.5 && Math.AbsFloat(peer.m_fAirbrake - 0.8) < 0.001, "partial flap and speed brake travel");
		CheckFlightFrame(input, state);
	}

	void Run(ISA_FC_AircraftData data)
	{
		if (!data || data.m_Engine.m_iCount != 2)
		{
			Check(false, "expected two-engine preset");
			return;
		}
		ISA_FC_EngineData d = data.m_Engine;
		ISA_FC_JetEngine jet = new ISA_FC_JetEngine();
		ISA_FC_State s = new ISA_FC_State();
		s.m_fFuel = 10000;
		ISA_FC_TwinSystems twin = new ISA_FC_TwinSystems();
		s.m_Twin = twin;
		float rho = ISA_FC_Math.SEA_DENSITY;
		float dt = ISA_FC_FlightModel.STEP;
		twin.Worked(s, "MAIN_PWR", 0);
		twin.Worked(s, "FC_ENGINE_L", 1);
		twin.Worked(s, "FC_CRANK", 0);
		Check(s.m_eEngine == ISA_FC_EEngineState.OFF, "unpowered");
		twin.Worked(s, "MAIN_PWR", 2);
		twin.Worked(s, "FC_CRANK", 1);
		Check(s.m_eEngine == ISA_FC_EEngineState.OFF, "neutral");
		twin.Worked(s, "FC_CRANK", 2);
		twin.Worked(s, "FC_CRANK", 2);
		Check(twin.m_Left.m_eEngine == ISA_FC_EEngineState.OFF && twin.m_Right.m_eEngine == ISA_FC_EEngineState.STARTING, "right only");
		twin.Worked(s, "FC_ENGINE_R", 0);
		twin.Worked(s, "MAIN_PWR", 2);
		twin.Worked(s, "FC_CRANK", 0);
		Check(s.m_eEngine == ISA_FC_EEngineState.STARTING && twin.m_Right.m_eEngine == ISA_FC_EEngineState.OFF, "start left");
		jet.Step(s, d, 0, rho, 0, 1);
		twin.Worked(s, "MAIN_PWR", 0);
		jet.Step(s, d, 0, rho, 0, dt);
		Check(s.m_eEngine == ISA_FC_EEngineState.OFF, "start interrupted");
		twin.Worked(s, "MAIN_PWR", 2);
		twin.Worked(s, "FC_ENGINE_L", 1);
		jet.Step(s, d, 0, rho, 0, d.m_fStartTime + dt);
		float one = jet.Step(s, d, 0, rho, 0, dt);
		Check(one > 0 && twin.m_Left.m_eEngine == ISA_FC_EEngineState.RUNNING && twin.m_Right.m_eEngine == ISA_FC_EEngineState.OFF, "left only");
		Check(twin.Pressure(false) > 1200 && twin.Pressure(true) == 0 && s.Hydraulics(), "one pump");
		Check(s.EngineAt(-1) == twin.m_Left && s.EngineAt(1) == twin.m_Right && s.EngineAt(0) == s, "emitter sides");
		twin.Worked(s, "FC_HYD_L", 0);
		Check(!s.Hydraulics(), "pumps offline");
		twin.Worked(s, "FC_HYD_L", 1);
		Check(s.Hydraulics() && twin.Generating(), "pump restored");
		twin.Worked(s, "FC_GEN_L", 0);
		Check(!twin.Generating(), "generator isolated");
		twin.Worked(s, "FC_ENGINE_R", 1);
		jet.Step(s, d, 0, rho, 0, d.m_fStartTime + dt);
		float both = jet.Step(s, d, 0, rho, 0, dt);
		Check(twin.Generating() && twin.Pressure(true) > 1200, "right online");
		Check(Math.AbsFloat(both - 2 * one) < 0.1, "combined thrust");
		twin.Worked(s, "FC_HYD_R", 0);
		Check(twin.Pressure(true) == 0 && s.Hydraulics(), "isolated right pump");
		twin.Worked(s, "FC_HYD_R", 1);
		ISA_FC_State standard = new ISA_FC_State();
		standard.m_fFuel = s.m_fFuel;
		standard.m_eEngine = ISA_FC_EEngineState.RUNNING;
		standard.m_fRpm = d.m_fIdleRpm;
		float legacy = jet.Step(standard, d, 0, rho, 0, dt);
		Check(standard.EngineAt(-1) == standard && standard.EngineAt(1) == standard, "standard emitters");
		Check(!standard.m_Twin && Math.AbsFloat(legacy - both) < 0.1 && standard.Hydraulics(), "standard aircraft unchanged");
		standard.m_fRpm = 1;
		jet.Step(standard, d, d.m_fAfterburnerDetent, rho, 0, 0.25);
		Check(Math.AbsFloat(ISA_FC_Engine.Nozzle(standard, d.m_fIdleRpm) - 0.8) < 0.001, "indicated nozzle follows actuator");
		float before = s.m_fFuel;
		for (int i = 0; i < 1200; i++)
			jet.Step(s, d, 0, rho, 0, dt);
		Check(Math.AbsFloat(before - s.m_fFuel - s.m_fFuelRate * dt * 1200) < 0.003, "shared tank precision");
		ISA_FC_Inputs levers = new ISA_FC_Inputs();
		ISA_FC_TwinSystems replica = new ISA_FC_TwinSystems();
		twin.SetThrottles(levers, -0.1, 1.1);
		Check(levers.m_fThrottle == 0.5 && twin.Throttle(0.5, false) == 0 && twin.Throttle(0.5, true) == 1, "lever bounds");
		for (int sideIndex = 0; sideIndex < 2; sideIndex++)
		{
			if (sideIndex == 0) twin.SetThrottles(levers, 0.72, 0.12);
			else twin.SetThrottles(levers, 0.12, 0.72);
			float mean = levers.m_fThrottle;
			jet.Step(s, d, mean, rho, 0, 8);
			ISA_FC_State high = twin.m_Left;
			ISA_FC_State low = twin.m_Right;
			if (sideIndex == 1)
			{
				high = twin.m_Right;
				low = twin.m_Left;
			}
			Check(high.m_fRpm > low.m_fRpm && high.m_fThrust > low.m_fThrust && high.m_fFuelRate > low.m_fFuelRate, "differential throttle");
			Check(replica.Read(twin.Settings(), twin.Channel(twin.m_Left), twin.Channel(twin.m_Right), twin.Instruments()), "split snapshot");
			Check(Math.AbsFloat(replica.Throttle(mean, sideIndex == 1) - 0.72) < 0.002 && replica.Settings() == twin.Settings(), "split restored");
		}
		twin.SetThrottles(levers, 0.5, 0.5);
		Check(twin.Settings() < (1 << 23) && replica.Read(twin.Settings(), twin.Channel(twin.m_Left), twin.Channel(twin.m_Right), twin.Instruments())
			&& replica.Throttle(0.5, true) == 0.5 && replica.Throttle(0.5, false) == 0.5, "common lever snapshot");
		Check(!replica.Read(twin.Settings() | (128 << 23), vector.Zero, vector.Zero, vector.Zero) && replica.Settings() == twin.Settings(), "invalid split rejected");
		twin.Worked(s, "FC_LIMIT_L", 0);
		twin.Worked(s, "FC_LIMIT_R", 10);
		jet.Step(s, d, 1, rho, 0, 2);
		Check(twin.m_Left.m_fRpm < twin.m_Right.m_fRpm && twin.m_Left.m_fFuelRate < twin.m_Right.m_fFuelRate, "independent limits");
		s.m_vPosition = Vector(0, 10050, 0);
		twin.Cabin(s, 50, 1);
		float cabin = twin.m_fCabinFeet;
		Check(Math.AbsFloat(cabin - 12413.78) < 0.1, "cabin sea level reference");
		twin.Worked(s, "FC_CABIN", 0);
		twin.Cabin(s, 50, 1);
		Check(Math.AbsFloat(twin.m_fCabinFeet - cabin - 1800) < 0.1, "vent");
		twin.Worked(s, "FC_CABIN", 1);
		twin.Cabin(s, 50, 1);
		Check(Math.AbsFloat(twin.m_fCabinFeet - cabin - 1755) < 0.1, "repressurise");
		s.m_fCanopy = 1;
		twin.Cabin(s, 50, 1);
		Check(Math.AbsFloat(twin.m_fCabinFeet - cabin - 3555) < 0.1, "open canopy");
		s.m_fCanopy = 0;
		twin.Worked(s, "FC_FEED_R", 0);
		Check(twin.m_Right.m_eEngine == ISA_FC_EEngineState.OFF && twin.m_Right.m_fFuelRate == 0 && s.m_eEngine == ISA_FC_EEngineState.RUNNING, "feed isolation");
		twin.Worked(s, "FC_ENGINE_R", 1);
		Check(twin.m_Right.m_eEngine == ISA_FC_EEngineState.OFF, "no feed");
		twin.Worked(s, "FC_FEED_R", 1);
		twin.Worked(s, "FC_ENGINE_R", 1);
		jet.Step(s, d, 0.5, rho, 0, 1.5);
		ISA_FC_TwinSystems peer = new ISA_FC_TwinSystems();
		Check(peer.Read(twin.Settings(), twin.Channel(twin.m_Left), twin.Channel(twin.m_Right), twin.Instruments()), "snapshot accepted");
		Check(peer.Settings() == twin.Settings() && peer.m_Right.m_fStartTimer == twin.m_Right.m_fStartTimer && peer.m_Right.m_eEngine == ISA_FC_EEngineState.STARTING, "restart snapshot");
		Check(peer.m_fCabinFeet == twin.m_fCabinFeet && peer.m_Left.m_fFuelRate == twin.m_Left.m_fFuelRate && peer.Pressure(false) == twin.Pressure(false), "instrument snapshot");
		Check(!peer.Read(-1, vector.Zero, vector.Zero, vector.Zero) && !peer.Read(0, Vector(4, 0, 0), vector.Zero, vector.Zero) && peer.Settings() == twin.Settings(), "invalid snapshot unchanged");
		twin.ToggleBoth(s);
		Check(twin.m_Right.m_eEngine == ISA_FC_EEngineState.OFF && twin.m_Left.m_eEngine == ISA_FC_EEngineState.RUNNING, "paired shutdown cuts right first");
		jet.Step(s, d, 0, rho, 0, d.m_fShutdownTime + dt);
		Check(s.m_eEngine == ISA_FC_EEngineState.OFF, "left cutoff after right coast-down");
		twin.Worked(s, "FC_GEN_L", 1);
		twin.ToggleBoth(s);
		Check(twin.m_Left.m_eEngine == ISA_FC_EEngineState.STARTING && twin.m_Right.m_eEngine == ISA_FC_EEngineState.OFF, "left first");
		jet.Step(s, d, 0, rho, 0, d.m_fStartTime - 0.1);
		Check(twin.Generating() && twin.m_Right.m_eEngine == ISA_FC_EEngineState.OFF, "generator before right starter");
		jet.Step(s, d, 0, rho, 0, 0.2);
		Check(twin.m_Left.m_eEngine == ISA_FC_EEngineState.RUNNING && twin.m_Left.m_fRpm >= d.m_fIdleRpm &&
			twin.m_Right.m_eEngine == ISA_FC_EEngineState.STARTING && twin.m_Right.m_fStartTimer == 0, "right begins at left idle");
		jet.Step(s, d, 0, rho, 0, d.m_fStartTime + dt);
		Check(twin.m_Right.m_eEngine == ISA_FC_EEngineState.RUNNING, "paired start complete");
		twin.ToggleBoth(s);
		jet.Step(s, d, 0, rho, 0, dt);
		Check(twin.m_Right.m_fRpm > 0.01 && twin.m_Left.m_eEngine == ISA_FC_EEngineState.RUNNING, "left runs while right coasts");
		jet.Step(s, d, 0, rho, 0, d.m_fShutdownTime + dt);
		Check(s.m_eEngine == ISA_FC_EEngineState.OFF, "paired shutdown complete");
		twin.ToggleBoth(s);
		twin.ToggleBoth(s);
		jet.Step(s, d, 0, rho, 0, d.m_fStartTime + dt);
		Check(s.m_eEngine == ISA_FC_EEngineState.OFF, "aborted sequence stays off");
		twin.ToggleBoth(s);
		jet.Step(s, d, 0, rho, 0, d.m_fStartTime + dt);
		jet.Step(s, d, 0, rho, 0, d.m_fStartTime + dt);
		s.m_fFuel = 0.00001;
		float empty = jet.Step(s, d, 1, rho, 0, 1);
		Check(empty == 0 && s.m_fFuel == 0 && s.m_eEngine == ISA_FC_EEngineState.OFF && s.m_fFuelRate == 0, "fuel exhausted");
		CheckControls(data);
		CheckFlight(data);
		CheckSound(d);
		PrintFormat("ISA_FC_TWIN %1 checks=%2 failed=%3", data.m_sName, m_iChecks, m_iFailures);
	}
}

[WorkbenchPluginAttribute(name: "ISA FC twin engine test", wbModules: {"ResourceManager"})]
class ISA_FC_TwinCheck : WorkbenchPlugin
{
	override void RunCommandline()
	{
		ISA_FC_TwinTests tests = new ISA_FC_TwinTests();
		tests.Run(ISA_FC_AircraftData.Load("{6C2F1A7E9B4D1002}Configs/Aircraft/ISA_FC_F15C.conf"));
	}

	override void Run()
	{
		RunCommandline();
	}
}

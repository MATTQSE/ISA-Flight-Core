//! Six degrees of freedom, computed by script: forces move the centre of gravity, the controls and the ground turn
//! the aircraft. Nothing of the world is read here, the ground comes in through the environment.
//! tools/flight_sim.py is the same model in Python, for trying numbers without the game.
class ISA_FC_FlightModel
{
	static const float STEP = 0.008333333;    // [s] 120 steps a second

	protected ref ISA_FC_AircraftData m_Data;
	protected ref ISA_FC_Engine m_Engine;
	protected float m_fEngineOffset;

	// sums of one step
	protected vector m_vForce;
	protected float m_fFriction = 1; // skin friction against sea level (ISA_FC_Math.Friction)
	protected float m_fMomentPitch;
	protected float m_fMomentYaw;
	protected float m_fMomentRoll;
	protected ref array<bool> m_aTouching = {};

	//------------------------------------------------------------------------------------------------
	void ISA_FC_FlightModel(ISA_FC_AircraftData data)
	{
		m_Data = data;
		m_Engine = ISA_FC_Engine.Create(data.m_Engine.m_eType);
		if (data.m_Fx && data.m_Fx.m_aNozzles && data.m_Fx.m_aNozzles.Count() == 2)
		{
			vector a = data.m_Fx.m_aNozzles[0].m_vPosition;
			vector b = data.m_Fx.m_aNozzles[1].m_vPosition;
			m_fEngineOffset = Math.AbsFloat(a[0] - b[0]) * 0.5;
		}
		for (int i = 0; i < data.m_Gear.m_aWheels.Count(); i++)
			m_aTouching.Insert(true);
	}

	//------------------------------------------------------------------------------------------------
	float Mass(ISA_FC_State state)
	{
		return Math.Max(100, m_Data.m_Mass.m_fEmptyMass + m_Data.m_Mass.m_fPayload + state.m_fStoresMass + state.m_fFuel);
	}

	//------------------------------------------------------------------------------------------------
	//! Offsets from the centre of gravity of a wheel and of a point of the airframe
	vector WheelOffset(int wheel)
	{
		return m_Data.m_Gear.m_aWheels[wheel].m_vPosition - m_Data.m_Mass.m_vCentreOfGravity;
	}

	vector PointOffset(int point)
	{
		return m_Data.m_Structure.m_aPoints[point].m_vPosition - m_Data.m_Mass.m_vCentreOfGravity;
	}

	//------------------------------------------------------------------------------------------------
	void Step(ISA_FC_State state, ISA_FC_Inputs inputs, ISA_FC_Environment environment, float dt)
	{
		float mass = Mass(state);
		StepSystems(state, inputs, dt);

		ISA_FC_Math.s_fSeaLevel = environment.m_fSeaLevel;
		float density, soundSpeed, staticPressure, temperature;
		ISA_FC_Math.Air(state.m_vPosition[1] - environment.m_fSeaLevel, density, soundSpeed, staticPressure, temperature);
		m_fFriction = ISA_FC_Math.Friction(density, temperature);

		float speed = state.m_vVelocity.Length();
		float alpha = 0;
		float beta = 0;
		if (speed > 2)
		{
			float ahead = vector.Dot(state.m_vVelocity, state.m_vForward);
			float above = vector.Dot(state.m_vVelocity, state.m_vUp);
			float aside = vector.Dot(state.m_vVelocity, state.m_vRight);
			alpha = Math.Atan2(-above, ahead);
			beta = Math.Asin(Math.Clamp(aside / speed, -1, 1));
		}
		float pressure = 0.5 * density * speed * speed;
		state.m_fSpeed = speed;
		state.m_fAlpha = alpha;
		state.m_fBeta = beta;
		state.m_fMach = speed / soundSpeed;
		state.m_fIndicated = speed * Math.Sqrt(density / ISA_FC_Math.SEA_DENSITY);

		m_vForce = vector.Zero;
		m_fMomentPitch = 0;
		m_fMomentYaw = 0;
		m_fMomentRoll = 0;

		StepAir(state, environment, pressure, alpha, beta);

		state.m_fThrust = m_Engine.Step(state, m_Data.m_Engine, inputs.m_fThrottle, density, state.m_fMach, dt);
		if (state.m_Twin)
			state.m_Twin.Cabin(state, environment.m_fSeaLevel, dt);
		ISA_FC_EngineData engine = m_Data.m_Engine;
		if (engine.m_fReverseThrust > 0 && state.m_bOnGround && inputs.m_bAirbrake && speed > 15
			&& state.m_eEngine == ISA_FC_EEngineState.RUNNING)
			state.m_fThrust = -engine.m_fReverseThrust * engine.m_fThrustMilitary * engine.m_iCount;
		m_vForce = m_vForce + state.m_vForward * state.m_fThrust;
		// In local coordinates, the port engine pushes the nose to the right.
		if (state.m_Twin && state.m_fThrust > 0)
			m_fMomentYaw += (state.m_Twin.m_Left.m_fThrust - state.m_Twin.m_Right.m_fThrust) * m_fEngineOffset;

		StepGear(state, inputs, environment, mass, dt);
		if (state.m_bOnGround)
			state.m_fAirTime = 0;
		else
			state.m_fAirTime += dt;
		StepStructure(state, environment, mass, dt);

		// load factor: everything but gravity, along the top of the aircraft
		state.m_fLoad = vector.Dot(m_vForce, state.m_vUp) / (mass * ISA_FC_Math.GRAVITY);
		if (m_Data.m_Control.m_fBreakingG > 0 && !state.m_bOnGround && Math.AbsFloat(state.m_fLoad) > m_Data.m_Control.m_fBreakingG)
			Crash(state, string.Format("the load factor broke her (%1 g)", state.m_fLoad));

		// rotation: what the controls and the airflow do, then what the ground does
		float pitchAccel, yawAccel, rollAccel;
		StepControls(state, inputs, mass, pressure, alpha, beta, pitchAccel, yawAccel, rollAccel);
		pitchAccel += m_fMomentPitch / Math.Max(1, m_Data.m_Mass.m_fInertiaPitch);
		yawAccel += m_fMomentYaw / Math.Max(1, m_Data.m_Mass.m_fInertiaYaw);
		rollAccel += m_fMomentRoll / Math.Max(1, m_Data.m_Mass.m_fInertiaRoll);

		vector acceleration = m_vForce * (1 / mass);
		acceleration[1] = acceleration[1] - ISA_FC_Math.GRAVITY;
		state.m_vVelocity = state.m_vVelocity + acceleration * dt;
		state.m_vPosition = state.m_vPosition + state.m_vVelocity * dt;

		state.m_fPitchRate = Math.Clamp(state.m_fPitchRate + pitchAccel * dt, -8, 8);
		state.m_fYawRate = Math.Clamp(state.m_fYawRate + yawAccel * dt, -8, 8);
		state.m_fRollRate = Math.Clamp(state.m_fRollRate + rollAccel * dt, -8, 8);
		state.Rotate(dt);

		// grip that works by sliding speed alone would let a braked aircraft creep: standing, it is held
		if (state.m_bOnGround && inputs.m_bParkingBrake && !state.m_bCrashed && state.m_vVelocity.Length() < 0.3
			&& state.m_fThrust < m_Data.m_Gear.m_fBrakeFriction * mass * ISA_FC_Math.GRAVITY * 0.5)
		{
			state.m_vVelocity[0] = 0;
			state.m_vVelocity[2] = 0;
			state.m_fYawRate = 0;
		}

		// into the sea
		if (!state.m_bCrashed && environment.m_bOverSea && state.m_vPosition[1] < environment.m_fSeaLevel + 0.3)
			Crash(state, "into the sea");
	}

	//------------------------------------------------------------------------------------------------
	//! She is lost. The log says why and how she was flying, once
	protected void Crash(ISA_FC_State state, string why)
	{
		if (state.m_bCrashed)
			return;
		state.m_bCrashed = true;
		float pitch = Math.Asin(Math.Clamp(state.m_vForward[1], -1, 1)) * Math.RAD2DEG;
		PrintFormat("[ISA_FC] crashed: %1. %2 kt, climbing %3 m/s, nose %4 deg, on the wheels %5, gear %6, %7 g", why,
			state.m_vVelocity.Length() * 1.94384, state.m_vVelocity[1], pitch, state.m_bOnGround, state.m_fGear, state.m_fLoad);
	}

	//------------------------------------------------------------------------------------------------
	//! Gear, flaps and airbrake move
	protected void StepSystems(ISA_FC_State state, ISA_FC_Inputs inputs, float dt)
	{
		if (state.m_bCrashed)
			return;

		// the legs do not fold under a standing aircraft
		float gear = state.m_fGear;
		if (inputs.m_bGearDown || !m_Data.m_Gear.m_bRetractable)
			gear = 1;
		else if (!state.m_bOnGround)
			gear = 0;
		state.m_fGear = ISA_FC_Math.Approach(state.m_fGear, gear, dt / Math.Max(0.1, m_Data.m_Gear.m_fRetractTime));

		// the hook falls on its own, hydraulics or not. Up it only goes standing still, where a ground crew would stow it
		float hook = state.m_fHook;
		if (inputs.m_bHook)
			hook = 1;
		else if (state.m_bOnGround && state.m_vVelocity.LengthSq() < 1)
			hook = 0;
		state.m_fHook = ISA_FC_Math.Approach(state.m_fHook, hook, dt * 1.25);

		// the refuelling probe goes out and back in as ordered, on the ground or in the air, in 4 s
		float probe = 0;
		if (inputs.m_bProbe)
			probe = 1;
		state.m_fProbe = ISA_FC_Math.Approach(state.m_fProbe, probe, dt * 0.25);

		// the canopy opens on the ground below taxiing speed; moving faster or in the air it shuts. Open or shut in 5 s
		float canopy = 0;
		if (inputs.m_bCanopy && state.m_bOnGround && !state.m_bCrashed && state.m_vVelocity.LengthSq() < 15 * 15)
			canopy = 1;
		state.m_fCanopy = ISA_FC_Math.Approach(state.m_fCanopy, canopy, dt * 0.2);

		// without hydraulic pressure the surfaces stay where they were left
		if (state.Hydraulics())
		{
			float flaps = Math.ClampInt(inputs.m_iFlaps, 0, 2) * 0.5;
			flaps = Math.Max(flaps, AutoFlaps(state));
			state.m_fFlaps = ISA_FC_Math.Approach(state.m_fFlaps, flaps, dt * 0.35);
			float brake = 0;
			if (inputs.m_bAirbrake)
				brake = 1;
			state.m_fAirbrake = ISA_FC_Math.Approach(state.m_fAirbrake, brake, dt * 1.2);
		}

		ISA_FC_AeroData aero = m_Data.m_Aero;
		float sweep = 0;
		if (aero.m_bVariableSweep)
			sweep = ISA_FC_Math.Share(state.m_fMach, aero.m_fSweepStartMach, aero.m_fSweepEndMach);
		state.m_fSweep = ISA_FC_Math.Approach(state.m_fSweep, sweep, aero.m_fSweepRate * dt);
	}

	//------------------------------------------------------------------------------------------------
	protected void StepAir(ISA_FC_State state, ISA_FC_Environment environment, float pressure, float alpha, float beta)
	{
		if (state.m_fSpeed < 2)
			return;

		ISA_FC_AeroData aero = m_Data.m_Aero;
		float mach = state.m_fMach;

		float swept = Math.Lerp(1, aero.m_fSweptLift, state.m_fSweep);
		float flapLift = aero.m_fFlapLift * state.m_fFlaps * swept;
		float slope = aero.m_fLiftSlope * swept * Math.Lerp(1, aero.m_fSupersonicLiftFactor, ISA_FC_Math.Share(mach, 1, 1.8));
		float lift = aero.m_fLiftZero + slope * alpha + flapLift;
		lift = Math.Clamp(lift, -aero.m_fLiftMaxNegative, aero.m_fLiftMax + flapLift);
		// past the stall the wing is no more than a plate in the wind
		float past = ISA_FC_Math.Share(Math.AbsFloat(alpha) * Math.RAD2DEG, aero.m_fStallAngle, aero.m_fStallAngle + aero.m_fStallWidth);
		if (past > 0)
			lift = Math.Lerp(lift, aero.m_fFlatPlate * Math.Sin(2 * alpha), past);

		// flying backwards the wing gives little
		if (Math.AbsFloat(alpha) > 90 * Math.DEG2RAD)
			lift = lift * 0.3;

		float height = state.m_vPosition[1] - environment.m_fGroundHeight;
		if (height < aero.m_fWingSpan && height > 0)
			lift = lift * (1 + aero.m_fGroundEffect * (1 - height / Math.Max(1, aero.m_fWingSpan)));

		if (state.m_bOnGround)
			lift = lift * (1 - aero.m_fSpoilerLiftLoss * state.m_fAirbrake);

		float wave = 0;
		if (mach > aero.m_fWaveDragStart)
		{
			wave = aero.m_fWaveDrag * ISA_FC_Math.Share(mach, aero.m_fWaveDragStart, aero.m_fWaveDragPeak);
			if (mach > aero.m_fWaveDragPeak)
				wave = aero.m_fWaveDrag * Math.Lerp(1, aero.m_fWaveDragSupersonic, ISA_FC_Math.Share(mach, aero.m_fWaveDragPeak, aero.m_fWaveDragPeak + 0.8));
		}

		float side = Math.Sin(alpha);
		float aslant = Math.Sin(beta);
		wave = wave * Math.Lerp(1, aero.m_fSweptWaveDrag, state.m_fSweep);
		float induced = aero.m_fInducedDrag * Math.Lerp(1, aero.m_fSweptInducedDrag, state.m_fSweep);
		// about half the drag at zero lift is skin friction, which grows in thin air
		float parasite = (aero.m_fDragZero + aero.m_fDragStores + state.m_fStoresDrag) * (0.5 + 0.5 * m_fFriction);
		float drag = parasite + induced * lift * lift + wave
			+ aero.m_fDragSeparated * (past * side * side + aslant * aslant)
			+ aero.m_fDragGear * state.m_fGear + aero.m_fDragAirbrake * state.m_fAirbrake + aero.m_fFlapDrag * state.m_fFlaps;

		vector along = state.m_vVelocity * (1 / state.m_fSpeed);
		float force = pressure * aero.m_fWingArea;
		m_vForce = m_vForce - along * (force * drag);

		vector liftWay = ISA_FC_Math.Cross(along, state.m_vRight);
		if (liftWay.LengthSq() > 0.01)
		{
			liftWay.Normalize();
			m_vForce = m_vForce + liftWay * (force * lift);
		}
		m_vForce = m_vForce - state.m_vRight * (force * aero.m_fSideForce * Math.Clamp(beta, -0.5, 0.5));
	}

	//------------------------------------------------------------------------------------------------
	protected void StepControls(ISA_FC_State state, ISA_FC_Inputs inputs, float mass, float pressure, float alpha, float beta,
		out float pitchAccel, out float yawAccel, out float rollAccel)
	{
		ISA_FC_ControlData control = m_Data.m_Control;
		float ratio = pressure / Math.Max(1, control.m_fFullControlPressure);
		float authority = Math.Clamp(ratio, 0, 1);
		if (state.m_bCrashed || !state.Hydraulics())
			authority = 0;
		float stability = Math.Min(ratio, 2);

		float pitch = Math.Clamp(inputs.m_fPitch, -1, 1);
		float roll = Math.Clamp(inputs.m_fRoll, -1, 1);
		float yaw = Math.Clamp(inputs.m_fYaw, -1, 1);

		float speed = Math.Max(state.m_fSpeed, 40);
		float alphaDeg = alpha * Math.RAD2DEG;
		float stallPast = ISA_FC_Math.Share(Math.AbsFloat(alphaDeg), m_Data.m_Aero.m_fStallAngle, m_Data.m_Aero.m_fStallAngle + m_Data.m_Aero.m_fStallWidth);
		if (state.m_bOnGround || state.m_fSpeed < 20)
			stallPast = 0;

		float fast = Math.Lerp(1, control.m_fSupersonicControl, ISA_FC_Math.Share(state.m_fMach, 1, 1.5));
		float pitchAccelMax = control.m_fMaxPitchAccel * Math.DEG2RAD * fast;
		float pitchRateMax = control.m_fMaxPitchRate * Math.DEG2RAD;
		// category III, wheels up: the limiter holds the angle of attack lower and the roll slower
		bool heavy = control.m_bFlyByWire && inputs.m_bCat3 && state.m_fGear < 0.5;
		float aoaMost = control.m_fMaxAoa;
		if (heavy)
			aoaMost = Math.Min(aoaMost, control.m_fCat3Aoa);

		// what deflected nozzles can turn her by, whatever the air does
		ISA_FC_EngineData engine = m_Data.m_Engine;
		float vectored = 0;
		if (engine.m_fVectorAngle > 0 && !state.m_bCrashed)
			vectored = Math.Max(0, state.m_fThrust) * Math.Sin(engine.m_fVectorAngle * Math.DEG2RAD) * engine.m_fVectorArm;
		float pitchVector = vectored / Math.Max(1, m_Data.m_Mass.m_fInertiaPitch);
		float yawVector = 0;
		if (engine.m_bVectorYaw)
			yawVector = vectored / Math.Max(1, m_Data.m_Mass.m_fInertiaYaw);

		// pitch
		if (state.m_bOnGround)
		{
			// rotating on the wheels the tail has to overcome the weight ahead of the main legs: it does from about
			// 130 kt, and comes up gently
			float lifting = Math.Clamp(authority * 1.7, 0, 1);
			// the stick asks for a rate of rotation; the attitude is not limited (user, 2026-12-12)
			float want = pitch * 0.16;
			float turn = Math.Clamp((want - state.m_fPitchRate) / 0.08, -pitchAccelMax, pitchAccelMax);
			pitchAccel = turn * lifting + pitch * pitchVector;
			// the tailplane carries the nose-down weight as far as the stick asks, or she would rotate at a crawl.
			// On the main wheels alone, the nose held up after the touchdown (aerodynamic braking), it carries all of it
			// with the stick let go: the attitude stays until the speed is too low for the tail to hold it, or the stick
			// is pushed
			float carry = Math.Max(pitch, 0);
			if (pitch >= 0 && NoseOff())
				carry = 1;
			if (m_fMomentPitch < 0)
				pitchAccel -= m_fMomentPitch / Math.Max(1, m_Data.m_Mass.m_fInertiaPitch) * lifting * carry;
		}
		else
		{
			float order;
			if (control.m_bFlyByWire)
			{
				float level = state.m_vUp[1];
				float load;
				if (pitch >= 0)
					load = level + pitch * (control.m_fMaxG - level);
				else
					load = level + pitch * (level - control.m_fMinG);
				// the faster the angle of attack grows past its schedule, the less load the stick can have
				if (control.m_fAoaGStart > 0 && alphaDeg > control.m_fAoaGStart)
				{
					float most;
					if (alphaDeg < control.m_fAoaGKnee)
						most = Math.Lerp(control.m_fMaxG, control.m_fKneeG, ISA_FC_Math.Share(alphaDeg, control.m_fAoaGStart, control.m_fAoaGKnee));
					else
						most = Math.Lerp(control.m_fKneeG, 1, ISA_FC_Math.Share(alphaDeg, control.m_fAoaGKnee, control.m_fMaxAoa));
					load = Math.Min(load, Math.Max(most, level));
				}
				order = ISA_FC_Math.GRAVITY * ((load - level) + control.m_fGFeedback * (load - state.m_fLoad)) / speed;
				order = Math.Min(order, (aoaMost - alphaDeg) * Math.DEG2RAD * control.m_fAoaLimiterGain);
				order = Math.Max(order, (control.m_fMinAoa - alphaDeg) * Math.DEG2RAD * control.m_fAoaLimiterGain);
			}
			else
			{
				float trim = control.m_fTrimAoa * Math.DEG2RAD;
				if (control.m_bAutoTrim)
				{
					// the angle where the wing carries the weight as she is banked and pitched
					ISA_FC_AeroData aero = m_Data.m_Aero;
					float needed = mass * ISA_FC_Math.GRAVITY * state.m_vUp[1] / Math.Max(1, pressure * aero.m_fWingArea);
					float swept = Math.Lerp(1, aero.m_fSweptLift, state.m_fSweep);
					trim = (needed - aero.m_fLiftZero - aero.m_fFlapLift * state.m_fFlaps * swept) / Math.Max(0.5, aero.m_fLiftSlope * swept);
					trim = Math.Clamp(trim, -5 * Math.DEG2RAD, (aero.m_fStallAngle - 6) * Math.DEG2RAD);
				}
				order = pitch * pitchRateMax + (trim - alpha) * control.m_fPitchStability;
			}
			order = Math.Clamp(order, -pitchRateMax, pitchRateMax);
			// wheels down, the flight control computer is gentle and holds the angle of attack lower
			if (control.m_bFlyByWire && state.m_fGear > 0.5)
			{
				// the landing gains: the stick orders a pitch rate, and above 13 degrees the nose wants to come down
				if (control.m_bLandingGains)
					order = pitch * 0.2 - Math.Max(0, alphaDeg - control.m_fGearAoaKnee) * Math.DEG2RAD * 1.2;
				order = Math.Min(order, Math.Min(0.2, (control.m_fGearAoa - alphaDeg) * Math.DEG2RAD * control.m_fAoaLimiterGain));
			}
			float reach = pitchAccelMax * authority + pitchVector;
			pitchAccel = Math.Clamp((order - state.m_fPitchRate) / Math.Max(0.05, control.m_fPitchTime), -reach, reach)
				- state.m_fPitchRate * (1 - authority) * 0.3;
			// slow, or past the stall, the nose swings into the airflow by itself
			if (state.m_fSpeed > 2)
				pitchAccel -= Math.Clamp(alpha, -1.5, 1.5) * control.m_fPitchStability * stability * Math.Max(stallPast, 1 - authority);
			pitchAccel -= ISA_FC_Math.Sign(alpha) * control.m_fStallPitchDown * stallPast;
		}

		if (!state.m_bOnGround && control.m_bFlyByWire)
			state.m_fSurfacePitch = Math.Clamp(pitchAccel / Math.Max(0.1, pitchAccelMax * 0.35)
				+ state.m_fPitchRate / Math.Max(0.1, pitchRateMax) * 0.8, -1, 1);
		else
			state.m_fSurfacePitch = pitch;

		// roll
		float rollRateMax = control.m_fMaxRollRate * Math.DEG2RAD;
		if (heavy)
			rollRateMax *= control.m_fCat3Roll;
		if (state.m_fGear > 0.5)
			rollRateMax *= control.m_fGearRoll;
		float rollAccelMax = control.m_fMaxRollAccel * Math.DEG2RAD * fast;
		float rollOrder = roll * rollRateMax * Math.Lerp(1, control.m_fHighAoaRoll, ISA_FC_Math.Share(Math.AbsFloat(alphaDeg), 12, 28));
		// with the nose high above the flight path, a fast roll would ask more of the rudder than it has
		if (control.m_bRollOnPath && !state.m_bOnGround && alphaDeg > 5)
		{
			float limit = 0.55 / Math.Tan(Math.Min(alpha, 1.2));
			rollOrder = Math.Clamp(rollOrder, -limit, limit);
		}
		rollAccel = Math.Clamp((rollOrder - state.m_fRollRate) / Math.Max(0.05, control.m_fRollTime), -rollAccelMax, rollAccelMax) * authority
			- state.m_fRollRate * (1 - authority) * 0.2;
		rollAccel += ISA_FC_Math.Sign(beta) * control.m_fStallRollDrop * stallPast;
		if (!state.m_bOnGround && control.m_bFlyByWire)
			state.m_fSurfaceRoll = Math.Clamp((rollOrder - state.m_fRollRate) / Math.Max(0.1, rollRateMax) * 1.5
				+ rollOrder / Math.Max(0.1, rollRateMax) * 0.6, -1, 1);
		else
			state.m_fSurfaceRoll = roll;
		state.m_fSurfaceYaw = yaw;
		state.m_bSurfaces = true;

		// yaw
		float yawRateMax = control.m_fMaxYawRate * Math.DEG2RAD;
		float yawAccelMax = control.m_fMaxYawAccel * Math.DEG2RAD;
		if (state.m_bOnGround)
		{
			// the wheels steer; the rudder only helps
			yawAccel = (yaw * yawAccelMax - state.m_fYawRate / Math.Max(0.05, control.m_fYawTime)) * authority * 0.5;
		}
		else
		{
			// the rate of a coordinated turn at this bank, and what the pedals add
			float pedal = yaw;
			if (control.m_fRudderFadeStart > 0)
				pedal *= 1 - ISA_FC_Math.Share(Math.AbsFloat(alphaDeg), control.m_fRudderFadeStart, control.m_fRudderFadeEnd);
			float yawOrder = pedal * yawRateMax - state.m_vRight[1] * ISA_FC_Math.GRAVITY / speed;
			float incidence = Math.Clamp(alpha, -0.3, 0.5);
			if (control.m_bRollOnPath)
				yawOrder += state.m_fRollRate * Math.Sin(incidence) / Math.Cos(incidence);
			if (control.m_bFlyByWire)
				state.m_fSurfaceYaw = Math.Clamp(pedal + (yawOrder - state.m_fYawRate) * 1.5 + rollOrder * incidence * 0.4, -1, 1);
			float yawReach = yawAccelMax * authority + yawVector;
			yawAccel = Math.Clamp((yawOrder - state.m_fYawRate) / Math.Max(0.05, control.m_fYawTime), -yawReach, yawReach)
				- state.m_fYawRate * (1 - authority) * 0.2;
		}
		if (state.m_fSpeed > 5)
			yawAccel += Math.Clamp(beta, -1, 1) * control.m_fYawStability * stability;
	}

	//------------------------------------------------------------------------------------------------
	//! How heavy a point of the aircraft feels when pushed along a direction [kg]
	protected float EffectiveMass(ISA_FC_State state, vector offset, vector way, float mass)
	{
		float x = vector.Dot(way, state.m_vRight);
		float y = vector.Dot(way, state.m_vUp);
		float z = vector.Dot(way, state.m_vForward);
		float pitch = y * offset[2] - z * offset[1];
		float yaw = x * offset[2] - z * offset[0];
		float roll = x * offset[1] - y * offset[0];
		float inverse = 1 / mass
			+ pitch * pitch / Math.Max(1, m_Data.m_Mass.m_fInertiaPitch)
			+ yaw * yaw / Math.Max(1, m_Data.m_Mass.m_fInertiaYaw)
			+ roll * roll / Math.Max(1, m_Data.m_Mass.m_fInertiaRoll);
		return 1 / inverse;
	}

	//! A force of the world at a point of the aircraft
	protected void ApplyAt(ISA_FC_State state, vector offset, vector force)
	{
		m_vForce = m_vForce + force;
		float x = vector.Dot(force, state.m_vRight);
		float y = vector.Dot(force, state.m_vUp);
		float z = vector.Dot(force, state.m_vForward);
		m_fMomentPitch += y * offset[2] - z * offset[1];
		m_fMomentYaw += x * offset[2] - z * offset[0];
		m_fMomentRoll += x * offset[1] - y * offset[0];
	}

	//------------------------------------------------------------------------------------------------
	//! Share of the weight a wheel carries when standing: by its distance fore and aft of the centre of gravity
	protected float LoadShare(int wheel)
	{
		float front = 0;
		float behind = 0;
		int fronts = 0;
		int behinds = 0;
		int count = m_Data.m_Gear.m_aWheels.Count();
		for (int i = 0; i < count; i++)
		{
			float z = WheelOffset(i)[2];
			if (z >= 0)
			{
				front += z;
				fronts++;
			}
			else
			{
				behind -= z;
				behinds++;
			}
		}
		if (fronts == 0 || behinds == 0)
			return 1.0 / count;
		front = front / fronts;
		behind = behind / behinds;
		float length = Math.Max(0.1, front + behind);
		if (WheelOffset(wheel)[2] >= 0)
			return behind / length / fronts;
		return front / length / behinds;
	}

	//------------------------------------------------------------------------------------------------
	protected float AutoFlaps(ISA_FC_State state)
	{
		ISA_FC_AeroData aero = m_Data.m_Aero;
		if (!aero.m_bAutoFlaps || state.m_eEngine != ISA_FC_EEngineState.RUNNING)
			return 0;
		float knots = state.m_fIndicated * 1.944;
		if (state.m_fGear > 0.5)
			return 1 - ISA_FC_Math.Share(knots, aero.m_fAutoFlapGearFull, aero.m_fAutoFlapGearNone);
		if (state.m_bOnGround)
			return 0;
		return 1 - ISA_FC_Math.Share(knots, aero.m_fAutoFlapCleanFull, aero.m_fAutoFlapCleanNone);
	}

	//------------------------------------------------------------------------------------------------
	//! The foremost wheel is off the ground while another is on it
	protected bool NoseOff()
	{
		int count = m_Data.m_Gear.m_aWheels.Count();
		if (count < 2 || m_aTouching.Count() < count)
			return false;
		int nose = 0;
		for (int w = 1; w < count; w++)
		{
			if (WheelOffset(w)[2] > WheelOffset(nose)[2])
				nose = w;
		}
		return !m_aTouching[nose];
	}

	//------------------------------------------------------------------------------------------------
	protected void StepGear(ISA_FC_State state, ISA_FC_Inputs inputs, ISA_FC_Environment environment, float mass, float dt)
	{
		ISA_FC_GearData gear = m_Data.m_Gear;
		state.m_bOnGround = false;
		int count = gear.m_aWheels.Count();
		if (state.m_fGear < 0.95 || count == 0 || environment.m_aWheels.Count() < count)
			return;

		float wheelbase = gear.Wheelbase();

		float steered = 0;
		bool holding = false;

		for (int i = 0; i < count; i++)
		{
			ISA_FC_Contact contact = environment.m_aWheels[i];
			vector offset = WheelOffset(i);
			vector place = state.m_vPosition + state.Turned(offset);
			float depth = 0;
			if (contact.m_bValid)
				depth = contact.HeightAt(place) - place[1];
			if (depth <= 0)
			{
				m_aTouching[i] = false;
				continue;
			}
			state.m_bOnGround = true;

			vector velocity = state.PointVelocity(offset);
			vector normal = contact.m_vNormal;
			float sink = -vector.Dot(velocity, normal);
			if (!m_aTouching[i] && sink > gear.m_fMaxSinkRate)
				Crash(state, string.Format("wheel %1 touched down at %2 m/s, more than m_fMaxSinkRate", i, sink));
			m_aTouching[i] = true;

			float share = LoadShare(i);
			float stiffness = share * mass * ISA_FC_Math.GRAVITY / Math.Max(0.02, gear.m_fStaticCompression);
			float heavy = EffectiveMass(state, offset, normal, mass) / count;
			// never so stiff that one step would throw the aircraft back faster than it came
			float damper = Math.Min(2 * gear.m_fDamping * Math.Sqrt(stiffness * share * mass), 0.5 * heavy / dt);
			float load = stiffness * Math.Min(depth, gear.m_fTravel) + damper * sink;
			// the gas in the strut stiffens as it is squeezed: held on the brakes at full power, the thrust throws
			// several times its standing load on the nose leg, which must not give all the way for that
			float knee = gear.m_fStaticCompression * 1.25;
			if (depth > knee)
				load += stiffness * 4 * (Math.Min(depth, gear.m_fTravel) - knee);
			if (depth > gear.m_fTravel)
				load += stiffness * 6 * (depth - gear.m_fTravel);
			if (load <= 0)
				continue;
			load = Math.Min(load, mass * ISA_FC_Math.GRAVITY * 8);

			vector ahead = state.m_vForward - normal * vector.Dot(state.m_vForward, normal);
			if (ahead.LengthSq() < 0.01)
			{
				ApplyAt(state, offset, normal * load);
				continue;
			}
			ahead.Normalize();
			vector aside = ISA_FC_Math.Cross(normal, ahead);

			ISA_FC_Wheel wheel = gear.m_aWheels[i];
			if (wheel.m_fSteer != 0 && !state.m_bCrashed)
			{
				float most = gear.SteeringLimit(wheel.m_fSteer, state.m_fSpeed, wheelbase);
				float angle = Math.Clamp(inputs.m_fYaw, -1, 1) * most;
				vector turned = ahead * Math.Cos(angle) + aside * Math.Sin(angle);
				aside = aside * Math.Cos(angle) - ahead * Math.Sin(angle);
				ahead = turned;
				// the yaw rate of rolling without slip at this angle
				holding = true;
				steered = vector.Dot(velocity, state.m_vForward) * Math.Sin(angle) / Math.Cos(angle) / Math.Max(1, wheelbase);
				if (offset[2] < 0)
					steered = -steered;
			}

			float brake = 0;
			if (wheel.m_bBrake)
			{
				brake = inputs.Pedal(wheel.m_vPosition[0]);
				if (inputs.m_bParkingBrake)
					brake = 1;
			}

			float slip = vector.Dot(velocity, aside);
			float roll = vector.Dot(velocity, ahead);
			float sideGrip = Math.Min(gear.m_fGripStiffness * load, 0.4 * EffectiveMass(state, offset, aside, mass) / count / dt);
			float rollGrip = Math.Min(gear.m_fGripStiffness * load * 4, 0.4 * EffectiveMass(state, offset, ahead, mass) / count / dt);
			float sideLimit = gear.m_fSideFriction * load;
			float rollLimit = (gear.m_fRollingFriction + gear.m_fBrakeFriction * brake) * load;
			if (state.m_bCrashed)
				rollLimit = gear.m_fSideFriction * load;

			ApplyAt(state, offset, normal * load + ahead * Math.Clamp(-roll * rollGrip, -rollLimit, rollLimit));
			// the side grip acts nearer the height of the centre of gravity, so that she does not tip over in a turn
			vector raised = offset;
			raised[1] = offset[1] * (1 - Math.Clamp(gear.m_fTipResistance, 0, 1));
			ApplyAt(state, raised, aside * Math.Clamp(-slip * sideGrip, -sideLimit, sideLimit));
		}

		if (holding && state.m_fSpeed > 0.5)
			m_fMomentYaw += (steered - state.m_fYawRate) * gear.m_fYawHold * m_Data.m_Mass.m_fInertiaYaw;
	}

	//------------------------------------------------------------------------------------------------
	//! The airframe against the ground: gently it slides, hard it breaks
	protected void StepStructure(ISA_FC_State state, ISA_FC_Environment environment, float mass, float dt)
	{
		ISA_FC_StructureData structure = m_Data.m_Structure;
		int count = structure.m_aPoints.Count();
		if (count == 0 || environment.m_aPoints.Count() < count)
			return;

		// gear down, a point that touches scrapes along (the tail of a nose-high take off or flare): only a blow breaks
		// her then. Not "on the wheels": as the tail touches, it lifts the main wheels off. Gear up, a fast slide does too
		bool gearDown = state.m_fGear > 0.95;
		float impact = structure.m_fCrashImpactSpeed;
		if (gearDown)
			impact = impact * 2;

		for (int i = 0; i < count; i++)
		{
			ISA_FC_Contact contact = environment.m_aPoints[i];
			if (!contact.m_bValid)
				continue;
			vector offset = PointOffset(i);
			vector place = state.m_vPosition + state.Turned(offset);
			float depth = contact.HeightAt(place) - place[1];
			if (depth <= 0)
				continue;

			vector velocity = state.PointVelocity(offset);
			vector normal = contact.m_vNormal;
			float sink = -vector.Dot(velocity, normal);
			vector sliding = velocity + normal * sink;
			float slide = sliding.Length();
			if (sink > impact || !gearDown && slide > structure.m_fCrashSlideSpeed)
				Crash(state, string.Format("point %1 of the airframe %2 hit the ground: %3 m/s into it, sliding %4 m/s", i,
					structure.m_aPoints[i].m_vPosition, sink, slide));

			float heavy = EffectiveMass(state, offset, normal, mass) / count;
			float load = heavy * (300 * Math.Min(depth, 0.5) + 25 * sink);
			if (load <= 0)
				continue;
			vector force = normal * load;
			if (slide > 0.01)
			{
				float grip = Math.Min(structure.m_fSlideFriction * load, slide * 0.4 * mass / count / dt);
				force = force - sliding * (grip / slide);
			}
			ApplyAt(state, offset, force);
		}
	}
}

//! An engine turns the throttle into thrust and burns fuel. A piston engine will be another class of this kind
class ISA_FC_Engine
{
	//! One step of all engines of the aircraft. Returns the thrust along the nose [N]
	float Step(ISA_FC_State state, ISA_FC_EngineData data, float throttle, float density, float mach, float dt);

	//------------------------------------------------------------------------------------------------
	static ISA_FC_Engine Create(ISA_FC_EEngineType type)
	{
		return new ISA_FC_JetEngine();
	}

	//------------------------------------------------------------------------------------------------
	//! Start and shut down. Starting is aborted by switching again
	//! How far the nozzle stands open, 0 shut .. 1 wide: wide at idle and with the engine off, drawn in at full
	//! dry power, opened again by the afterburner. What the NOZ POS gauge reads and the petals show
	static float Nozzle(ISA_FC_State state, float idle)
	{
		if (state.m_fNozzlePosition >= 0)
			return state.m_fNozzlePosition;
		return NozzleTarget(state, idle);
	}

	protected static float NozzleTarget(ISA_FC_State state, float idle)
	{
		// in the afterburner it opens with the stage, wide at the fullest; dry, wide open (100 %, not a 94) near
		// idle, shutting to MIL
		if (state.m_fAfterburner > 0.02)
			return 0.2 + 0.8 * Math.Clamp(state.m_fAfterburner, 0, 1);
		float power = Math.Clamp((state.m_fRpm - idle) / Math.Max(0.05, 1 - idle), 0, 1);
		return Math.Min(1, 1.1 - 1.02 * power);
	}

	static void Toggle(ISA_FC_State state)
	{
		if (state.m_eEngine == ISA_FC_EEngineState.OFF)
		{
			if (state.m_bCrashed || state.m_fFuel <= 0)
				return;
			state.m_eEngine = ISA_FC_EEngineState.STARTING;
			state.m_fStartTimer = 0;
			return;
		}
		state.m_eEngine = ISA_FC_EEngineState.OFF;
		state.m_bThrottleIdle = false;
		state.m_fStartTimer = 0;
		state.m_fThrust = 0;
		state.m_fAfterburner = 0;
	}

	//! Where the lever stands, 0 idle .. 1 full: behind idle while it is at CUTOFF
	static float Lever(ISA_FC_State state, float throttle)
	{
		if (state.m_bDetent && state.m_eEngine != ISA_FC_EEngineState.RUNNING && !state.m_bThrottleIdle)
			return -0.15;
		return throttle;
	}
}

class ISA_FC_JetEngine : ISA_FC_Engine
{
	protected static const float TROPOPAUSE_DENSITY = 0.3639; // [kg/m3] at 11 km
	//------------------------------------------------------------------------------------------------
	override float Step(ISA_FC_State state, ISA_FC_EngineData data, float throttle, float density, float mach, float dt)
	{
		if (state.m_Twin)
			return state.m_Twin.Step(this, state, data, throttle, density, mach, dt);
		return Run(state, data, throttle, density, mach, dt, data.m_iCount);
	}

	//! One set of identical engines using one throttle and one spool.
	float Run(ISA_FC_State state, ISA_FC_EngineData data, float throttle, float density, float mach, float dt, int count)
	{
		float previous = Nozzle(state, data.m_fIdleRpm);
		float thrust = RunCore(state, data, throttle, density, mach, dt, count);
		state.m_fNozzlePosition = ISA_FC_Math.Approach(previous, NozzleTarget(state, data.m_fIdleRpm), 0.8 * dt);
		return thrust;
	}

	protected float RunCore(ISA_FC_State state, ISA_FC_EngineData data, float throttle, float density, float mach, float dt, int count)
	{
		state.m_fFuelRate = 0;
		if (state.m_bCrashed || state.m_fFuel <= 0)
			state.m_eEngine = ISA_FC_EEngineState.OFF;

		if (state.m_eEngine == ISA_FC_EEngineState.OFF)
		{
			state.m_fStartTimer = 0;
			state.m_fThrust = 0;
			state.m_fRpm = ISA_FC_Math.Lag(state.m_fRpm, 0, data.m_fShutdownTime, dt);
			state.m_fAfterburner = 0;
			return 0;
		}

		if (state.m_eEngine == ISA_FC_EEngineState.STARTING)
		{
			state.m_fStartTimer += dt;
			float crank = state.m_fStartTimer - data.m_fJfsTime;
			if (crank > 0)
			{
				float share = Math.Clamp(crank / Math.Max(data.m_fStartTime - data.m_fJfsTime, 0.1), 0, 1);
				// no fuel until the throttle is at idle: the starter holds it turning at 20 %
				if (share > 0.35 && state.m_bDetent && !state.m_bThrottleIdle)
				{
					share = 0.35;
					state.m_fStartTimer = data.m_fJfsTime + share * (data.m_fStartTime - data.m_fJfsTime);
				}
				// the starter alone turns it slowly; alight it pulls itself up faster
				float turned = 0.2 * share / 0.35;
				if (share >= 0.35)
					turned = 0.2 + (data.m_fIdleRpm - 0.2) * (share - 0.35) / 0.65;
				state.m_fRpm = Math.Max(state.m_fRpm, turned);
			}
			if (state.m_fStartTimer >= data.m_fStartTime)
				state.m_eEngine = ISA_FC_EEngineState.RUNNING;
			return 0;
		}

		float detent = Math.Clamp(data.m_fAfterburnerDetent, 0.1, 1);
		// without an afterburner the whole way of the throttle is dry power
		if (data.m_fThrustAfterburner <= 0)
			detent = 1;
		float order = Math.Clamp(throttle / detent, 0, 1);
		float target = data.m_fIdleRpm + (1 - data.m_fIdleRpm) * order;
		float time = data.m_fSpoolUpTime;
		if (target < state.m_fRpm)
			time = data.m_fSpoolDownTime;
		state.m_fRpm = ISA_FC_Math.Lag(state.m_fRpm, target, time, dt);

		float burner = 0;
		if (detent < 1 && throttle > detent + 0.005 && state.m_fRpm > 0.95)
			burner = data.m_fAfterburnerLeast + (1 - data.m_fAfterburnerLeast) * ISA_FC_Math.Share(throttle, detent, 1);
		state.m_fAfterburner = ISA_FC_Math.Lag(state.m_fAfterburner, burner, data.m_fAfterburnerTime, dt);

		float power = ISA_FC_Math.Share(state.m_fRpm, data.m_fIdleRpm, 1);
		// thrust lapse with density; above the tropopause the air no longer cools and the lapse is linear
		float thin = Math.Pow(density / ISA_FC_Math.SEA_DENSITY, data.m_fDensityPower);
		if (density < TROPOPAUSE_DENSITY)
			thin = Math.Pow(TROPOPAUSE_DENSITY / ISA_FC_Math.SEA_DENSITY, data.m_fDensityPower) * density / TROPOPAUSE_DENSITY;
		float fade = 1 - ISA_FC_Math.Share(mach, data.m_fThrustMachLimit - 0.2, data.m_fThrustMachLimit);

		float military = data.m_fThrustMilitary * Math.Lerp(data.m_fIdleThrust, 1, power)
			* Math.Max(0, 1 + data.m_fRamMilitaryA * mach + data.m_fRamMilitaryB * mach * mach);
		float full = data.m_fThrustAfterburner
			* Math.Max(0, 1 + data.m_fRamAfterburnerA * mach + data.m_fRamAfterburnerB * mach * mach);
		float thrust = military;
		if (state.m_fAfterburner > 0.001)
			thrust = military + Math.Max(0, full - military) * state.m_fAfterburner;

		float flow = Math.Lerp(data.m_fFuelIdle, data.m_fFuelMilitary, power)
			+ (data.m_fFuelAfterburner - data.m_fFuelMilitary) * state.m_fAfterburner;
		// less air through the engine, less fuel burnt with it
		flow = flow * Math.Max(thin, 0.05);
		state.m_fFuelRate = flow * count * data.m_fFuelScale;
		state.m_fFuel = Math.Max(0, state.m_fFuel - state.m_fFuelRate * dt);

		return thrust * thin * fade * count;
	}
}

enum ISA_FC_EEngineState
{
	OFF,
	STARTING,
	RUNNING
}

//! What the pilot orders
class ISA_FC_Inputs
{
	float m_fPitch;        // -1..1, + nose up
	float m_fRoll;         // -1..1, + right wing down
	float m_fYaw;          // -1..1, + nose right
	float m_fThrottle;     // 0..1
	bool m_bGearDown = true;
	int m_iFlaps;          // 0 up, 1 half, 2 full
	bool m_bAirbrake;
	bool m_bHook;          // arresting hook switch at DN
	bool m_bCanopy;        // canopy ordered open
	bool m_bProbe;         // refuelling probe ordered out
	float m_fBrake;        // larger wheel demand, 0..1
	protected float m_fBrakeSplit;
	bool m_bParkingBrake = true;
	bool m_bCat3;          // stores configuration switch at CAT III
	int m_iLights;                       // which outside lamps burn, bits of ISA_FC_Lights

	void SetBrakes(float left, float right)
	{
		left = Math.Clamp(left, 0, 1);
		right = Math.Clamp(right, 0, 1);
		m_fBrake = Math.Max(left, right);
		m_fBrakeSplit = left - right;
	}

	// The parking latch holds both wheels without moving the pedal faces.
	float Pedal(float lateral)
	{
		float pressure = m_fBrake;
		if (lateral < 0) pressure += Math.Min(0, m_fBrakeSplit);
		if (lateral > 0) pressure -= Math.Max(0, m_fBrakeSplit);
		return Math.Clamp(pressure, 0, 1);
	}

	void Neutral()
	{
		m_fPitch = 0;
		m_fRoll = 0;
		m_fYaw = 0;
		SetBrakes(0, 0);
	}
}

//! Two non-negative words per flight update. Keep commanded controls separate from driven surfaces.
class ISA_FC_ControlPose
{
	protected static int Axis(float value)
	{
		return Math.Round(Math.Clamp(value, -1, 1) * 63) + 63;
	}

	protected static float SignedAxis(int value)
	{
		int step = (value & 127) - 63;
		return Math.Min(1, step / 63.0);
	}

	static int Controls(ISA_FC_Inputs input)
	{
		int left = Math.Round(input.Pedal(-1) * 31);
		int right = Math.Round(input.Pedal(1) * 31);
		return Axis(input.m_fPitch) | (Axis(input.m_fRoll) << 7) | (Axis(input.m_fYaw) << 14)
			| (left << 21) | (right << 26);
	}

	static int Surfaces(ISA_FC_State state)
	{
		int flaps = Math.Round(Math.Clamp(state.m_fFlaps, 0, 1) * 14);
		int brake = Math.Round(Math.Clamp(state.m_fAirbrake, 0, 1) * 15);
		int word = Axis(state.m_fSurfacePitch) | (Axis(state.m_fSurfaceRoll) << 7) | (Axis(state.m_fSurfaceYaw) << 14)
			| (flaps << 21) | (brake << 25);
		if (state.m_bSurfaces) word |= 1 << 29;
		if (state.m_bEpu) word |= 1 << 30;
		return word;
	}

	static void Restore(ISA_FC_Inputs input, ISA_FC_State state, int controls, int surfaces)
	{
		input.m_fPitch = SignedAxis(controls);
		input.m_fRoll = SignedAxis(controls >> 7);
		input.m_fYaw = SignedAxis(controls >> 14);
		int left = (controls >> 21) & 31;
		int right = (controls >> 26) & 31;
		input.SetBrakes(left / 31.0, right / 31.0);
		state.m_fSurfacePitch = SignedAxis(surfaces);
		state.m_fSurfaceRoll = SignedAxis(surfaces >> 7);
		state.m_fSurfaceYaw = SignedAxis(surfaces >> 14);
		int flaps = (surfaces >> 21) & 15;
		int brake = (surfaces >> 25) & 15;
		state.m_fFlaps = Math.Min(1, flaps / 14.0);
		state.m_fAirbrake = brake / 15.0;
		state.m_bSurfaces = (surfaces & (1 << 29)) != 0;
		state.m_bEpu = (surfaces & (1 << 30)) != 0;
	}
}

//! Instrument readings and actuator travel sampled in the same tick as the pilot's controls.
//! The first three words retain the previous controls-only layout.
class ISA_FC_FlightFrame
{
	static const int INSTRUMENT_WORDS = 7;
	static const int WORDS = 8;

	static bool Valid(array<int> frame)
	{
		return frame && (frame.Count() == WORDS || frame.Count() == INSTRUMENT_WORDS || frame.Count() == 3)
			&& frame[0] >= 0 && frame[1] >= 0 && frame[2] >= 0;
	}

	protected static int Pair(float low, float high)
	{
		int a = Math.Round(Math.Clamp(low, 0, 65535));
		int b = Math.Round(Math.Clamp(high, 0, 65535));
		return a | (b << 16);
	}

	protected static int Travel(float value)
	{
		return Math.Round(Math.Clamp(value, 0, 1) * 255);
	}

	// Zero denotes an engine that has not yet stepped or a legacy frame.
	protected static int Opening(float value)
	{
		if (value < 0) return 0;
		return 1 + Math.Round(Math.Clamp(value, 0, 1) * 65534);
	}

	static void Pack(array<int> frame, int flags, ISA_FC_Inputs input, ISA_FC_State state)
	{
		frame.Clear();
		frame.Insert(flags);
		frame.Insert(ISA_FC_ControlPose.Controls(input));
		frame.Insert(ISA_FC_ControlPose.Surfaces(state));
		frame.Insert(Pair(state.m_fSpeed * 50, state.m_fIndicated * 50));
		frame.Insert(Pair(state.m_fMach * 10000, state.m_fLoad * 1000 + 32768));
		frame.Insert(Pair(state.m_fAlpha * 10000 + 32768, state.m_fBeta * 10000 + 32768));
		frame.Insert(Travel(state.m_fHook) | (Travel(state.m_fCanopy) << 8)
			| (Travel(state.m_fProbe) << 16) | (Travel(state.m_fAfterburner) << 24));
		frame.Insert(Opening(state.EngineAt(-1).m_fNozzlePosition) | (Opening(state.EngineAt(1).m_fNozzlePosition) << 16));
	}

	// Enforce promotes bitwise expressions to floats inside float arithmetic.
	protected static int Low(int word)
	{
		return word & 65535;
	}

	protected static int High(int word)
	{
		return (word >> 16) & 65535;
	}

	protected static float Fraction(int word)
	{
		int value = word & 255;
		return value / 255.0;
	}

	protected static float DecodeOpening(int code)
	{
		if (!code) return -1;
		return (code - 1) / 65534.0;
	}

	static void RestoreNozzles(ISA_FC_State state, int word)
	{
		float left = DecodeOpening(Low(word));
		float right = DecodeOpening(High(word));
		state.m_fNozzlePosition = Math.Max(left, right);
		if (!state.m_Twin) return;
		state.m_Twin.m_Left.m_fNozzlePosition = left;
		state.m_Twin.m_Right.m_fNozzlePosition = right;
	}

	static bool Restore(array<int> frame, ISA_FC_Inputs input, ISA_FC_State state)
	{
		if (frame && frame.Count() == 1) RestoreNozzles(state, 0);
		if (!Valid(frame)) return false;
		ISA_FC_ControlPose.Restore(input, state, frame[1], frame[2]);
		int openings;
		if (frame.Count() == WORDS) openings = frame[7];
		RestoreNozzles(state, openings);
		if (frame.Count() < INSTRUMENT_WORDS) return false;
		state.m_fSpeed = Low(frame[3]) / 50.0;
		state.m_fIndicated = High(frame[3]) / 50.0;
		state.m_fMach = Low(frame[4]) / 10000.0;
		state.m_fLoad = (High(frame[4]) - 32768) / 1000.0;
		state.m_fAlpha = (Low(frame[5]) - 32768) / 10000.0;
		state.m_fBeta = (High(frame[5]) - 32768) / 10000.0;
		state.m_fHook = Fraction(frame[6]);
		state.m_fCanopy = Fraction(frame[6] >> 8);
		state.m_fProbe = Fraction(frame[6] >> 16);
		state.m_fAfterburner = Fraction(frame[6] >> 24);
		return true;
	}
}

//! The ground under one point, read once a frame and used by all of its steps
class ISA_FC_Contact
{
	bool m_bValid;
	vector m_vPoint;
	vector m_vNormal = vector.Up;

	//! Height of the ground plane below or above a point
	float HeightAt(vector position)
	{
		if (m_vNormal[1] < 0.2)
			return m_vPoint[1];
		return m_vPoint[1] - (m_vNormal[0] * (position[0] - m_vPoint[0]) + m_vNormal[2] * (position[2] - m_vPoint[2])) / m_vNormal[1];
	}
}

class ISA_FC_Environment
{
	ref array<ref ISA_FC_Contact> m_aWheels = {};
	ref array<ref ISA_FC_Contact> m_aPoints = {};
	float m_fSeaLevel;
	bool m_bOverSea;       // the point of the world below is sea
	float m_fGroundHeight; // below the centre of gravity
}

//! Motion of an aircraft. The position is that of the centre of gravity
class ISA_FC_State
{
	vector m_vPosition;
	vector m_vVelocity;
	vector m_vRight = vector.Right;
	vector m_vUp = vector.Up;
	vector m_vForward = vector.Forward;
	float m_fRollRate;     // [rad/s] + right wing down
	float m_fPitchRate;    // [rad/s] + nose up
	float m_fYawRate;      // [rad/s] + nose right

	ISA_FC_EEngineState m_eEngine;
	float m_fStartTimer;
	bool m_bThrottleIdle;  // the throttle has been brought round the cutoff stop to idle
	bool m_bDetent;        // the cockpit has that stop to click (THR_IDLE): without it the start needs no throttle
	float m_fRpm;          // 0..1
	float m_fAfterburner;  // 0..1
	float m_fNozzlePosition = -1; // unset before the first engine step or in legacy snapshots
	float m_fFuel;         // [kg]
	float m_fFuelRate;     // [kg/s]
	ref ISA_FC_TwinSystems m_Twin;
	float m_fStoresMass;   // [kg] what hangs on the stations and sits in the gun
	float m_fStoresDrag;   // drag coefficient of the same
	float m_fGear = 1;     // 0 up .. 1 down
	float m_fFlaps;        // 0..1
	float m_fAirbrake;     // 0..1
	float m_fHook;         // arresting hook, 0 stowed .. 1 down
	float m_fCanopy;       // 0 shut .. 1 open
	float m_fProbe;        // refuelling probe, 0 stowed .. 1 out
	bool m_bPanelOff;      // display power for the observer
	float m_fSweep;        // 0 spread .. 1 swept
	float m_fSelectedSweep;

	bool ManualSweep()
	{
		return m_Twin && m_Twin.m_bManualSweep;
	}

	float SweepDemand(ISA_FC_AeroData aero)
	{
		if (!aero.m_bVariableSweep) return 0;
		float limit = ISA_FC_Math.Share(m_fMach, aero.m_fSweepStartMach, aero.m_fSweepEndMach);
		if (ManualSweep()) return Math.Max(limit, m_fSelectedSweep);
		return limit;
	}

	void SelectSweep(ISA_FC_AeroData aero, bool toggle, float direction, float dt)
	{
		if (!m_Twin || !aero.m_bVariableSweep) return;
		if (toggle)
		{
			m_Twin.m_bManualSweep = !m_Twin.m_bManualSweep;
			m_fSelectedSweep = m_fSweep;
		}
		if (!ManualSweep() || direction == 0 || !Hydraulics()) return;
		float limit = ISA_FC_Math.Share(m_fMach, aero.m_fSweepStartMach, aero.m_fSweepEndMach);
		m_fSelectedSweep = Math.Clamp(Math.Max(limit, m_fSelectedSweep) + direction * aero.m_fSweepRate * dt, limit, 1);
	}

	void StepSweep(ISA_FC_AeroData aero, float dt)
	{
		if (aero.m_bVariableSweep && Hydraulics())
			m_fSweep = ISA_FC_Math.Approach(m_fSweep, SweepDemand(aero), aero.m_fSweepRate * dt);
	}
	bool m_bOnGround;
	float m_fAirTime;      // [s] since the wheels last touched
	bool m_bCrashed;
	// where the flight control computer holds the surfaces, -1..1
	float m_fSurfacePitch;
	float m_fSurfaceRoll;
	float m_fSurfaceYaw;
	bool m_bSurfaces;

	bool m_bEpu;           // the F-16's emergency power unit runs (ISA_FC_F16Systems)

	//! Effects use the corresponding local nozzle position, independent of the order of the emitters.
	ISA_FC_State EngineAt(float lateral)
	{
		if (!m_Twin || lateral == 0)
			return this;
		if (lateral < 0)
			return m_Twin.m_Left;
		return m_Twin.m_Right;
	}

	//! The pumps hang on the engine: turning too slowly, nothing moves the control surfaces, unless the EPU runs
	bool Hydraulics()
	{
		if (m_Twin)
			return m_Twin.Pressure(false) > 1200 || m_Twin.Pressure(true) > 1200 || m_bEpu;
		return m_fRpm > 0.3 || m_bEpu;
	}

	// read out by the HUD, signals and the log
	float m_fAlpha;        // [rad]
	float m_fBeta;         // [rad]
	float m_fSpeed;        // [m/s]
	float m_fIndicated;    // [m/s]
	float m_fMach;
	float m_fLoad = 1;     // [g]
	float m_fThrust;       // [N]

	//------------------------------------------------------------------------------------------------
	//! A point of the aircraft, given from its centre of gravity, in the world (without the position)
	vector Turned(vector offset)
	{
		return m_vRight * offset[0] + m_vUp * offset[1] + m_vForward * offset[2];
	}

	//! Velocity of that point
	vector PointVelocity(vector offset)
	{
		vector rightDot = m_vForward * -m_fYawRate + m_vUp * -m_fRollRate;
		vector upDot = m_vForward * -m_fPitchRate + m_vRight * m_fRollRate;
		vector forwardDot = m_vUp * m_fPitchRate + m_vRight * m_fYawRate;
		return m_vVelocity + rightDot * offset[0] + upDot * offset[1] + forwardDot * offset[2];
	}

	//------------------------------------------------------------------------------------------------
	void Rotate(float dt)
	{
		vector forward = m_vForward + (m_vUp * m_fPitchRate + m_vRight * m_fYawRate) * dt;
		vector up = m_vUp + (m_vForward * -m_fPitchRate + m_vRight * m_fRollRate) * dt;
		Orient(forward, up);
	}

	//! Sets the attitude from a forward and an up direction, squared up
	void Orient(vector forward, vector up)
	{
		forward.Normalize();
		up = up - forward * vector.Dot(up, forward);
		if (up.LengthSq() < 0.000001)
			return;
		up.Normalize();
		m_vForward = forward;
		m_vUp = up;
		m_vRight = ISA_FC_Math.Cross(up, forward);
	}
}

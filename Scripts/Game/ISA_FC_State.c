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
	float m_fBrake;        // 0..1, wheels
	bool m_bParkingBrake = true;
	bool m_bCat3;          // stores configuration switch at CAT III
	int m_iLights;                       // which outside lamps burn, bits of ISA_FC_Lights

	void Neutral()
	{
		m_fPitch = 0;
		m_fRoll = 0;
		m_fYaw = 0;
		m_fBrake = 0;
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
	float m_fFuel;         // [kg]
	float m_fStoresMass;   // [kg] what hangs on the stations and sits in the gun
	float m_fStoresDrag;   // drag coefficient of the same
	float m_fGear = 1;     // 0 up .. 1 down
	float m_fFlaps;        // 0..1
	float m_fAirbrake;     // 0..1
	float m_fHook;         // arresting hook, 0 stowed .. 1 down
	float m_fCanopy;       // 0 shut .. 1 open
	float m_fSweep;        // 0 spread .. 1 swept
	bool m_bOnGround;
	float m_fAirTime;      // [s] since the wheels last touched
	bool m_bCrashed;
	// where the flight control computer holds the surfaces, -1..1; only where the flight model runs
	float m_fSurfacePitch;
	float m_fSurfaceRoll;
	float m_fSurfaceYaw;
	bool m_bSurfaces;

	bool m_bEpu;           // the F-16's emergency power unit runs (ISA_FC_F16Systems), on the pilot's machine

	//! The pumps hang on the engine: turning too slowly, nothing moves the control surfaces, unless the EPU runs
	bool Hydraulics()
	{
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

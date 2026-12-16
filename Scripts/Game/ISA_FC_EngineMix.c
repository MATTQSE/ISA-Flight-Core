//! Per-engine loop levels and transients, calculated without an audio device.
//! The airframe owns the far field, wind, cockpit controls and sonic boom.
class ISA_FC_EngineMix
{
	static const int IGNITION = 1;
	static const int SHUTDOWN = 2;
	static const int POWER_UP = 4;

	float m_fSpool;
	float m_fWhine;
	float m_fWhinePitch;
	float m_fRoar;
	float m_fRoarPitch;
	float m_fBurner;
	float m_fBurnerPitch;
	float m_fStarter;
	float m_fStarterPitch;
	float m_fCabin;
	float m_fCabinPitch;
	float m_fDistant;
	int m_iEvents;
	protected bool m_bSeen;
	protected int m_iPrevious;
	protected float m_fLastRpm;
	protected float m_fLastBurner;
	protected float m_fStarting;

	void Reset()
	{
		m_bSeen = false;
		m_iEvents = 0;
		m_fStarting = 0;
	}

	void Sample(ISA_FC_State side, ISA_FC_EngineData engine, bool seated, float canopy, float ahead, float shift, float heard, float dt)
	{
		float idle = Math.Max(0.1, engine.m_fIdleRpm);
		float rpm = side.m_fRpm;
		float power = ISA_FC_Math.Share(rpm, idle, 1);
		float burner = side.m_fAfterburner;
		m_fSpool = Math.Clamp(rpm / idle, 0, 1);
		m_fWhine = Math.Pow(m_fSpool, 1.3) * (0.6 + 0.25 * power);
		m_fWhinePitch = 1 + 0.35 * power;
		m_fRoar = m_fSpool * m_fSpool * (0.2 + 0.8 * Math.Pow(power, 1.5)) * 0.8;
		m_fRoarPitch = 0.8 + 0.2 * m_fSpool + 0.2 * power;
		m_fBurner = burner;
		m_fBurnerPitch = 0.92 + 0.1 * burner;
		m_fCabinPitch = 1 + 0.18 * power;
		if (rpm < idle)
		{
			m_fWhinePitch = 0.3 + 0.7 * m_fSpool;
			m_fCabinPitch = 0.35 + 0.65 * m_fSpool;
		}
		m_fStarter = 0;
		m_fStarterPitch = 1;
		if (side.m_eEngine == ISA_FC_EEngineState.STARTING)
		{
			m_fStarting = Math.Max(side.m_fStartTimer, m_fStarting + dt);
			float up = ISA_FC_Math.Share(m_fStarting, 0, Math.Max(0.5, engine.m_fJfsTime));
			m_fStarter = 0.8 * up * (1 - ISA_FC_Math.Share(rpm, 0.55, 0.62));
			m_fStarterPitch = 0.3 + 0.7 * up;
		}
		else
			m_fStarting = 0;

		m_fCabin = 0;
		m_fDistant = 0;
		if (seated)
		{
			float opening = Math.Clamp(canopy, 0, 1);
			m_fWhine *= Math.Lerp(0.07, 0.55, opening);
			m_fRoar *= Math.Lerp(0.10, 0.70, opening);
			m_fBurner *= Math.Lerp(0.18, 0.45, opening);
			m_fStarter *= Math.Lerp(0.25, 1, opening);
			m_fCabin = m_fSpool * (0.55 + 0.25 * power + 0.3 * burner) * (1 - 0.5 * opening);
		}
		else
		{
			float behind = Math.Max(0, -ahead);
			m_fWhine *= heard * (0.55 + 0.45 * Math.Max(0, ahead));
			m_fRoar *= heard * (0.7 + 0.5 * behind);
			m_fBurner *= heard * (0.45 + 0.8 * behind);
			m_fStarter *= heard;
			m_fDistant = heard * (0.25 * m_fSpool + 0.75 * power + burner) * 0.8 * (0.75 + 0.25 * behind);
			m_fWhinePitch *= shift;
			m_fRoarPitch *= shift;
			m_fBurnerPitch *= shift;
		}
		m_iEvents = 0;
		if (m_bSeen)
		{
			if (side.m_eEngine == ISA_FC_EEngineState.STARTING && m_fLastRpm < 0.2 && rpm >= 0.2)
				m_iEvents |= IGNITION;
			if (side.m_eEngine == ISA_FC_EEngineState.OFF && m_iPrevious != ISA_FC_EEngineState.OFF && rpm > 0.2)
				m_iEvents |= SHUTDOWN;
			if (m_fLastBurner <= 0.05 && burner > 0.05)
				m_iEvents |= POWER_UP;
		}
		m_bSeen = true;
		m_iPrevious = side.m_eEngine;
		m_fLastRpm = rpm;
		m_fLastBurner = burner;
	}
}

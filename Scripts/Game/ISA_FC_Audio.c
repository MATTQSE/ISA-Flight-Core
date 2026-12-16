//! The sound of one aircraft, mixed on every machine for its own listener. The sounds and their names come from
//! tools/gen_sounds.py: loops get a loudness and a pitch from here, single sounds are only started.

//! In the order of gen_sounds.LOOPS
enum ISA_FC_ELoop
{
	WHINE,
	ROAR,
	BURNER,
	FAR,
	JFS,
	CABIN,
	AIR,
	BUFFET,
	GUN,
	GROWL,
	LOCK,
	HORN,
	RWR_TRACK,
	RWR_GROUND,
	ROLL,
	LOWSPEED,
	SEEK,
	RWR_LOCK,
	VOICE          // from here: every radar's searching sound, then its tracking sound, in the order of gen_sounds.RADARS
}

class ISA_FC_JetSoundComponentClass : SoundComponentClass
{
}

//! The values are handed over from the sound's own job, the way that was seen to work for running engines
class ISA_FC_JetSoundComponent : SoundComponent
{
	static const int LOOPS = 64;      // 18, and two for each radar

	protected ref ISA_VC_SoundSignals m_Bank = new ISA_VC_SoundSignals();

	//------------------------------------------------------------------------------------------------
	void ISA_FC_JetSoundComponent(IEntityComponentSource src, IEntity ent, IEntity parent)
	{
		array<string> loops = {"whine", "roar", "burner", "far", "jfs", "cabin", "air", "buffet", "gun", "growl", "lock",
			"horn", "rwr_track", "rwr_ground", "roll", "lowspeed", "seek", "rwr_lock"};
		array<string> radars = {"sam", "fighter", "sa2", "sa5", "sa8", "sa10", "patriot",
			"sa3", "sa6", "sa11", "sa15", "hawk",
			"mig21", "mig23", "mig25", "mig29", "mig31", "f4", "f5", "f14", "f15", "f18", "mirage"};
		foreach (string radar : radars)
		{
			loops.Insert("v_" + radar + "_s");
			loops.Insert("v_" + radar + "_t");
		}
		foreach (string loop : loops)
		{
			m_Bank.Add("ISA_FC_G_" + loop, 0);
			m_Bank.Add("ISA_FC_P_" + loop, 1);
		}
		SetScriptedMethodsCall(true);
	}

	void Set(int loop, float gain, float pitch)
	{
		m_Bank.Set(loop * 2, gain);
		m_Bank.Set(loop * 2 + 1, pitch);
		SetSignalValueStr(m_Bank.Name(loop * 2), gain);
		SetSignalValueStr(m_Bank.Name(loop * 2 + 1), pitch);
	}

	string Name(int value)
	{
		return m_Bank.Name(value);
	}

	override void UpdateSoundJob(IEntity owner, float timeSlice)
	{
		super.UpdateSoundJob(owner, timeSlice);
		m_Bank.Apply(this);
	}
}

class ISA_FC_Audio
{
	protected static const ResourceName SOUNDS = "{6C2F1A7E9B4DD000}Sounds/Jet/ISA_FC_Jet.acp";
	protected static const float BOOM_NEAREST = 60;  // [m] closer than this the ear rides with the aircraft
	protected static const float EARSHOT = 20000;     // [m] beyond this nothing of the aircraft is heard (the "far" loop's range)
	protected static const float QUIET = 0.4;         // [s] silent this long, a loop is stopped

	protected ISA_FC_JetSoundComponent m_Speaker;
	protected SignalsManagerComponent m_Signals;
	protected ref array<int> m_aSignals = {};
	protected ref array<AudioHandle> m_aHandles = {};
	protected ref array<float> m_aQuiet = {};
	protected ref array<float> m_aAsked = {};         // loudness the pilot's warnings ask for

	protected bool m_bSeen;                           // the fields below are of the last look
	protected ref ISA_FC_EngineMix m_Mix = new ISA_FC_EngineMix();
	protected ref ISA_FC_Audio m_Left;
	protected ref ISA_FC_Audio m_Right;
	protected bool m_bGear;
	protected bool m_bGround;
	protected bool m_bBoomed = true;
	protected float m_fGunUntil;
	protected bool m_bFiring;

	//------------------------------------------------------------------------------------------------
	void ISA_FC_Audio(IEntity owner, bool engineOnly = false)
	{
		m_Speaker = ISA_FC_JetSoundComponent.Cast(owner.FindComponent(ISA_FC_JetSoundComponent));
		m_Signals = SignalsManagerComponent.Cast(owner.FindComponent(SignalsManagerComponent));
		int count = ISA_FC_JetSoundComponent.LOOPS;
		if (engineOnly)
			count = ISA_FC_ELoop.CABIN + 1;
		for (int i = 0; i < count; i++)
		{
			m_aHandles.Insert(AudioHandle.Invalid);
			m_aQuiet.Insert(0);
			m_aAsked.Insert(0);
		}
		if (!m_Speaker || !m_Signals)
		{
			PrintFormat("[ISA_FC] no sound on this aircraft, speaker=%1", m_Speaker != null);
			return;
		}
		for (int n = 0; n < count * 2; n++)
		{
			int initial = n % 2;
			m_aSignals.Insert(m_Signals.AddOrFindSignal(m_Speaker.Name(n), initial));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! A sound that happens once: "boom", "gear", "click" ...
	void Play(string name)
	{
		if (!m_Speaker)
			return;
		string upper = name;
		upper.ToUpper();
		m_Speaker.SoundEvent("SOUND_ISA_FC_" + upper);
	}

	//! For the tones in the pilot's helmet
	void Ask(ISA_FC_ELoop loop, float gain)
	{
		m_aAsked[loop] = gain;
	}

	void Gun(float seconds)
	{
		m_fGunUntil = ISA_FC_Sensor.Now() + seconds;
	}

	// Optional child emitters have their own signal managers and use the aircraft's sound bank.
	void ConnectEngines(IEntity owner)
	{
		IEntity left, right;
		IEntity child = owner.GetChildren();
		while (child)
		{
			if (child.FindComponent(ISA_FC_JetSoundComponent) && child.FindComponent(SignalsManagerComponent))
			{
				vector pos = owner.CoordToLocal(child.GetOrigin());
				if (pos[0] < -0.01) left = child;
				if (pos[0] > 0.01) right = child;
			}
			child = child.GetSibling();
		}
		if (!left || !right)
			return;
		m_Left = new ISA_FC_Audio(left, true);
		m_Right = new ISA_FC_Audio(right, true);
	}

	protected void EngineEvents(int flags)
	{
		if (flags & ISA_FC_EngineMix.IGNITION) Play("lightoff");
		if (flags & ISA_FC_EngineMix.SHUTDOWN) Play("shutdown");
		if (flags & ISA_FC_EngineMix.POWER_UP) Play("abstart");
	}

	protected void EngineLoops(float gain, float dt)
	{
		Loop(ISA_FC_ELoop.WHINE, m_Mix.m_fWhine * gain, m_Mix.m_fWhinePitch, dt);
		Loop(ISA_FC_ELoop.ROAR, m_Mix.m_fRoar * gain, m_Mix.m_fRoarPitch, dt);
		Loop(ISA_FC_ELoop.BURNER, m_Mix.m_fBurner * gain, m_Mix.m_fBurnerPitch, dt);
		Loop(ISA_FC_ELoop.JFS, m_Mix.m_fStarter * gain, m_Mix.m_fStarterPitch, dt);
		Loop(ISA_FC_ELoop.CABIN, m_Mix.m_fCabin * gain, m_Mix.m_fCabinPitch, dt);
	}

	void Stop()
	{
		m_Mix.Reset();
		if (m_Left) m_Left.Stop();
		if (m_Right) m_Right.Stop();
		for (int i = 0; i < m_aHandles.Count(); i++)
		{
			End(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param seated the camera is in this aircraft's own cockpit
	//! \param aboard the listener flies this aircraft, so the view outside goes along with it
	void Update(IEntity owner, ISA_FC_State state, ISA_FC_Inputs inputs, ISA_FC_AircraftData data, bool seated, bool aboard, float dt)
	{
		if (!m_Speaker || !m_Signals || System.IsConsoleApp())
			return;

		vector camera[4];
		owner.GetWorld().GetCurrentCamera(camera);
		vector toEar = camera[3] - state.m_vPosition;
		float away = toEar.Length();
		if (!seated && away > EARSHOT)
		{
			Stop();
			m_bSeen = false;
			return;
		}
		toEar.Normalize();

		Events(state, inputs, dt);
		float ahead = vector.Dot(state.m_vForward, toEar);
		float shift = 1;
		float heard = 1;
		if (aboard)
			m_bBoomed = true;
		else if (!seated)
		{
			shift = Math.Clamp(340 / Math.Max(60, 340 - vector.Dot(state.m_vVelocity, toEar)), 0.55, 1.8);
			heard = Boom(state, toEar, away);
		}

		float spool, distant;
		if (state.m_Twin && m_Left && m_Right)
		{
			ISA_FC_EngineMix port = m_Left.m_Mix;
			ISA_FC_EngineMix starboard = m_Right.m_Mix;
			port.Sample(state.m_Twin.m_Left, data.m_Engine, seated, state.m_fCanopy, ahead, shift, heard, dt);
			starboard.Sample(state.m_Twin.m_Right, data.m_Engine, seated, state.m_fCanopy, ahead, shift, heard, dt);
			// A simultaneous transient is played once at the centre. Staggered events retain their side.
			int common = port.m_iEvents & starboard.m_iEvents;
			EngineEvents(common);
			m_Left.EngineEvents(port.m_iEvents ^ common);
			m_Right.EngineEvents(starboard.m_iEvents ^ common);
			m_Left.EngineLoops(0.707107, dt);
			m_Right.EngineLoops(0.707107, dt);
			distant = 0.5 * (port.m_fDistant + starboard.m_fDistant);
			spool = 0.5 * (port.m_fSpool + starboard.m_fSpool);
		}
		else
		{
			m_Mix.Sample(state, data.m_Engine, seated, state.m_fCanopy, ahead, shift, heard, dt);
			EngineEvents(m_Mix.m_iEvents);
			EngineLoops(1, dt);
			distant = m_Mix.m_fDistant;
			spool = m_Mix.m_fSpool;
		}
		Loop(ISA_FC_ELoop.FAR, distant * ISA_FC_Math.Share(away, 250, 1500), 1, dt);

		float gun = 0;
		if (ISA_FC_Sensor.Now() < m_fGunUntil)
			gun = 1;
		if (m_bFiring && gun == 0 && away < 600)
			Play("gunstop");
		m_bFiring = gun > 0;

		if (seated)
			gun *= 0.7;
		else
			gun *= heard;
		Loop(ISA_FC_ELoop.GUN, gun, 1, dt);

		// ---- what only the one in the seat hears
		float air = 0;
		float buffet = 0;
		float roll = 0;
		float ias = state.m_fIndicated;
		if (seated)
		{
			float rush = ISA_FC_Math.Share(ias, 40, 300);
			air = 0.22 * spool + 0.85 * rush * Math.Sqrt(rush) + 0.3 * state.m_fGear * ISA_FC_Math.Share(ias, 60, 150);
			air += 0.55 * state.m_fCanopy * ISA_FC_Math.Share(ias, 5, 100);
			buffet = Buffet(state, inputs);
			if (state.m_bOnGround)
				roll = Math.Pow(ISA_FC_Math.Share(state.m_fSpeed, 0.5, 60), 0.7);
		}
		Loop(ISA_FC_ELoop.AIR, air, 0.8 + 0.45 * ISA_FC_Math.Share(ias, 0, 320), dt);
		Loop(ISA_FC_ELoop.BUFFET, buffet, 1, dt);
		Loop(ISA_FC_ELoop.ROLL, roll, 0.7 + 0.6 * ISA_FC_Math.Share(state.m_fSpeed, 0, 80), dt);

		// the tones in the helmet
		for (int tone = ISA_FC_ELoop.GROWL; tone < ISA_FC_JetSoundComponent.LOOPS; tone++)
		{
			if (tone == ISA_FC_ELoop.ROLL)
				continue;
			float asked = m_aAsked[tone];
			if (!seated)
				asked = 0;
			Loop(tone, asked, 1, dt);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! How hard the airframe shakes, 0..1: also used for the view
	static float Buffet(ISA_FC_State state, ISA_FC_Inputs inputs)
	{
		if (state.m_bOnGround)
			return 0;
		float ias = state.m_fIndicated;
		float alpha = Math.AbsFloat(state.m_fAlpha) * Math.RAD2DEG;
		float stalls = ISA_FC_Math.Share(alpha, 14, 26) * ISA_FC_Math.Share(ias, 60, 120);
		float boards = state.m_fAirbrake * ISA_FC_Math.Share(ias, 80, 220) * 0.6;
		float transonic = ISA_FC_Math.Share(state.m_fMach, 0.9, 0.98) * (1 - ISA_FC_Math.Share(state.m_fMach, 1.03, 1.15)) * 0.35;
		return Math.Max(stalls, Math.Max(boards, transonic));
	}

	//------------------------------------------------------------------------------------------------
	//! Ahead of a supersonic aircraft there is silence; when its shock reaches the ear, the boom.
	//! \return 0 where nothing of it can be heard yet, else 1
	protected float Boom(ISA_FC_State state, vector toEar, float away)
	{
		if (state.m_fMach < 1.01 || state.m_fSpeed < 1)
		{
			m_bBoomed = true;
			return 1;
		}
		float behind = -vector.Dot(state.m_vVelocity, toEar) / state.m_fSpeed;
		float inside = Math.Sqrt(1 - 1 / (state.m_fMach * state.m_fMach));     // cosine of the Mach angle
		if (behind < inside)
		{
			m_bBoomed = false;
			return 0;
		}
		// the pilot, or a camera riding along, is inside the cone all the while and hears no boom of its own
		if (!m_bBoomed && away < EARSHOT && away > BOOM_NEAREST)
			BoomAtEar(state, toEar, away);
		m_bBoomed = true;
		return 1;
	}

	//! The boom is the air at the ear, not a sound coming from the far aircraft: it is played close by, on the side it
	//! comes from, weaker the farther off it passed (a boom's pressure falls about as the distance to the 3/4)
	protected void BoomAtEar(ISA_FC_State state, vector toEar, float away)
	{
		vector ear = state.m_vPosition + toEar * away;
		// the sound's own falling off (1/r past 600 m) then gives that weakening
		float near = Math.Clamp(3000 * Math.Pow(away / 1500, 0.75), 10, 18000) * 0.2;
		vector mat[4];
		Math3D.MatrixIdentity4(mat);
		mat[3] = ear - toEar * near;
		AudioSystem.PlayEvent(SOUNDS, "SOUND_ISA_FC_BOOM", mat);
		PrintFormat("[ISA_FC] sonic boom heard %1 m from the aircraft at Mach %2", Math.Round(away), state.m_fMach);
	}

	//------------------------------------------------------------------------------------------------
	//! Things that have just happened, seen from the change of the state
	protected void Events(ISA_FC_State state, ISA_FC_Inputs inputs, float dt)
	{
		if (m_bSeen)
		{
			if (m_bGear != inputs.m_bGearDown)
				Play("gear");
			if (!m_bGround && state.m_bOnGround && state.m_fSpeed > 30)
				Play("touchdown");
		}
		m_bSeen = true;
		m_bGear = inputs.m_bGearDown;
		m_bGround = state.m_bOnGround;
	}

	//------------------------------------------------------------------------------------------------
	protected void Loop(int loop, float gain, float pitch, float dt)
	{
		m_Speaker.Set(loop, gain, pitch);
		m_Signals.SetSignalValue(m_aSignals[loop * 2], gain);
		m_Signals.SetSignalValue(m_aSignals[loop * 2 + 1], pitch);

		if (gain < 0.003)
		{
			m_aQuiet[loop] = m_aQuiet[loop] + dt;
			if (m_aQuiet[loop] > QUIET)
				End(loop);
			return;
		}
		m_aQuiet[loop] = 0;
		if (ISA_VC_Audio.Playing(m_Speaker, m_aHandles[loop]))
			return;
		string name = m_Speaker.Name(loop * 2);
		name = name.Substring(9, name.Length() - 9);
		name.ToUpper();
		m_aHandles[loop] = m_Speaker.SoundEvent("SOUND_ISA_FC_" + name + "_LP");
	}

	protected void End(int loop)
	{
		m_aHandles[loop] = ISA_VC_Audio.Stop(m_Speaker, m_aHandles[loop]);
	}
}

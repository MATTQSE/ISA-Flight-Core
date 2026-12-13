//! The warning receiver, and everything that calls for the pilot's attention: tones, the voice, and
//! what hard pulling does to the eyes.

//! One radar that is being heard
class ISA_FC_Threat
{
	static const int SEARCH = 0;
	static const int TRACK = 1;
	static const int MISSILE = 2;

	int m_iId;
	string m_sSymbol;
	int m_iLevel;
	vector m_vPosition;
	float m_fTime;          // [s] when last told
	bool m_bNew = true;
	bool m_bChanged;        // known already, and now doing something worse
}

//! Pilot's machine: what the server has told
class ISA_FC_Threats
{
	static ref array<ref ISA_FC_Threat> s_aThreats = {};
	static bool s_bOn;       // the pilot has the receiver on, for its scope
	static bool s_bLaunchSeen;   // the launch has been acknowledged on its button
	protected static const float KEPT = 2;

	//! A mark ^ in front is an aircraft's: drawn with a hat, not as a letter
	static string Symbol(int code)
	{
		switch (code)
		{
			case 0: return "S";
			case 1: return "N";      // a SAM of no named model is a Nike Hercules
			case 2: return "A";
			case 3: return "M";
			case 5: return "U";
			case 6: return "2";
			case 7: return "5";
			case 8: return "8";
			case 9: return "10";
			case 10: return "P";
			case 11: return "3";
			case 12: return "6";
			case 13: return "11";
			case 14: return "15";
			case 15: return "HK";
			case 16: return "^21";
			case 17: return "^23";
			case 18: return "^25";
			case 19: return "^29";
			case 20: return "^31";
			case 21: return "^F4";
			case 22: return "^F5";
			case 23: return "^14";
			case 24: return "^15";
			case 25: return "^18";
			case 26: return "^M2";
		}
		return "^16";
	}

	static void Put(int id, vector position, int code, int level)
	{
		ISA_FC_Threat threat;
		foreach (ISA_FC_Threat known : s_aThreats)
		{
			if (known.m_iId == id)
				threat = known;
		}
		if (!threat)
		{
			threat = new ISA_FC_Threat();
			threat.m_iId = id;
			s_aThreats.Insert(threat);
		}
		// a radar that goes from searching to holding us has changed its state
		if (level > threat.m_iLevel && !threat.m_bNew)
			threat.m_bChanged = true;
		threat.m_vPosition = position;
		threat.m_sSymbol = Symbol(code);
		threat.m_iLevel = level;
		threat.m_fTime = ISA_FC_Sensor.Now();
	}

	//! The one the diamond stands round after being handed down so many places, in the order the scope draws them:
	//! the most dangerous first. \param most how many the scope shows
	static ISA_FC_Threat Diamond(int down, int most, bool unknown)
	{
		int total = Math.Min(Shown(unknown), most);
		if (total <= 0)
			return null;
		int wanted = down % total;
		int seen = 0;
		for (int level = ISA_FC_Threat.MISSILE; level >= ISA_FC_Threat.SEARCH; level--)
		{
			foreach (ISA_FC_Threat threat : s_aThreats)
			{
				if (threat.m_iLevel != level || !unknown && threat.m_sSymbol == "U")
					continue;
				if (seen == wanted)
					return threat;
				seen++;
			}
		}
		return null;
	}

	//! How many are for the scope: the unnamed ones only when asked for
	static int Shown(bool unknown)
	{
		int count = 0;
		foreach (ISA_FC_Threat threat : s_aThreats)
		{
			if (unknown || threat.m_sSymbol != "U")
				count++;
		}
		return count;
	}

	static void Prune()
	{
		float now = ISA_FC_Sensor.Now();
		for (int i = s_aThreats.Count() - 1; i >= 0; i--)
		{
			float age = now - s_aThreats[i].m_fTime;
			if (age > KEPT || age < -1)
				s_aThreats.Remove(i);
		}
	}
}

//! Server: what shines on one aircraft, from any side
class ISA_FC_Rwr
{
	protected static const float PERIOD = 0.5;
	protected static const float GROUND_REACH = 80000;
	protected static const float AIR_REACH = 90000;
	protected static const float MISSILE_REACH = 30000;

	protected float m_fWait;
	protected ref array<RplId> m_aKnown = {};     // a radar keeps its number as long as the aircraft lives
	protected static const float ACQUIRE = 4;     // [s] in reach and in sight before a ground radar holds us
	protected static const float LOWEST = 50;     // [m] below this over the ground the clutter hides us
	protected ref map<ISA_FC_EmitterComponent, float> m_mSeenSince = new map<ISA_FC_EmitterComponent, float>();

	//! \return true when there is something new to hand on
	bool Look(IEntity own, ISA_FC_State state, float dt, notnull array<ref ISA_FC_Threat> found)
	{
		m_fWait -= dt;
		if (m_fWait > 0)
			return false;
		m_fWait = PERIOD;
		found.Clear();
		BaseWorld world = own.GetWorld();
		vector here = state.m_vPosition;
		RplId mine = ISA_FC_Sensor.IdOf(own);

		foreach (ISA_FC_EmitterComponent emitter : ISA_FC_EmitterComponent.All())
		{
			if (!emitter || !emitter.IsRadiating())
				continue;
			vector at = emitter.Radar().GetOrigin() + Vector(0, 6, 0);
			if (vector.Distance(at, here) > GROUND_REACH || !ISA_FC_Sensor.GroundClear(world, here, at))
			{
				m_mSeenSince.Remove(emitter);
				continue;
			}
			// the plain search radar (S), the unnamed one (U) and the unnamed gun (A) are not told of
			if (emitter.RwrCode() == 0 || emitter.RwrCode() == 2 || emitter.RwrCode() == 5)
				continue;
			Add(found, emitter.Radar(), at, emitter.RwrCode(), Held(emitter, own, state, at));
		}
		foreach (ISA_FC_AircraftComponent plane : ISA_FC_AircraftComponent.All())
		{
			// a jammer is heard too, even with its radar off
			if (!plane || plane.GetOwner() == own || !plane.RadarOn() && plane.Jamming() == 0)
				continue;
			ISA_FC_State theirs = plane.GetState();
			vector way = here - theirs.m_vPosition;
			// a fighter's antenna sees sixty degrees either side of its nose
			if (way.Length() > AIR_REACH || vector.Dot(way.Normalized(), theirs.m_vForward) < 0.5)
				continue;
			if (!ISA_FC_Sensor.GroundClear(world, here, theirs.m_vPosition))
				continue;
			int level = ISA_FC_Threat.SEARCH;
			if (plane.RadarLock() == mine && mine != RplId.Invalid())
				level = ISA_FC_Threat.TRACK;
			Add(found, plane.GetOwner(), theirs.m_vPosition, CodeOf(plane), level);
		}
		// a missile is heard once its own radar has come on
		array<ISA_FC_Shot> coming = {};
		ISA_FC_Ordnance.Homing(mine, coming);
		foreach (ISA_FC_Shot shot : coming)
		{
			if (vector.Distance(shot.m_vPosition, here) > MISSILE_REACH)
				continue;
			ref ISA_FC_Threat missile = new ISA_FC_Threat();
			missile.m_iId = 1000000 + shot.m_iSerial;
			missile.m_vPosition = shot.m_vPosition;
			missile.m_sSymbol = "3";
			missile.m_iLevel = ISA_FC_Threat.MISSILE;
			found.Insert(missile);
		}
		return true;
	}

	//! Whether a ground radar only searches or has gone over to tracking us. It does not track its own side
	protected int Held(ISA_FC_EmitterComponent emitter, IEntity own, ISA_FC_State state, vector at)
	{
		bool jams = ISA_FC_Ecm.Jams(own, at);
		float reach = emitter.TrackRange();
		if (jams)
			reach *= ISA_FC_Ecm.BURN_THROUGH;
		bool inReach = !state.m_bOnGround && vector.Distance(at, state.m_vPosition) <= reach
			&& state.m_vPosition[1] - ISA_FC_Sensor.Surface(own.GetWorld(), state.m_vPosition) > LOWEST;
		Faction theirs = ISA_FC_Sensor.FactionOf(emitter.Radar());
		Faction mine = ISA_FC_Sensor.FactionOf(own);
		if (inReach && theirs && mine && (theirs == mine || theirs.IsFactionFriendly(mine)))
			inReach = false;
		if (!inReach)
		{
			m_mSeenSince.Remove(emitter);
			return ISA_FC_Threat.SEARCH;
		}
		float since;
		if (!m_mSeenSince.Find(emitter, since))
		{
			since = ISA_FC_Sensor.Now();
			m_mSeenSince.Set(emitter, since);
		}
		float acquire = ACQUIRE;
		if (jams)
			acquire *= ISA_FC_Ecm.SLOWER_TRACK;
		if (ISA_FC_Sensor.Now() - since < acquire)
			return ISA_FC_Threat.SEARCH;
		return ISA_FC_Threat.TRACK;
	}

	//! The number of one of the mod's own aircraft, by its name: an F-16 where it is none of these
	protected int CodeOf(ISA_FC_AircraftComponent plane)
	{
		string name = plane.GetData().m_sName;
		if (name.StartsWith("F-14"))
			return 5 + ISA_FC_ERadarModel.F14;
		if (name.StartsWith("F-15"))
			return 5 + ISA_FC_ERadarModel.F15;
		if (name.StartsWith("Su-"))
			return 5 + ISA_FC_ERadarModel.MIG29;
		return 4;
	}

	protected void Add(array<ref ISA_FC_Threat> found, IEntity source, vector at, int code, int level)
	{
		RplId id = ISA_FC_Sensor.IdOf(source);
		if (id == RplId.Invalid())
			return;
		ref ISA_FC_Threat threat = new ISA_FC_Threat();
		int number = m_aKnown.Find(id);
		if (number < 0)
			number = m_aKnown.Insert(id);
		threat.m_iId = number;
		threat.m_vPosition = at;
		// the symbol travels as its number
		threat.m_sSymbol = code.ToString();
		threat.m_iLevel = level;
		found.Insert(threat);
	}
}

//! Pilot's machine: the sounds in the helmet, and the greying of the sight under load
class ISA_FC_Warnings
{
	protected static const float FEET = 3.2808;
	protected static const int BANDS = 64;
	protected static const int SPOKES = 72;

	protected ISA_FC_AircraftComponent m_Plane;
	protected Widget m_wVision;
	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};

	protected ref array<string> m_aSay = {};      // the voice says one thing at a time
	protected float m_fSpeakUntil;
	protected int m_iTestStep;
	protected int m_iVoice = -1;      // the radar sound being played, as a loop number
	protected string m_sNewVoice;     // the radar heard last, listened to for a moment
	protected float m_fNewFrom;
	protected float m_fNewTill;
	protected float m_fLaunchAgain;
	protected float m_fDropped = -10;
	protected float m_fAltitudeNext;
	protected float m_fPullNext;
	protected float m_fWarnNext;
	protected bool m_bBingo;
	protected bool m_bEngineOut;
	protected int m_iDecoys = -1;
	protected float m_fBlack;       // 0..1 how far the sight has gone from pulling
	protected float m_fRed;         // the same from pushing
	protected float m_fShakeNext;
	protected float m_fBurnerSeen;
	protected bool m_bGroundSeen = true;
	protected float m_fSink;

	//------------------------------------------------------------------------------------------------
	void ISA_FC_Warnings(ISA_FC_AircraftComponent plane, Widget parent)
	{
		m_Plane = plane;
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		int flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS | WidgetFlags.BLEND;
		m_wVision = workspace.CreateWidget(WidgetType.CanvasWidgetTypeID, flags, Color.FromInt(0xFFFFFFFF), 4, parent);
		FrameSlot.SetAnchorMin(m_wVision, 0, 0);
		FrameSlot.SetAnchorMax(m_wVision, 1, 1);
		FrameSlot.SetOffsets(m_wVision, 0, 0, 0, 0);
		ISA_FC_Threats.s_aThreats.Clear();
	}

	void Delete()
	{
		if (m_wVision)
			m_wVision.RemoveFromHierarchy();
		m_wVision = null;
		ISA_FC_Audio audio = m_Plane.GetAudio();
		if (!audio)
			return;
		for (int tone = ISA_FC_ELoop.GROWL; tone <= ISA_FC_ELoop.RWR_GROUND; tone++)
		{
			audio.Ask(tone, 0);
		}
		audio.Ask(ISA_FC_ELoop.LOWSPEED, 0);
		audio.Ask(ISA_FC_ELoop.SEEK, 0);
		audio.Ask(ISA_FC_ELoop.RWR_LOCK, 0);
		Voice(audio, -1);
	}

	//! Which loop is this radar's sound. \return -1 for what has none, a missile
	protected int VoiceOf(string symbol, bool tracking)
	{
		array<string> symbols = {"N", "^16", "2", "5", "8", "10", "P", "3", "6", "11", "15", "HK",
			"^21", "^23", "^25", "^29", "^31", "^F4", "^F5", "^14", "^15", "^18", "^M2"};
		int radar = symbols.Find(symbol);
		if (radar < 0)
			return -1;
		int loop = ISA_FC_ELoop.VOICE + radar * 2;
		if (tracking)
			loop++;
		return loop;
	}

	//! One radar is listened to at a time
	protected void Voice(ISA_FC_Audio audio, int loop)
	{
		if (m_iVoice >= 0 && m_iVoice != loop)
			audio.Ask(m_iVoice, 0);
		m_iVoice = loop;
		if (loop >= 0)
			audio.Ask(loop, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! \param receiver the warning receiver is switched on
	//! \param seated the camera is in the cockpit
	void Update(ISA_FC_FireControl weapons, ISA_FC_Avionics avionics, bool receiver, bool seated, float dt)
	{
		ISA_FC_Audio audio = m_Plane.GetAudio();
		if (!audio)
			return;
		ISA_FC_State state = m_Plane.GetState();
		ISA_FC_Inputs inputs = m_Plane.GetInputs();
		float now = ISA_FC_Sensor.Now();

		if (receiver && avionics && avionics.m_bRwrTest)
			SelfTest(audio, now - avionics.m_fRwrTestStart);
		else
		{
			m_iTestStep = 0;
			Receiver(audio, avionics, receiver, now);
		}

		// the heat seeker growls while it looks and sings when it has something
		float growl = 0;
		float seek = 0;
		float sing = 0;
		if (weapons && weapons.m_bSeekerLive)
		{
			// searching, then caught, then, once uncaged and following, locked
			if (weapons.m_Seeker == RplId.Invalid())
				growl = 1;
			else if (!weapons.m_bUncaged)
				seek = 1;
			else
				sing = 1;
		}
		audio.Ask(ISA_FC_ELoop.SEEK, seek);
		audio.Ask(ISA_FC_ELoop.GROWL, growl);
		audio.Ask(ISA_FC_ELoop.LOCK, sing);

		float above = state.m_vPosition[1] - ISA_FC_Sensor.Surface(m_Plane.GetOwner().GetWorld(), state.m_vPosition);
		float sink = -state.m_vVelocity[1];
		bool flying = !state.m_bOnGround && !state.m_bCrashed;
		bool gearUp = !inputs.m_bGearDown;

		// too slow: wheels down and the nose far above the flight path, or wheels up and the nose steeply up
		float nose = Math.Asin(Math.Clamp(state.m_vForward[1], -1, 1)) * Math.RAD2DEG;
		bool slow = false;
		if (flying && !gearUp)
			slow = state.m_fAlpha * Math.RAD2DEG >= 15;
		if (flying && gearUp)
			slow = nose >= 45 && state.m_fIndicated < 87;
		// the wheels forgotten: below 190 knots and 10000 feet, coming down
		float height = state.m_vPosition[1] - ISA_FC_Sensor.SeaLevel(m_Plane.GetOwner().GetWorld());
		bool forgot = flying && gearUp && state.m_fIndicated < 98 && height < 3048 && sink > 1.27;
		// the voice has priority over both horns, and too slow over the wheels
		float steady = 0;
		float broken = 0;
		// the horn silencer holds until what sounded it is over
		if (!slow && !forgot)
			avionics.m_bHornOff = false;
		if (now >= m_fSpeakUntil && !avionics.m_bHornOff)
		{
			if (slow)
				steady = 1;
			else if (forgot)
				broken = 1;
		}
		audio.Ask(ISA_FC_ELoop.LOWSPEED, steady);
		audio.Ask(ISA_FC_ELoop.HORN, broken);

		if (flying && sink > 15 && above < sink * 6 && above < 600)
		{
			if (now >= m_fPullNext)
			{
				Say("pullup");
				m_fPullNext = now + 2.2;
			}
		}
		else if (flying && gearUp && sink > 2 && now >= m_fAltitudeNext
			&& (avionics.m_bRadarAlt && above * FEET < avionics.m_iCaraLow || height * FEET < avionics.m_iFloor))
		{
			Say("altitude");
			m_fAltitudeNext = now + 4;
		}

		bool flamedOut = flying && state.m_eEngine == ISA_FC_EEngineState.OFF;
		if (flamedOut && now >= m_fWarnNext)
		{
			Say("warning");
			m_fWarnNext = now + 6;
		}

		if (flying && avionics.m_bFuelLow && !m_bBingo)
		{
			m_bBingo = true;
			Say("bingo");
		}
		if (!avionics.m_bFuelLow)
			m_bBingo = false;
		if (avionics.TakeCounterCall())
			Say("counter");

		Decoys(now);
		Speak(audio, now);
		Vision(state, seated, dt);
		Shake(state, inputs, seated, now);
	}

	//------------------------------------------------------------------------------------------------
	protected void SelfTest(ISA_FC_Audio audio, float since)
	{
		// a beep with the versions. From the figures to the symbols the time is halved: the tracking tone,
		// then the launch warning. Its repeat with the small symbols, the new tones with the large ones
		if (m_iTestStep == 0 && since >= 2)
		{
			audio.Play("rwr_test");
			m_iTestStep = 1;
		}
		else if (m_iTestStep == 1 && since >= 6.4)
		{
			audio.Play("rwr_testlaunch");
			m_iTestStep = 2;
		}
		else if (m_iTestStep == 2 && since >= 8.8)
		{
			audio.Play("rwr_relaunch");
			m_iTestStep = 3;
		}
		else if (m_iTestStep == 3 && since >= 10.8)
		{
			audio.Play("rwr_new");
			m_iTestStep = 4;
		}
		else if (m_iTestStep == 4 && since >= 12.42)
		{
			audio.Play("rwr_newg");
			m_iTestStep = 5;
		}
		int first = -1;
		if (since >= 4 && since < 6.4)
			first = VoiceOf("N", true);
		Voice(audio, first);
	}

	//------------------------------------------------------------------------------------------------
	protected void Receiver(ISA_FC_Audio audio, ISA_FC_Avionics avionics, bool on, float now)
	{
		ISA_FC_Threats.Prune();
		bool newAir = false;
		bool newGround = false;
		bool newUnknown = false;
		bool changed = false;
		bool launched = false;
		string holder;
		bool missile = false;
		foreach (ISA_FC_Threat threat : ISA_FC_Threats.s_aThreats)
		{
			if (!on)
				continue;
			bool airborne = threat.m_sSymbol.StartsWith("^") || threat.m_sSymbol == "M";
			if (threat.m_bChanged)
			{
				threat.m_bChanged = false;
				if (threat.m_iLevel == ISA_FC_Threat.MISSILE)
					missile = true;
				else
					changed = true;
			}
			// heard for the first time
			if (threat.m_bNew)
			{
				threat.m_bNew = false;
				// after the beeps that tell of it, its own sound for a few seconds
				if (threat.m_iLevel != ISA_FC_Threat.MISSILE)
				{
					m_sNewVoice = threat.m_sSymbol;
					m_fNewFrom = now + 1.7;
					m_fNewTill = now + 4.7;
				}
				if (threat.m_iLevel == ISA_FC_Threat.MISSILE)
					missile = true;
				else if (threat.m_sSymbol == "U")
					newUnknown = true;
				else if (airborne)
					newAir = true;
				else
					newGround = true;
			}
			if (threat.m_iLevel == ISA_FC_Threat.MISSILE)
				launched = true;
			else if (threat.m_iLevel == ISA_FC_Threat.TRACK)
				holder = threat.m_sSymbol;
		}
		if (!launched || missile)
			ISA_FC_Threats.s_bLaunchSeen = false;
		if (missile)
		{
			audio.Play("rwr_launch");
			m_fLaunchAgain = now + 15;
		}
		else if (launched && !ISA_FC_Threats.s_bLaunchSeen && now >= m_fLaunchAgain)
		{
			audio.Play("rwr_relaunch");
			m_fLaunchAgain = now + 15;
		}
		if (newAir)
			audio.Play("rwr_new");
		else if (newGround)
			audio.Play("rwr_newg");
		else if (newUnknown)
			audio.Play("rwr_newu");
		else if (changed)
			audio.Play("rwr_status");
		// one radar's sound at a time. The launch warning has the headset to itself. A radar that holds us is
		// heard tracking; else the one the diamond was handed to; else, for a moment, one newly found
		int voice = -1;
		if (on && !launched)
		{
			if (!holder.IsEmpty())
				voice = VoiceOf(holder, true);
			else if (avionics && now < avionics.m_fHandoffTill)
			{
				int most = 16;
				if (avionics.m_bRwrPriority)
					most = 5;
				ISA_FC_Threat heard = ISA_FC_Threats.Diamond(avionics.m_iHandoff, most, avionics.m_bRwrUnknown);
				if (heard)
					voice = VoiceOf(heard.m_sSymbol, heard.m_iLevel == ISA_FC_Threat.TRACK);
			}
			else if (now >= m_fNewFrom && now < m_fNewTill)
				voice = VoiceOf(m_sNewVoice, false);
		}
		Voice(audio, voice);
	}

	//! One call for each programme of decoys, then how few are left
	protected void Decoys(float now)
	{
		ISA_FC_Loadout load = m_Plane.GetLoadout();
		if (!load)
			return;
		int left = load.m_iFlares + load.m_iChaff;
		if (m_iDecoys >= 0 && left < m_iDecoys)
		{
			if (left == 0)
				Say("out");
			else if (left <= 20 && m_iDecoys > 20)
				Say("low");
			else if (now - m_fDropped > 1.5)
				Say("chaffflare");
			m_fDropped = now;
		}
		m_iDecoys = left;
	}

	protected void Say(string words)
	{
		if (m_aSay.Find(words) >= 0)
			return;
		// the ground comes before anything else
		if (words == "pullup")
			m_aSay.InsertAt(words, 0);
		else if (m_aSay.Count() < 4)
			m_aSay.Insert(words);
	}

	protected void Speak(ISA_FC_Audio audio, float now)
	{
		if (m_aSay.IsEmpty() || now < m_fSpeakUntil)
			return;
		string words = m_aSay[0];
		m_aSay.RemoveOrdered(0);
		audio.Play(words);
		// how long each takes to say, and a short pause
		float lasts = 1.2;
		if (words == "altitude")
			lasts = 1.8;
		else if (words == "bingo")
			lasts = 1.5;
		else if (words == "counter" || words == "low" || words == "out")
			lasts = 0.7;
		m_fSpeakUntil = now + lasts;
	}

	//------------------------------------------------------------------------------------------------
	//! Above five g the sight greys from its edges inward; pushing hard turns it red
	protected void Vision(ISA_FC_State state, bool seated, float dt)
	{
		float g = state.m_fLoad;
		if (g > 5.2)
			m_fBlack += (g - 5.2) * 0.055 * dt;
		else
			m_fBlack -= 0.3 * dt;
		if (g < -1.5)
			m_fRed += (-1.5 - g) * 0.2 * dt;
		else
			m_fRed -= 0.35 * dt;
		m_fBlack = Math.Clamp(m_fBlack, 0, 0.85);
		m_fRed = Math.Clamp(m_fRed, 0, 0.6);

		m_aCommands.Clear();
		float strength = m_fBlack;
		int tint = 0;
		if (m_fRed > m_fBlack)
		{
			strength = m_fRed;
			tint = 0x700000;
		}
		if (seated && strength > 0.03 && m_wVision)
			Tunnel(strength, tint);
		CanvasWidget.Cast(m_wVision).SetDrawCommands(m_aCommands);
	}

	//! The whole view dims first; then the dark comes in from the edges with a wide soft border, to a small clear
	//! middle. Drawn as many thin bands, each a hair darker than the one inside it, so that no step shows
	protected void Tunnel(float strength, int tint)
	{
		float wide, high;
		m_wVision.GetScreenSize(wide, high);
		float cx = wide * 0.5;
		float cy = high * 0.5;
		float veil = strength * strength * 0.5;
		float edge = Math.Clamp(strength * 1.35, 0, 1);
		// in halves of the screen: 1 at the middle of an edge, 1.41 at a corner
		float inner = Math.Max(0.05, 1.45 - strength * 1.6);
		float outer = inner + 0.75;

		TriMeshDrawCommand middle = new TriMeshDrawCommand();
		middle.m_iColor = Shade(veil, tint);
		middle.m_Vertices = {cx, cy};
		middle.m_Indices = {};
		for (int i = 0; i <= SPOKES; i++)
		{
			float turn = Math.PI2 * i / SPOKES;
			middle.m_Vertices.Insert(cx + Math.Cos(turn) * inner * cx);
			middle.m_Vertices.Insert(cy + Math.Sin(turn) * inner * cy);
			if (i == 0)
				continue;
			middle.m_Indices.Insert(0);
			middle.m_Indices.Insert(i);
			middle.m_Indices.Insert(i + 1);
		}
		m_aCommands.Insert(middle);

		float step = (outer - inner) / BANDS;
		for (int band = 0; band <= BANDS; band++)
		{
			float from = inner + step * band;
			float to = from + step;
			float part = band + 0.5;
			part = Math.Clamp(part / BANDS, 0, 1);
			// the last one reaches past the corners
			if (band == BANDS)
				to = Math.Max(to, 1.7);
			Band(cx, cy, from, to, Shade(veil + (edge - veil) * part * part * (3 - 2 * part), tint));
		}
	}

	protected int Shade(float dark, int tint)
	{
		int alpha = Math.Clamp(dark * 255, 0, 255);
		return (alpha << 24) | tint;
	}

	protected void Band(float cx, float cy, float from, float to, int colour)
	{
		TriMeshDrawCommand band = new TriMeshDrawCommand();
		band.m_iColor = colour;
		band.m_Vertices = {};
		band.m_Indices = {};
		for (int i = 0; i <= SPOKES; i++)
		{
			float turn = Math.PI2 * i / SPOKES;
			float across = Math.Cos(turn);
			float down = Math.Sin(turn);
			band.m_Vertices.Insert(cx + across * from * cx);
			band.m_Vertices.Insert(cy + down * from * cy);
			band.m_Vertices.Insert(cx + across * to * cx);
			band.m_Vertices.Insert(cy + down * to * cy);
			if (i == 0)
				continue;
			int first = (i - 1) * 2;
			band.m_Indices.Insert(first);
			band.m_Indices.Insert(first + 1);
			band.m_Indices.Insert(first + 3);
			band.m_Indices.Insert(first);
			band.m_Indices.Insert(first + 3);
			band.m_Indices.Insert(first + 2);
		}
		m_aCommands.Insert(band);
	}

	//------------------------------------------------------------------------------------------------
	//! The view shakes with the buffet, the gun, the wheels and the afterburner lighting
	protected void Shake(ISA_FC_State state, ISA_FC_Inputs inputs, bool seated, float now)
	{
		bool lit = m_fBurnerSeen <= 0.05 && state.m_fAfterburner > 0.05;
		bool touched = !m_bGroundSeen && state.m_bOnGround && state.m_fSpeed > 30;
		float hit = m_fSink;
		m_fBurnerSeen = state.m_fAfterburner;
		m_bGroundSeen = state.m_bOnGround;
		m_fSink = Math.Max(0, -state.m_vVelocity[1]);
		if (!seated)
			return;
		if (lit)
			SCR_CameraShakeManagerComponent.AddCameraShake(0.25, 0.15, 0.03, 0.1, 0.4);
		if (touched)
		{
			float jolt = Math.Clamp(0.2 + hit * 0.15, 0.2, 0.9);
			SCR_CameraShakeManagerComponent.AddCameraShake(jolt, jolt * 0.6, 0.02, 0.05, 0.35);
		}
		if (now < m_fShakeNext)
			return;
		m_fShakeNext = now + 0.11;
		float shake = ISA_FC_Audio.Buffet(state, inputs) * 0.16;
		if (state.m_bOnGround)
			shake = ISA_FC_Math.Share(state.m_fSpeed, 5, 80) * 0.07;
		if (shake > 0.008)
			SCR_CameraShakeManagerComponent.AddCameraShake(shake, shake * 0.7, 0.03, 0.05, 0.08);
	}
}

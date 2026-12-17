//! What is seen of the engine and the air around one aircraft. Every machine makes its own from the state.
//! The particle files come from tools/gen_effects.py.

//! One particle effect hung on the aircraft, there only while it has something to show
class ISA_FC_Effect
{
	protected ResourceName m_sPath;
	protected vector m_vAt;
	protected ParticleEffectEntity m_Entity;
	void MoveEmitter(vector at)
	{
		if (vector.DistanceSq(at, m_vAt) < 0.000025)
			return;
		m_vAt = at;
		if (!m_Entity)
			return;
		vector transform[4];
		Math3D.MatrixIdentity4(transform);
		transform[3] = at;
		ISA_VC_Motion.SetLocal(m_Entity, transform);
	}

	protected float m_fStrength = -1;
	protected float m_fLength = -1;

	void ISA_FC_Effect(ResourceName path, vector at)
	{
		m_sPath = path;
		m_vAt = at;
	}

	//------------------------------------------------------------------------------------------------
	//! \param strength 0..1 how many and how large
	//! \param length stretches where the parts of the effect sit along it
	void Show(IEntity owner, float strength, float size = 1, float length = 1)
	{
		if (strength < 0.03)
		{
			Stop();
			return;
		}
		if (!m_Entity)
		{
			m_Entity = Spawn(owner, m_sPath, m_vAt);
			m_fStrength = -1;
			m_fLength = -1;
			if (!m_Entity)
				return;
		}
		if (Math.AbsFloat(strength - m_fStrength) < 0.03 && Math.AbsFloat(length - m_fLength) < 0.03)
			return;
		Particles particles = m_Entity.GetParticles();
		if (!particles)
			return;
		m_fStrength = strength;
		m_fLength = length;
		particles.MultParam(-1, EmitterParam.BIRTH_RATE, strength);
		particles.MultParam(-1, EmitterParam.SIZE, size);
		for (int i = 0; i < particles.GetNumEmitters(); i++)
		{
			vector offset;
			particles.GetParamOrig(i, EmitterParam.EMITOFFSET, offset);
			particles.SetParam(i, EmitterParam.EMITOFFSET, offset * length);
		}
	}

	void Stop()
	{
		if (!m_Entity)
			return;
		// what has already left it lives out its time
		m_Entity.SetDeleteWhenStopped(true);
		m_Entity.StopEmission();
		m_Entity = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Left in the world where it was made, not carried along: smoke that stays on the runway
	static ParticleEffectEntity SpawnLoose(BaseWorld world, ResourceName path, vector at)
	{
		ParticleEffectEntitySpawnParams params = new ParticleEffectEntitySpawnParams();
		params.TargetWorld = world;
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = at;
		ParticleEffectEntity spawned = ParticleEffectEntity.SpawnParticleEffect(path, params);
		if (spawned)
		{
			spawned.SetUseFrameEvent(true);
			spawned.SetDeleteWhenStopped(true);
		}
		return spawned;
	}

	//------------------------------------------------------------------------------------------------
	static ParticleEffectEntity Spawn(IEntity owner, ResourceName path, vector at)
	{
		ParticleEffectEntitySpawnParams params = new ParticleEffectEntitySpawnParams();
		params.Parent = owner;
		params.TargetWorld = owner.GetWorld();
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = at;
		ParticleEffectEntity spawned = ParticleEffectEntity.SpawnParticleEffect(path, params);
		if (spawned)
			spawned.SetUseFrameEvent(true);
		return spawned;
	}
}

class ISA_FC_Effects
{
	protected static const ResourceName FLAME = "{6C2F1A7E9B4DD100}Particles/Jet/ISA_FC_Burner.ptc";
	protected static const ResourceName DIAMONDS = "{6C2F1A7E9B4DD101}Particles/Jet/ISA_FC_Diamonds.ptc";
	protected static const ResourceName NOZZLE = "{6C2F1A7E9B4DD102}Particles/Jet/ISA_FC_Nozzle.ptc";
	protected static const ResourceName SMOKE = "{6C2F1A7E9B4DD103}Particles/Jet/ISA_FC_Smoke.ptc";
	protected static const ResourceName CONTRAIL = "{6C2F1A7E9B4DD104}Particles/Jet/ISA_FC_Contrail.ptc";
	protected static const ResourceName STARTPUFF = "{6C2F1A7E9B4DD105}Particles/Jet/ISA_FC_StartPuff.ptc";
	protected static const ResourceName VORTEX = "{6C2F1A7E9B4DD106}Particles/Jet/ISA_FC_Vortex.ptc";
	protected static const ResourceName STRAKE_LEFT = "{6C2F1A7E9B4DD107}Particles/Jet/ISA_FC_StrakeLeft.ptc";
	protected static const ResourceName STRAKE_RIGHT = "{6C2F1A7E9B4DD108}Particles/Jet/ISA_FC_StrakeRight.ptc";
	protected static const ResourceName CONE = "{6C2F1A7E9B4DD109}Particles/Jet/ISA_FC_Cone.ptc";
	protected static const ResourceName TYRE = "{6C2F1A7E9B4DD10A}Particles/Jet/ISA_FC_Tyre.ptc";
	protected static const ResourceName SPRAY = "{6C2F1A7E9B4DD10C}Particles/Jet/ISA_FC_Spray.ptc";
	protected static const float SPRAY_HIGH = 25;      // [m] above the sea the jet no longer whips it up

	protected static const float SEEN = 7000;        // [m] farther off only the contrail is made
	protected static const float SEEN_CONTRAIL = 40000;

	protected ref array<ref ISA_FC_Effect> m_aFlames = {};
	protected ref array<ref ISA_FC_Effect> m_aDiamonds = {};
	protected ref array<ref ISA_FC_Effect> m_aNozzles = {};
	protected ref array<ref ISA_FC_Effect> m_aSmoke = {};
	protected ref array<ref ISA_FC_Effect> m_aContrails = {};
	protected ref array<ref ISA_FC_Effect> m_aAll = {};
	protected ref ISA_FC_Effect m_TipLeft;
	protected ref ISA_FC_Effect m_TipRight;
	protected ref ISA_FC_Effect m_StrakeLeft;
	protected ref ISA_FC_Effect m_StrakeRight;
	protected ref ISA_FC_Effect m_Cone;
	protected ref array<vector> m_aNozzleAt = {};
	protected ref array<vector> m_aTyres = {};
	protected ParticleEffectEntity m_Spray;         // on the water under the aircraft
	protected float m_fSpray = -1;
	protected bool m_bSeen;
	protected ISA_FC_PartData m_SwingWing;
	protected float m_fTips;
	protected float m_fRoots;
	protected float m_fBodyCloud;
	protected float m_fLastCloudTime;
	protected bool m_bGround;
	protected ref array<float> m_aLastRpm = {};

	//------------------------------------------------------------------------------------------------
	void ISA_FC_Effects(ISA_FC_AircraftData data)
	{
		ISA_FC_FxData fx = data.m_Fx;
		ResourceName flame = FLAME;
		if (!fx.m_sFlame.IsEmpty())
			flame = fx.m_sFlame;
		ResourceName diamonds = DIAMONDS;
		if (!fx.m_sDiamonds.IsEmpty())
			diamonds = fx.m_sDiamonds;
		foreach (ISA_FC_Point point : fx.m_aNozzles)
		{
			vector at = point.m_vPosition;
			m_aNozzleAt.Insert(at);
			m_aLastRpm.Insert(0);
			m_aFlames.Insert(Make(flame, at));
			m_aDiamonds.Insert(Make(diamonds, at));
			m_aNozzles.Insert(Make(NOZZLE, at));
			m_aSmoke.Insert(Make(SMOKE, at - Vector(0, 0, 1.5)));
			m_aContrails.Insert(Make(CONTRAIL, at - Vector(0, 0, 9)));
		}
		if (data.m_Aero.m_bVariableSweep && data.m_aParts)
		{
			foreach (ISA_FC_PartData wing : data.m_aParts)
			{
				if (wing.m_fSweep != 0 && wing.m_vHinge[0] > 0)
				{
					m_SwingWing = wing;
					break;
				}
			}
		}
		vector tip = fx.m_vWingtip;
		m_TipRight = Make(VORTEX, tip);
		m_TipLeft = Make(VORTEX, Vector(-tip[0], tip[1], tip[2]));
		if (fx.m_bStrakes)
		{
			vector strake = fx.m_vStrake;
			m_StrakeRight = Make(STRAKE_RIGHT, strake);
			m_StrakeLeft = Make(STRAKE_LEFT, Vector(-strake[0], strake[1], strake[2]));
		}
		m_Cone = Make(CONE, fx.m_vBody);
		foreach (ISA_FC_Wheel wheel : data.m_Gear.m_aWheels)
		{
			if (wheel.m_bBrake)
				m_aTyres.Insert(wheel.m_vPosition);
		}
	}

	protected ISA_FC_Effect Make(ResourceName path, vector at)
	{
		ISA_FC_Effect made = new ISA_FC_Effect(path, at);
		m_aAll.Insert(made);
		return made;
	}

	void Stop()
	{
		foreach (ISA_FC_Effect effect : m_aAll)
		{
			effect.Stop();
		}
		StopSpray();
		m_bSeen = false;
	}

	protected void StopSpray()
	{
		if (!m_Spray)
			return;
		m_Spray.SetDeleteWhenStopped(true);
		m_Spray.StopEmission();
		m_Spray = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Very low over the sea the jet's wash and the shock under it throw up the water behind it
	protected void Spray(IEntity owner, ISA_FC_State state, float sea)
	{
		BaseWorld world = owner.GetWorld();
		vector at = state.m_vPosition;
		float strength = 0;
		if (world.IsOcean() && !state.m_bCrashed && !state.m_bOnGround)
		{
			float height = at[1] - sea;
			bool water = world.GetSurfaceY(at[0], at[2]) < sea - 0.5;
			if (water && height < SPRAY_HIGH)
				strength = (1 - ISA_FC_Math.Share(height, 4, SPRAY_HIGH)) * ISA_FC_Math.Share(state.m_fSpeed, 50, 140);
		}
		if (strength < 0.03)
		{
			StopSpray();
			return;
		}
		// a little behind it, on the water
		vector flat = Vector(state.m_vVelocity[0], 0, state.m_vVelocity[2]);
		if (flat.LengthSq() > 1)
			flat.Normalize();
		vector place = Vector(at[0], sea + 0.3, at[2]) - flat * 4;
		if (!m_Spray)
		{
			m_Spray = ISA_FC_Effect.SpawnLoose(world, SPRAY, place);
			m_fSpray = -1;
			if (!m_Spray)
				return;
			// it is moved by hand, and its puffs are left behind
			m_Spray.SetDeleteWhenStopped(false);
		}
		m_Spray.SetOrigin(place);
		m_Spray.Update();
		if (Math.AbsFloat(strength - m_fSpray) < 0.05)
			return;
		Particles particles = m_Spray.GetParticles();
		if (!particles)
			return;
		m_fSpray = strength;
		particles.MultParam(-1, EmitterParam.BIRTH_RATE, strength);
		particles.MultParam(-1, EmitterParam.SIZE, 0.6 + 0.6 * strength);
	}

	//------------------------------------------------------------------------------------------------
	void Update(IEntity owner, ISA_FC_State state, ISA_FC_AircraftData data)
	{
		if (System.IsConsoleApp())
			return;
		vector camera[4];
		owner.GetWorld().GetCurrentCamera(camera);
		float away = vector.Distance(camera[3], state.m_vPosition);
		float sea = ISA_FC_Sensor.SeaLevel(owner.GetWorld());
		float height = state.m_vPosition[1] - sea;

		// contrails: where the air is cold enough for the water of the exhaust to freeze
		float contrail = 0;
		if (away < SEEN_CONTRAIL && !state.m_bCrashed && state.m_eEngine == ISA_FC_EEngineState.RUNNING)
			contrail = ISA_FC_Math.Share(height, data.m_Fx.m_fContrailHeight, data.m_Fx.m_fContrailHeight + 400);
		for (int i = 0; i < m_aContrails.Count(); i++)
		{
			float strength = contrail;
			if (state.EngineAt(m_aNozzleAt[i][0]).m_eEngine != ISA_FC_EEngineState.RUNNING)
				strength = 0;
			m_aContrails[i].Show(owner, strength);
		}

		if (away > SEEN || state.m_bCrashed)
		{
			for (int i = 0; i < m_aAll.Count(); i++)
			{
				if (!m_aContrails.Contains(m_aAll[i]))
					m_aAll[i].Stop();
			}
			StopSpray();
			m_bSeen = false;
			return;
		}
		Spray(owner, state, sea);

		float idle = data.m_Engine.m_fIdleRpm;
		for (int n = 0; n < m_aFlames.Count(); n++)
		{
			ISA_FC_State channel = state.EngineAt(m_aNozzleAt[n][0]);
			float power = ISA_FC_Math.Share(channel.m_fRpm, idle, 1);
			float burner = channel.m_fAfterburner;
			float flame = 0;
			if (burner > 0.02)
				flame = 0.4 + 0.6 * burner;
			float diamonds = ISA_FC_Math.Share(burner, 0.35, 0.8);
			float glow = power * 0.7 + burner;
			float smoke = 0;
			if (burner < 0.02 && (!state.m_Twin || channel.m_eEngine == ISA_FC_EEngineState.RUNNING))
				smoke = ISA_FC_Math.Share(power, 0.55, 1);
			if (m_bSeen && channel.m_eEngine == ISA_FC_EEngineState.STARTING && m_aLastRpm[n] < 0.2 && channel.m_fRpm >= 0.2)
				ISA_FC_Effect.Spawn(owner, STARTPUFF, m_aNozzleAt[n]);
			m_aLastRpm[n] = channel.m_fRpm;
			m_aFlames[n].Show(owner, flame, 0.65 + 0.35 * burner, 0.45 + 0.55 * burner);
			m_aDiamonds[n].Show(owner, diamonds, 0.7 + 0.3 * burner, 0.8 + 0.2 * burner);
			m_aNozzles[n].Show(owner, Math.Min(1, glow));
			m_aSmoke[n].Show(owner, smoke);
		}

		// ---- water squeezed out of the air where its pressure drops. Rain makes the air wetter, height drier
		float wet = 1 + 0.5 * Rain(owner);
		wet *= 1 - ISA_FC_Math.Share(height, 2500, 7000);
		float alpha = state.m_fAlpha * Math.RAD2DEG;
		float tips = 0;
		float strakes = 0;
		float cone = 0;
		if (!state.m_bOnGround && state.m_fSpeed > 80)
		{
			tips = Math.Max(ISA_FC_Math.Share(state.m_fLoad * wet, 3.8, 6.5), ISA_FC_Math.Share(alpha * wet, 13, 22));
			strakes = ISA_FC_Math.Share(state.m_fLoad * wet, 4.8, 8) * ISA_FC_Math.Share(alpha, 8, 15);
			// the cone that stands round the aircraft close below the speed of sound
			cone = ISA_FC_Math.Share(state.m_fMach, 0.92, 0.95) * (1 - ISA_FC_Math.Share(state.m_fMach, 0.99, 1.03))
				* ISA_FC_Math.Share(wet, 0.55, 1);
		}
		float cloudTime = ISA_FC_Sensor.Now();
		float response = 1;
		if (m_bSeen)
			response = 1 - Math.Pow(2.71828183, -7 * Math.Max(0, cloudTime - m_fLastCloudTime));
		m_fLastCloudTime = cloudTime;
		m_fTips = Math.Lerp(m_fTips, tips, response);
		m_fRoots = Math.Lerp(m_fRoots, strakes, response);
		m_fBodyCloud = Math.Lerp(m_fBodyCloud, cone, response);
		tips = m_fTips;
		strakes = m_fRoots;
		cone = m_fBodyCloud;
		if (m_SwingWing && tips >= 0.03)
		{
			vector pivot = m_SwingWing.m_vHinge;
			vector arm = data.m_Fx.m_vWingtip - pivot;
			float angle = state.m_fSweep * m_SwingWing.m_fSweep * Math.DEG2RAD;
			float cosA = Math.Cos(angle);
			float sinA = Math.Sin(angle);
			vector tip = pivot + Vector(arm[0] * cosA + arm[2] * sinA, arm[1], arm[2] * cosA - arm[0] * sinA);
			m_TipRight.MoveEmitter(tip);
			m_TipLeft.MoveEmitter(Vector(-tip[0], tip[1], tip[2]));
		}
		m_TipLeft.Show(owner, tips, 0.6 + 0.4 * tips);
		m_TipRight.Show(owner, tips, 0.6 + 0.4 * tips);
		if (m_StrakeLeft)
		{
			m_StrakeLeft.Show(owner, strakes, 0.5 + 0.5 * strakes);
			m_StrakeRight.Show(owner, strakes, 0.5 + 0.5 * strakes);
		}
		m_Cone.Show(owner, cone, 0.7 + 0.3 * cone);

		if (m_bSeen)
		{
			// touchdown: the still tyres are dragged up to speed on the runway and leave their smoke there
			if (!m_bGround && state.m_bOnGround && state.m_fSpeed > 30)
			{
				foreach (vector tyre : m_aTyres)
				{
					ISA_FC_Effect.SpawnLoose(owner.GetWorld(), TYRE, owner.CoordToParent(tyre));
				}
			}
		}
		m_bSeen = true;
		m_bGround = state.m_bOnGround;
	}

	//------------------------------------------------------------------------------------------------
	protected float Rain(IEntity owner)
	{
		return ISA_VC_Environment.Rain(owner.GetWorld());
	}
}

//! The flares and chaff seen leaving an aircraft, on every machine that draws: each flare a burning ball moved here,
//! falling and slowing in the air, its smoke left behind; the chaff a puff left where it burst
class ISA_FC_Flares
{
	protected static const ResourceName FLARE = "{6C2F1A7E9B4DD112}Particles/Jet/ISA_FC_Flare.ptc";
	protected static const ResourceName CHAFF = "{6C2F1A7E9B4DD113}Particles/Jet/ISA_FC_Chaff.ptc";
	protected static const float BURN = 4.5;      // [s]
	protected static const float DRAG = 0.9;      // [1/s] how fast it loses its speed through the air

	protected static ref array<ParticleEffectEntity> s_aEffects = {};
	protected static ref array<vector> s_aPlaces = {};
	protected static ref array<vector> s_aSpeeds = {};
	protected static ref array<float> s_aAges = {};
	protected static float s_fLast;
	protected static bool s_bTicking;

	//! \param flares, bundles how many left the aircraft
	static void Drop(IEntity aircraft, vector velocity, int flares, int bundles)
	{
		if (System.IsConsoleApp() || !aircraft)
			return;
		vector mat[4];
		aircraft.GetWorldTransform(mat);
		BaseWorld world = aircraft.GetWorld();
		// the dispensers sit under the rear fuselage, firing down and out to either side
		vector rear = mat[3] - mat[2] * 5 - mat[1] * 0.8;
		for (int i = 0; i < flares; i++)
		{
			float side = 1;
			if (Math.RandomFloat01() < 0.5)
				side = -1;
			vector away = mat[0] * side * Math.RandomFloat(12, 22) - mat[1] * Math.RandomFloat(18, 28);
			vector place = rear + mat[0] * side * 0.6;
			vector put[4];
			Way(velocity + away, place, put);
			ParticleEffectEntitySpawnParams params = new ParticleEffectEntitySpawnParams();
			params.TargetWorld = world;
			params.TransformMode = ETransformMode.WORLD;
			for (int k = 0; k < 4; k++)
				params.Transform[k] = put[k];
			ParticleEffectEntity effect = ParticleEffectEntity.SpawnParticleEffect(FLARE, params);
			if (!effect)
				continue;
			effect.SetUseFrameEvent(true);
			s_aEffects.Insert(effect);
			s_aPlaces.Insert(place);
			s_aSpeeds.Insert(velocity + away);
			s_aAges.Insert(0);
		}
		for (int j = 0; j < bundles; j++)
			ISA_FC_Effect.SpawnLoose(world, CHAFF, rear - mat[1] * 2);
		if (!s_bTicking && !s_aEffects.IsEmpty())
		{
			s_bTicking = true;
			s_fLast = ISA_FC_Sensor.Now();
			GetGame().GetCallqueue().CallLater(Tick, 0, true);
		}
	}

	//! A frame at place with its z along way
	protected static void Way(vector way, vector place, out vector mat[4])
	{
		vector forward = way.Normalized();
		if (forward.LengthSq() < 0.5)
			forward = vector.Forward;
		vector right = ISA_FC_Math.Cross(vector.Up, forward);
		if (right.LengthSq() < 0.001)
			right = vector.Right;
		right.Normalize();
		mat[0] = right;
		mat[1] = ISA_FC_Math.Cross(forward, right);
		mat[2] = forward;
		mat[3] = place;
	}

	protected static void Tick()
	{
		float now = ISA_FC_Sensor.Now();
		float dt = Math.Clamp(now - s_fLast, 0, 0.1);
		s_fLast = now;
		for (int i = s_aEffects.Count() - 1; i >= 0; i--)
		{
			ParticleEffectEntity effect = s_aEffects[i];
			float age = s_aAges[i] + dt;
			if (!effect || age > BURN)
			{
				if (effect)
				{
					effect.SetDeleteWhenStopped(true);
					effect.StopEmission();
				}
				s_aEffects.Remove(i);
				s_aPlaces.Remove(i);
				s_aSpeeds.Remove(i);
				s_aAges.Remove(i);
				continue;
			}
			vector speed = s_aSpeeds[i] * Math.Pow(2.718282, -DRAG * dt) - vector.Up * 9.81 * dt;
			vector place = s_aPlaces[i] + speed * dt;
			s_aSpeeds[i] = speed;
			s_aPlaces[i] = place;
			s_aAges[i] = age;
			vector mat[4];
			Way(speed, place, mat);
			effect.SetWorldTransform(mat);
			effect.Update();
		}
		if (s_aEffects.IsEmpty())
		{
			s_bTicking = false;
			GetGame().GetCallqueue().Remove(Tick);
		}
	}
}

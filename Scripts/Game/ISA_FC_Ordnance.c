//! Everything that has left an aircraft: missiles, bombs and gun rounds. The server's copies decide what is hit,
//! every other machine flies its own copies to be seen.

class ISA_FC_Shot
{
	int m_iSerial;
	ref ISA_FC_WeaponData m_Weapon;    // null for a gun round
	ref ISA_FC_AmmoData m_Ammo;        // null for all else
	bool m_bAuthority;
	IEntity m_Shooter;
	IEntity m_Pilot;
	vector m_vPosition;
	vector m_vVelocity;
	float m_fTime;
	float m_fDelay;                    // gun round: waiting for its turn at the muzzle
	RplId m_Target = RplId.Invalid();
	vector m_vAim;                     // where the target is thought to be
	vector m_vAimVelocity;
	bool m_bHasAim;
	bool m_bActive;                    // radar missile, AARGM: on its own radar
	bool m_bDrifted;                   // HARM: its radar went quiet and it flies on from memory
	bool m_bDone;
	IEntity m_Body;                    // what is seen of it
	ParticleEffectEntity m_Flame;      // behind a missile while its motor burns: its flame and smoke trail
	float m_fPlume = -1;               // how much smoke it is set to give
	bool m_bWingsOut;                  // the model has been changed for the one with the wings out
	int m_iCode;                       // laser code it was set to
}

class ISA_FC_Ordnance
{
	protected static const float STEP = 0.0166;
	protected static const float GUN_LIFE = 5;          // [s]
	protected static const float BOMB_LIFE = 90;        // [s]
	protected static const float PITBULL_NOTCH = 30;    // [m/s]
	protected static const float WINGS_OUT = 0.6;       // [s] after release the folded wings spring out
	protected static const float HEARD_NEAR = 5000;     // [m] HARM fired at a point: radars this close to it
	protected static const ResourceName TRACER = "{D807332FCA58B894}Assets/Weapons/Ammo/Tracers/Tracer_red.xob";
	protected static const ResourceName CHARGE = "{D6EF54367CECE1D9}Prefabs/Weapons/Explosives/Mine_TM62M/Mine_TM62M.et";
	protected static const ResourceName BLAST = "{79ED2EDBC38185AB}Particles/Logistics/Explosion/TNT/Explosion_TNT_Large.ptc";
	// flame and smoke of a missile's motor, after the naval mod's rocket trail (tools/gen_effects.py)
	protected static const ResourceName PLUME = "{6C2F1A7E9B4DD10B}Particles/Jet/ISA_FC_Missile.ptc";
	protected static const float SUSTAIN_SMOKE = 0.45;  // the sustainer gives this share of the booster's smoke

	protected static ref array<ref ISA_FC_Shot> s_aShots = {};
	protected static bool s_bTicking;
	protected static float s_fLast;
	protected static int s_iSerial;
	protected static ref Resource s_Tracer;

	static int NextSerial()
	{
		s_iSerial++;
		return s_iSerial;
	}

	//------------------------------------------------------------------------------------------------
	//! How the drag of a body rises through the speed of sound, as a factor on the slow value
	static float MachFactor(float mach)
	{
		if (mach < 0.85)
			return 1;
		if (mach < 1.15)
			return 1 + (mach - 0.85) / 0.3 * 1.1;
		return 1.4 + 0.7 / (1 + (mach - 1.15) * 0.8);
	}

	//! Deceleration by drag of a missile or bomb [m/s2]
	//! \param height world height [m]
	static float DragOf(ISA_FC_WeaponData weapon, float speed, float height, float mass)
	{
		float density, sound, pressure, temperature;
		ISA_FC_Math.Air(ISA_FC_Math.AboveSea(height), density, sound, pressure, temperature);
		float area = 0.785 * weapon.m_fDiameter * weapon.m_fDiameter;
		// part of the body's drag is skin friction, more of it in thin air
		float coefficient = weapon.m_fDragCoefficient * (0.6 + 0.4 * ISA_FC_Math.Friction(density, temperature));
		return 0.5 * density * speed * speed * area * coefficient * MachFactor(speed / sound) / Math.Max(1, mass);
	}

	//! Thrust and mass of a missile at a time after launch
	static void Motor(ISA_FC_WeaponData weapon, float time, out float thrust, out float mass)
	{
		thrust = 0;
		float impulse = weapon.m_fBoostThrust * weapon.m_fBoostTime + weapon.m_fSustainThrust * weapon.m_fSustainTime;
		float burnt = 0;
		if (time < weapon.m_fBoostTime)
		{
			thrust = weapon.m_fBoostThrust;
			burnt = weapon.m_fBoostThrust * time;
		}
		else
		{
			float since = time - weapon.m_fBoostTime;
			if (since < weapon.m_fSustainTime)
				thrust = weapon.m_fSustainThrust;
			burnt = weapon.m_fBoostThrust * weapon.m_fBoostTime + weapon.m_fSustainThrust * Math.Min(since, weapon.m_fSustainTime);
		}
		mass = weapon.m_fMass;
		if (impulse > 0)
			mass -= weapon.m_fPropellant * burnt / impulse;
	}

	//! The climb a lofting missile puts on top of its line to the target [rad]. By the situation: none for one that does
	//! not loft or a near target, more the farther it is, less the higher the missile already is
	static float Loft(ISA_FC_WeaponData weapon, float flat, float height)
	{
		float start, most, ceiling;
		if (weapon.m_eKind == ISA_FC_EWeapon.RADAR_MISSILE)
		{
			start = 12000;
			most = 30;
			ceiling = 18000;
		}
		else if (weapon.m_eKind == ISA_FC_EWeapon.HARM)
		{
			start = 20000;
			most = 45;
			ceiling = 24000;
		}
		else
			return 0;
		float share = Math.Clamp((flat - start) / (start * 3), 0, 1) * Math.Clamp((ceiling - height) / 6000, 0, 1);
		return share * most * Math.DEG2RAD;
	}

	//! Slower than this with the motor out it can reach nothing any more [m/s]
	static float Slowest(ISA_FC_WeaponData weapon)
	{
		if (weapon.IsAirToAir())
			return 220;
		return 130;
	}

	//! One flight in the upright plane through launcher and target, flown as Fly flies it
	//! \return true if it gets there
	protected static bool Gets(ISA_FC_WeaponData weapon, float height, float speed, float targetHeight, float theirs, float distance)
	{
		float step = 0.5;
		float along = 0;
		float up = height;
		float path = 0;
		float target = distance;
		float area = 0.785 * weapon.m_fDiameter * weapon.m_fDiameter;
		for (float time = 0; time < weapon.m_fBattery; time += step)
		{
			float dx = target - along;
			float dy = targetHeight - up;
			float left = Math.Sqrt(dx * dx + dy * dy);
			if (left <= Math.Max(100, speed * step * 1.2))
				return true;
			if (dx <= 0)
				return left < 600;
			float thrust, mass;
			Motor(weapon, time, thrust, mass);
			thrust *= ISA_FC_Math.Nozzle(ISA_FC_Math.AboveSea(up));
			float density, sound;
			ISA_FC_Math.Atmosphere(ISA_FC_Math.AboveSea(up), density, sound);
			float pressure = 0.5 * density * speed * speed;
			float wanted = Math.Min(Math.Atan2(dy, dx) + Loft(weapon, dx, ISA_FC_Math.AboveSea(up)), 50 * Math.DEG2RAD);
			float most = Math.Min(weapon.m_fMaxG * ISA_FC_Math.GRAVITY, pressure * area * 14 / mass) / Math.Max(1, speed);
			float turn = Math.Clamp(wanted - path, -most * step, most * step);
			float asked = Math.AbsFloat(turn / step * speed + ISA_FC_Math.GRAVITY * Math.Cos(path));
			float induced = 0.05 * (asked * mass) * (asked * mass) / Math.Max(1, pressure * area) / mass;
			speed += (thrust / mass - DragOf(weapon, speed, up, mass) - induced - ISA_FC_Math.GRAVITY * Math.Sin(path)) * step;
			speed = Math.Max(1, speed);
			path += turn;
			along += speed * Math.Cos(path) * step;
			up += speed * Math.Sin(path) * step;
			target -= theirs * step;
			if (time > weapon.m_fBoostTime + weapon.m_fSustainTime + 3 && speed < Slowest(weapon))
				return false;
			if (up < targetHeight - 300 && dx > 1000)
				return false;
		}
		return false;
	}

	//! \param speed of the launcher toward the target, \param theirs speed of the target toward the launcher
	//! \return from how far off it can be let go and still get there [m]
	static float MaxRange(ISA_FC_WeaponData weapon, float height, float speed, float targetHeight, float theirs)
	{
		float low = 500;
		float high = 400000;
		for (int i = 0; i < 11; i++)
		{
			float middle = (low + high) * 0.5;
			if (Gets(weapon, height, Math.Max(50, speed), targetHeight, theirs, middle))
				low = middle;
			else
				high = middle;
		}
		float rise = targetHeight - height;
		return Math.Sqrt(low * low + rise * rise);
	}

	//! How long from now until the seeker of a radar missile comes on, and until it meets the target.
	//! -1 where it does not get that far
	//! \param since time after launch, \param theirs speed of the target toward the missile
	static void Predict(ISA_FC_WeaponData weapon, float since, float speed, float range, float theirs, float height,
		out float toActive, out float toImpact)
	{
		toActive = -1;
		toImpact = -1;
		float time = 0;
		while (since + time < weapon.m_fBattery)
		{
			if (toActive < 0 && range <= weapon.m_fSeekerRange)
				toActive = time;
			if (range <= 0)
			{
				toImpact = time;
				return;
			}
			float thrust, mass;
			Motor(weapon, since + time, thrust, mass);
			thrust *= ISA_FC_Math.Nozzle(ISA_FC_Math.AboveSea(height));
			speed = Math.Max(100, speed + (thrust / mass - DragOf(weapon, speed, height, mass)) * 0.25);
			range -= (speed + theirs) * 0.25;
			time += 0.25;
		}
	}

	//! Missiles homing on this one with their own radar
	static void Homing(RplId target, notnull array<ISA_FC_Shot> found)
	{
		found.Clear();
		if (target == RplId.Invalid())
			return;
		foreach (ISA_FC_Shot shot : s_aShots)
		{
			if (shot.m_bActive && !shot.m_bDone && shot.m_Target == target && shot.m_Weapon
				&& shot.m_Weapon.m_eKind == ISA_FC_EWeapon.RADAR_MISSILE)
				found.Insert(shot);
		}
	}

	//! The radar missiles of this aircraft still flying toward a target
	static void Flying(IEntity shooter, notnull array<ISA_FC_Shot> found)
	{
		found.Clear();
		foreach (ISA_FC_Shot shot : s_aShots)
		{
			if (shot.m_Shooter == shooter && !shot.m_bDone && shot.m_bHasAim && shot.m_Weapon
				&& shot.m_Weapon.m_eKind == ISA_FC_EWeapon.RADAR_MISSILE && shot.m_Target != RplId.Invalid())
				found.Insert(shot);
		}
	}

	//! One step of a free fall with drag: bombs and gun rounds, and the sights that foretell them
	static void Fall(ISA_FC_WeaponData weapon, ISA_FC_AmmoData ammo, inout vector position, inout vector velocity, float dt)
	{
		float speed = velocity.Length();
		float slow = 0;
		if (weapon)
		{
			slow = DragOf(weapon, speed, position[1], weapon.m_fMass);
		}
		else if (ammo)
		{
			float density, sound;
			ISA_FC_Math.Atmosphere(ISA_FC_Math.AboveSea(position[1]), density, sound);
			slow = ammo.m_fDrag * speed * speed * density / ISA_FC_Math.SEA_DENSITY;
		}
		vector change = Vector(0, -ISA_FC_Math.GRAVITY, 0);
		if (speed > 1)
			change = change - velocity * (slow / speed);
		position = position + velocity * dt + change * (0.5 * dt * dt);
		velocity = velocity + change * dt;
	}

	//! Where something let go now would come down. \return false if not within the time
	static bool Impact(BaseWorld world, ISA_FC_WeaponData weapon, ISA_FC_AmmoData ammo, vector position, vector velocity,
		float longest, out vector point, out float time)
	{
		float dt = 0.1;
		if (ammo)
			dt = 0.05;
		time = 0;
		while (time < longest)
		{
			vector before = position;
			Fall(weapon, ammo, position, velocity, dt);
			time += dt;
			float surface = ISA_FC_Sensor.Surface(world, position);
			if (position[1] <= surface)
			{
				float above = before[1] - ISA_FC_Sensor.Surface(world, before);
				float share = above / Math.Max(0.01, above + surface - position[1]);
				point = before + (position - before) * Math.Clamp(share, 0, 1);
				time -= dt * (1 - share);
				return true;
			}
		}
		point = position;
		return false;
	}

	//------------------------------------------------------------------------------------------------
	static void Add(ISA_FC_Shot shot)
	{
		if (shot.m_Target != RplId.Invalid())
		{
			IEntity target = ISA_FC_Sensor.EntityOf(shot.m_Target);
			if (target)
			{
				shot.m_vAim = ISA_FC_Sensor.CentreOf(target);
				shot.m_vAimVelocity = ISA_FC_Sensor.VelocityOf(target);
				shot.m_bHasAim = true;
			}
		}
		s_aShots.Insert(shot);
		if (s_bTicking)
			return;
		s_bTicking = true;
		s_fLast = ISA_FC_Sensor.Now();
		GetGame().GetCallqueue().CallLater(Tick, 0, true);
	}

	//! A copy on another machine: the server has seen it burst
	static void Remove(int serial)
	{
		foreach (ISA_FC_Shot shot : s_aShots)
		{
			if (shot.m_iSerial == serial)
				Finish(shot);
		}
	}

	//! A decoy has been dropped by `aircraft`: server only
	static void Decoy(IEntity aircraft, vector flare, vector flareVelocity, bool hasFlare, bool hasChaff)
	{
		RplId id = ISA_FC_Sensor.IdOf(aircraft);
		foreach (ISA_FC_Shot shot : s_aShots)
		{
			if (!shot.m_bAuthority || !shot.m_Weapon || shot.m_Target != id || shot.m_bDone)
				continue;
			vector way = ISA_FC_Sensor.CentreOf(aircraft) - shot.m_vPosition;
			if (way.Length() > 6000)
				continue;
			float chance = 0;
			if (shot.m_Weapon.m_eKind == ISA_FC_EWeapon.IR_MISSILE && hasFlare)
			{
				chance = (1 - shot.m_Weapon.m_fDecoyResistance) * 0.5;
				ISA_FC_AircraftComponent plane = ISA_FC_AircraftComponent.Cast(aircraft.FindComponent(ISA_FC_AircraftComponent));
				// an engine in afterburner outshines the flares
				if (plane && plane.GetState().m_fAfterburner > 0.05)
					chance *= 0.3;
			}
			else if (shot.m_Weapon.m_eKind == ISA_FC_EWeapon.RADAR_MISSILE && hasChaff && shot.m_bActive)
			{
				chance = (1 - shot.m_Weapon.m_fDecoyResistance) * 0.15;
				// chaff works on a target crossing the sight line
				float radial = Math.AbsFloat(vector.Dot(ISA_FC_Sensor.VelocityOf(aircraft), way.Normalized()));
				if (radial < 80)
					chance *= 3;
			}
			if (Math.RandomFloat01() >= chance)
				continue;
			// gone after the decoy
			shot.m_Target = RplId.Invalid();
			shot.m_vAim = flare;
			shot.m_vAimVelocity = flareVelocity;
		}
	}

	protected static void Tick()
	{
		float now = ISA_FC_Sensor.Now();
		float dt = Math.Clamp(now - s_fLast, 0, 0.1);
		s_fLast = now;
		BaseWorld world = GetGame().GetWorld();
		for (int i = s_aShots.Count() - 1; i >= 0; i--)
		{
			ISA_FC_Shot shot = s_aShots[i];
			float left = dt;
			while (left > 0.0001 && !shot.m_bDone)
			{
				float step = Math.Min(left, STEP);
				left -= step;
				Advance(world, shot, step);
			}
			if (shot.m_bDone)
				s_aShots.Remove(i);
			else if (shot.m_fDelay <= 0)
				Show(world, shot);
		}
		if (s_aShots.IsEmpty())
		{
			s_bTicking = false;
			GetGame().GetCallqueue().Remove(Tick);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void Advance(BaseWorld world, ISA_FC_Shot shot, float dt)
	{
		if (shot.m_fDelay > 0)
		{
			shot.m_fDelay -= dt;
			return;
		}
		vector before = shot.m_vPosition;
		shot.m_fTime += dt;
		float life = BOMB_LIFE;
		if (shot.m_Ammo)
			life = GUN_LIFE;
		else if (shot.m_Weapon.m_eKind != ISA_FC_EWeapon.BOMB)
			life = shot.m_Weapon.m_fBattery;

		if (shot.m_Ammo || shot.m_Weapon.m_eKind == ISA_FC_EWeapon.BOMB)
		{
			Fall(shot.m_Weapon, shot.m_Ammo, shot.m_vPosition, shot.m_vVelocity, dt);
			if (shot.m_Weapon && shot.m_fTime > shot.m_Weapon.m_fGuideDelay)
			{
				if (shot.m_Weapon.m_eSeeker == ISA_FC_ESeeker.LASER)
					Paveway(world, shot, dt);
				else if (shot.m_Weapon.m_bGps && shot.m_bHasAim)
					Glide(shot, dt);
			}
		}
		else
			Fly(world, shot, dt);

		// a proximity fuze: the closest the two come during this step
		if (shot.m_Weapon && shot.m_Weapon.m_fFuze > 0 && shot.m_bHasAim && shot.m_Target != RplId.Invalid()
			&& shot.m_fTime > shot.m_Weapon.m_fArmTime)
		{
			vector then = before - (shot.m_vAim - shot.m_vAimVelocity * dt);
			vector change = (shot.m_vPosition - shot.m_vAim) - then;
			float share = 0;
			if (change.LengthSq() > 0.0001)
				share = Math.Clamp(-vector.Dot(then, change) / change.LengthSq(), 0, 1);
			if ((then + change * share).Length() < shot.m_Weapon.m_fFuze && share < 1)
			{
				Burst(world, shot, before + (shot.m_vPosition - before) * share, null);
				return;
			}
		}

		TraceParam trace = new TraceParam();
		trace.Start = before;
		trace.End = shot.m_vPosition;
		trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		trace.LayerMask = EPhysicsLayerPresets.Projectile;
		array<IEntity> exclude = {};
		if (shot.m_Shooter)
			exclude.Insert(shot.m_Shooter);
		if (shot.m_Pilot)
			exclude.Insert(shot.m_Pilot);
		trace.ExcludeArray = exclude;
		float met = world.TraceMove(trace, null);
		if (met < 1)
		{
			Burst(world, shot, before + (shot.m_vPosition - before) * met, trace.TraceEnt);
			return;
		}
		float surface = ISA_FC_Sensor.Surface(world, shot.m_vPosition);
		if (shot.m_vPosition[1] < surface)
		{
			vector point = shot.m_vPosition;
			point[1] = surface;
			Burst(world, shot, point, null);
			return;
		}
		if (shot.m_fTime > life)
		{
			if (shot.m_Weapon && shot.m_Weapon.m_eKind != ISA_FC_EWeapon.BOMB)
				Burst(world, shot, shot.m_vPosition, null);
			else
				Finish(shot);
		}
	}

	//! A laser guided bomb steers for the spot its seeker sees, and falls on without one
	protected static void Paveway(BaseWorld world, ISA_FC_Shot shot, float dt)
	{
		ISA_FC_WeaponData weapon = shot.m_Weapon;
		ISA_FC_Laser spots = ISA_FC_Laser.s_Server;
		if (!shot.m_bAuthority)
			spots = ISA_FC_Laser.s_Heard;
		spots.Prune();

		// the one it was following, else the one nearest the middle of its view
		ISA_FC_Spot found;
		if (shot.m_bHasAim)
			found = spots.Near(shot.m_vAim, 150, shot.m_iCode);
		if (found && !InSight(world, shot, found.m_vPosition))
			found = null;
		if (!found)
		{
			float best = -1;
			vector ahead = shot.m_vVelocity.Normalized();
			foreach (ISA_FC_Spot spot : spots.m_aSpots)
			{
				vector way = spot.m_vPosition - shot.m_vPosition;
				if (spot.m_iCode != shot.m_iCode || way.Length() > weapon.m_fSeekerRange)
					continue;
				float on = vector.Dot(way.Normalized(), ahead);
				if (on <= best || !InSight(world, shot, spot.m_vPosition))
					continue;
				best = on;
				found = spot;
			}
		}
		if (!found)
			return;
		shot.m_vAim = found.m_vPosition;
		shot.m_vAimVelocity = vector.Zero;
		if (weapon.m_bLead)
			shot.m_vAimVelocity = found.m_vVelocity;
		shot.m_bHasAim = true;
		Glide(shot, dt);
	}

	//! A guided bomb bends its fall toward the point it knows
	protected static void Glide(ISA_FC_Shot shot, float dt)
	{
		float speed = Math.Max(1, shot.m_vVelocity.Length());
		vector ahead = shot.m_vVelocity * (1 / speed);
		vector way = shot.m_vAim - shot.m_vPosition;
		float range = Math.Max(1, way.Length());
		vector sight = way * (1 / range);
		vector relative = shot.m_vAimVelocity - shot.m_vVelocity;
		float closing = Math.Max(50, -vector.Dot(sight, relative));
		vector turning = ISA_FC_Math.Cross(way, relative) * (1 / (range * range));
		vector steer = ISA_FC_Math.Cross(turning, sight) * (shot.m_Weapon.m_fNavGain * closing);
		steer = steer + vector.Up * ISA_FC_Math.GRAVITY;
		steer = steer - ahead * vector.Dot(steer, ahead);
		float most = shot.m_Weapon.m_fMaxG * ISA_FC_Math.GRAVITY;
		float asked = steer.Length();
		if (asked > most)
			steer = steer * (most / asked);
		shot.m_vPosition = shot.m_vPosition + steer * (0.5 * dt * dt);
		shot.m_vVelocity = shot.m_vVelocity + steer * dt;
	}

	//! A missile: motor, drag, gravity and proportional navigation toward what it knows of the target
	protected static void Fly(BaseWorld world, ISA_FC_Shot shot, float dt)
	{
		ISA_FC_WeaponData weapon = shot.m_Weapon;
		float speed = Math.Max(1, shot.m_vVelocity.Length());
		vector ahead = shot.m_vVelocity * (1 / speed);

		float thrust, mass;
		Motor(weapon, shot.m_fTime, thrust, mass);
		thrust *= ISA_FC_Math.Nozzle(ISA_FC_Math.AboveSea(shot.m_vPosition[1]));
		float density, sound;
		ISA_FC_Math.Atmosphere(ISA_FC_Math.AboveSea(shot.m_vPosition[1]), density, sound);
		float area = 0.785 * weapon.m_fDiameter * weapon.m_fDiameter;
		float pressure = 0.5 * density * speed * speed;

		Seek(world, shot, dt);

		vector steer = vector.Zero;
		if (shot.m_bHasAim && shot.m_fTime > weapon.m_fGuideDelay)
		{
			vector aim = shot.m_vAim;
			vector way = aim - shot.m_vPosition;
			float range = Math.Max(1, way.Length());
			vector sight = way * (1 / range);
			vector relative = shot.m_vAimVelocity - shot.m_vVelocity;
			float closing = Math.Max(100, -vector.Dot(sight, relative));
			vector turning = ISA_FC_Math.Cross(way, relative) * (1 / (range * range));
			steer = ISA_FC_Math.Cross(turning, sight) * (weapon.m_fNavGain * closing);
			// a far target: climb first into the thinner air, the homing starts as it comes down
			float flat = Math.Sqrt(way[0] * way[0] + way[2] * way[2]);
			float loft = Loft(weapon, flat, ISA_FC_Math.AboveSea(shot.m_vPosition[1]));
			if (loft > 0)
			{
				float climb = Math.Min(Math.Atan2(way[1], flat) + loft, 50 * Math.DEG2RAD);
				vector level = Vector(way[0], 0, way[2]) * (1 / Math.Max(1, flat));
				vector wanted = level * Math.Cos(climb) + vector.Up * Math.Sin(climb);
				steer = wanted * (speed / 3);
				steer = steer - ahead * vector.Dot(steer, ahead);
			}
			steer = steer + vector.Up * ISA_FC_Math.GRAVITY;
			steer = steer - ahead * vector.Dot(steer, ahead);
		}

		// no more than structure and airflow give
		float most = Math.Min(weapon.m_fMaxG * ISA_FC_Math.GRAVITY, pressure * area * 14 / mass);
		float asked = steer.Length();
		if (asked > most && asked > 0)
		{
			steer = steer * (most / asked);
			asked = most;
		}

		float induced = 0;
		if (pressure > 100)
			induced = 0.05 * (asked * mass) * (asked * mass) / (pressure * area) / mass;
		float along = thrust / mass - DragOf(weapon, speed, shot.m_vPosition[1], mass) - induced;
		vector change = ahead * along + steer + Vector(0, -ISA_FC_Math.GRAVITY, 0);
		shot.m_vPosition = shot.m_vPosition + shot.m_vVelocity * dt + change * (0.5 * dt * dt);
		shot.m_vVelocity = shot.m_vVelocity + change * dt;

		// spent and slow, it can reach nothing any more
		if (shot.m_fTime > weapon.m_fBoostTime + weapon.m_fSustainTime + 3 && speed < Slowest(weapon))
			shot.m_fTime = Math.Max(shot.m_fTime, weapon.m_fBattery + 1);
	}

	//! What the missile learns of its target
	protected static void Seek(BaseWorld world, ISA_FC_Shot shot, float dt)
	{
		// carried on between the looks
		shot.m_vAim = shot.m_vAim + shot.m_vAimVelocity * dt;
		if (!shot.m_Weapon.IsAirToAir())
		{
			SeekGround(world, shot);
			return;
		}
		if (shot.m_Target == RplId.Invalid())
		{
			// no target given: a radar missile shot ahead looks for one by itself, so does a heat seeker
			if (shot.m_bAuthority && !shot.m_bHasAim && shot.m_fTime > shot.m_Weapon.m_fGuideDelay)
				Search(world, shot);
			return;
		}
		IEntity target = ISA_FC_Sensor.EntityOf(shot.m_Target);
		if (!target)
		{
			ISA_FC_Target heard = ISA_FC_Contacts.Find(shot.m_Target);
			if (heard)
			{
				shot.m_vAim = heard.At(ISA_FC_Sensor.Now());
				shot.m_vAimVelocity = heard.m_vVelocity;
				shot.m_bHasAim = true;
			}
			return;
		}
		vector centre = ISA_FC_Sensor.CentreOf(target);
		vector velocity = ISA_FC_Sensor.VelocityOf(target);
		vector way = centre - shot.m_vPosition;
		float range = way.Length();
		float off = Math.Acos(Math.Clamp(vector.Dot(way.Normalized(), shot.m_vVelocity.Normalized()), -1, 1)) * Math.RAD2DEG;

		bool sees;
		if (shot.m_Weapon.m_eKind == ISA_FC_EWeapon.IR_MISSILE)
		{
			sees = off < shot.m_Weapon.m_fSeekerGimbal && ISA_FC_Sensor.GroundClear(world, shot.m_vPosition, centre);
		}
		else if (range < shot.m_Weapon.m_fSeekerRange)
		{
			shot.m_bActive = true;
			sees = off < shot.m_Weapon.m_fSeekerGimbal && ISA_FC_Sensor.GroundClear(world, shot.m_vPosition, centre);
			// looking down on a target that does not close or open
			vector sight = way.Normalized();
			if (sight[1] < -0.02 && Math.AbsFloat(vector.Dot(velocity, sight)) < PITBULL_NOTCH)
				sees = false;
		}
		else
		{
			// on the way out the launching aircraft must still hold the target in front of its antenna
			sees = false;
			if (shot.m_Shooter)
			{
				vector mat[4];
				shot.m_Shooter.GetWorldTransform(mat);
				vector from = centre - mat[3];
				sees = vector.Dot(from.Normalized(), mat[2]) > 0.5 && ISA_FC_Sensor.GroundClear(world, mat[3], centre);
			}
		}
		if (!sees)
			return;
		// a jammed radar is told the target is elsewhere, and now and then loses it; closer in it burns through
		if (shot.m_bAuthority && shot.m_Weapon.m_eKind == ISA_FC_EWeapon.RADAR_MISSILE && ISA_FC_Ecm.Jams(target, shot.m_vPosition)
			&& range > ISA_FC_Ecm.MISSILE_BURN)
		{
			if (Math.RandomFloat01() < ISA_FC_Ecm.MISSILE_LOSS)
				return;
			float error = range * ISA_FC_Ecm.MISSILE_ERROR;
			centre = centre + Vector(Math.RandomFloat(-1, 1), Math.RandomFloat(-1, 1), Math.RandomFloat(-1, 1)) * error;
			velocity = velocity + Vector(Math.RandomFloat(-1, 1), Math.RandomFloat(-0.5, 0.5), Math.RandomFloat(-1, 1)) * 40;
		}
		shot.m_vAim = centre;
		shot.m_vAimVelocity = velocity;
		shot.m_bHasAim = true;
	}

	//! \return true if the point is within the gimbal and no ground is in the way
	protected static bool InSight(BaseWorld world, ISA_FC_Shot shot, vector point)
	{
		vector way = point - shot.m_vPosition;
		float on = vector.Dot(way.Normalized(), shot.m_vVelocity.Normalized());
		return on > Math.Cos(shot.m_Weapon.m_fSeekerGimbal * Math.DEG2RAD)
			&& ISA_FC_Sensor.GroundClear(world, shot.m_vPosition, point + vector.Up);
	}

	//! Maverick and HARM
	protected static void SeekGround(BaseWorld world, ISA_FC_Shot shot)
	{
		ISA_FC_WeaponData weapon = shot.m_Weapon;
		if (weapon.m_eKind == ISA_FC_EWeapon.HARM)
		{
			SeekRadar(world, shot);
			return;
		}
		shot.m_vAimVelocity = vector.Zero;
		if (weapon.m_eSeeker == ISA_FC_ESeeker.LASER)
		{
			// follows the spot nearest to where it was last seen; without one it flies on to that place
			ISA_FC_Laser spots = ISA_FC_Laser.s_Server;
			if (!shot.m_bAuthority)
				spots = ISA_FC_Laser.s_Heard;
			ISA_FC_Spot spot = spots.Near(shot.m_vAim, 150, shot.m_iCode);
			if (!spot || !InSight(world, shot, spot.m_vPosition))
				return;
			shot.m_vAim = spot.m_vPosition;
			if (weapon.m_bLead)
				shot.m_vAimVelocity = spot.m_vVelocity;
			return;
		}
		// a picture: a thing that was locked is followed, a place stays where it is
		IEntity target = ISA_FC_Sensor.EntityOf(shot.m_Target);
		if (!target)
			return;
		vector centre = ISA_FC_Sensor.CentreOf(target);
		if (!InSight(world, shot, centre))
			return;
		shot.m_vAim = centre;
		shot.m_vAimVelocity = ISA_FC_Sensor.VelocityOf(target);
	}

	protected static void SeekRadar(BaseWorld world, ISA_FC_Shot shot)
	{
		ISA_FC_WeaponData weapon = shot.m_Weapon;
		shot.m_vAimVelocity = vector.Zero;
		bool memory = weapon.m_eSeeker == ISA_FC_ESeeker.ANTIRADAR_ACTIVE;

		// fired at a place: the radar heard nearest to it is taken
		if (shot.m_Target == RplId.Invalid() && shot.m_bAuthority && shot.m_fTime > weapon.m_fGuideDelay)
		{
			float nearest = HEARD_NEAR;
			foreach (ISA_FC_EmitterComponent heard : ISA_FC_EmitterComponent.All())
			{
				if (!heard || !heard.IsRadiating())
					continue;
				vector at = ISA_FC_Sensor.CentreOf(heard.Radar());
				float away = vector.Distance(at, shot.m_vAim);
				if (away > nearest || !InSight(world, shot, at))
					continue;
				nearest = away;
				shot.m_Target = ISA_FC_Sensor.IdOf(heard.Radar());
			}
		}

		IEntity target = ISA_FC_Sensor.EntityOf(shot.m_Target);
		ISA_FC_EmitterComponent emitter = ISA_FC_EmitterComponent.Of(target);
		if (!target || !emitter || emitter.IsDestroyed())
			return;
		vector centre = ISA_FC_Sensor.CentreOf(target);
		float range = vector.Distance(centre, shot.m_vPosition);
		if (shot.m_bAuthority && range < 15000)
			emitter.Warn();

		// its own radar finds the set itself, on or off, even if it has been driven away
		if (memory && range < weapon.m_fActiveRange && InSight(world, shot, centre))
		{
			shot.m_bActive = true;
			shot.m_vAim = centre;
			shot.m_vAimVelocity = ISA_FC_Sensor.VelocityOf(target);
			return;
		}
		if (emitter.IsRadiating() && InSight(world, shot, centre))
		{
			shot.m_vAim = centre;
			shot.m_bDrifted = false;
			return;
		}
		// gone quiet: with satellite navigation the place is kept, without it the aim wanders off
		if (!memory && !shot.m_bDrifted && shot.m_bAuthority)
		{
			shot.m_bDrifted = true;
			float angle = Math.RandomFloat(0, Math.PI2);
			float miss = Math.RandomFloat(20, 70);
			shot.m_vAim = shot.m_vAim + Vector(Math.Cos(angle) * miss, 0, Math.Sin(angle) * miss);
		}
	}

	//! A target in the narrow view of a seeker shot without one
	protected static void Search(BaseWorld world, ISA_FC_Shot shot)
	{
		vector ahead = shot.m_vVelocity.Normalized();
		float reach = shot.m_Weapon.m_fSeekerRange;
		float best = Math.Cos(Math.Max(shot.m_Weapon.m_fSeekerView, 3) * Math.DEG2RAD);
		foreach (ISA_FC_AircraftComponent plane : ISA_FC_AircraftComponent.All())
		{
			if (!plane || plane.GetOwner() == shot.m_Shooter || plane.GetState().m_bCrashed || plane.GetState().m_bOnGround)
				continue;
			vector way = plane.GetState().m_vPosition - shot.m_vPosition;
			if (way.Length() > reach)
				continue;
			float on = vector.Dot(way.Normalized(), ahead);
			if (on > best)
			{
				best = on;
				shot.m_Target = ISA_FC_Sensor.IdOf(plane.GetOwner());
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void Burst(BaseWorld world, ISA_FC_Shot shot, vector point, IEntity struck)
	{
		if (shot.m_bAuthority)
		{
			if (shot.m_Ammo)
				Strike(shot, struck, point);
			else
				Explode(world, shot, point);
		}
		Finish(shot);
	}

	//! One gun round into something
	protected static void Strike(ISA_FC_Shot shot, IEntity struck, vector point)
	{
		if (!struck)
			return;
		Hurt(shot, struck, point, shot.m_Ammo.m_fDamage, EDamageType.KINETIC);
	}

	protected static void Hurt(ISA_FC_Shot shot, IEntity struck, vector point, float damage, EDamageType kind)
	{
		IEntity root = struck.GetRootParent();
		ISA_FC_AircraftComponent plane = ISA_FC_AircraftComponent.Cast(root.FindComponent(ISA_FC_AircraftComponent));
		if (plane)
		{
			plane.Hit(damage);
			return;
		}
		SCR_DamageManagerComponent manager = SCR_DamageManagerComponent.Cast(struck.FindComponent(SCR_DamageManagerComponent));
		if (!manager)
			manager = SCR_DamageManagerComponent.Cast(root.FindComponent(SCR_DamageManagerComponent));
		if (!manager)
			return;
		HitZone zone = manager.GetDefaultHitZone();
		if (!zone)
			return;
		vector place[3];
		place[0] = point;
		place[1] = shot.m_vVelocity.Normalized();
		place[2] = vector.Up;
		IEntity dealer = shot.m_Pilot;
		if (!dealer)
			dealer = shot.m_Shooter;
		SCR_DamageContext context = new SCR_DamageContext(kind, damage, place, manager.GetOwner(), zone,
			Instigator.CreateInstigator(dealer), null, -1, -1);
		manager.HandleDamage(context);
	}

	protected static void Explode(BaseWorld world, ISA_FC_Shot shot, vector point)
	{
		ISA_FC_WeaponData weapon = shot.m_Weapon;
		bool dud = weapon.m_eKind == ISA_FC_EWeapon.BOMB && shot.m_fTime < weapon.m_fArmTime;
		ISA_FC_AircraftComponent from;
		if (shot.m_Shooter)
			from = ISA_FC_AircraftComponent.Cast(shot.m_Shooter.FindComponent(ISA_FC_AircraftComponent));
		if (from)
			from.ShowBurst(shot.m_iSerial, point, !dud);
		else if (!dud && !System.IsConsoleApp())
			Flash(world, point);
		if (dud)
			return;

		// aircraft of this mod
		array<ISA_FC_AircraftComponent> planes = {};
		planes.Copy(ISA_FC_AircraftComponent.All());
		foreach (ISA_FC_AircraftComponent plane : planes)
		{
			if (!plane)
				continue;
			float range = vector.Distance(plane.GetState().m_vPosition, point) - 4;
			if (range < weapon.m_fBlastRadius)
				plane.Hit(weapon.m_fDamage * (1 - Math.Clamp(range / weapon.m_fBlastRadius, 0, 1) * 0.7));
		}
		// the target of a missile, a vehicle of the game
		IEntity target = ISA_FC_Sensor.EntityOf(shot.m_Target);
		if (target && !target.FindComponent(ISA_FC_AircraftComponent)
			&& vector.Distance(ISA_FC_Sensor.CentreOf(target), point) < weapon.m_fBlastRadius)
			Hurt(shot, target, point, weapon.m_fDamage * 20, EDamageType.EXPLOSIVE);

		array<ISA_FC_EmitterComponent> radars = {};
		radars.Copy(ISA_FC_EmitterComponent.All());
		foreach (ISA_FC_EmitterComponent radar : radars)
		{
			if (radar && vector.Distance(ISA_FC_Sensor.CentreOf(radar.Radar()), point) < weapon.m_fBlastRadius)
				radar.Destroy();
		}

		// the game's own explosion does the rest
		Resource resource = Resource.Load(CHARGE);
		if (!resource || !resource.IsValid())
			return;
		for (int i = 0; i < weapon.m_iCharges; i++)
		{
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			Math3D.MatrixIdentity4(params.Transform);
			vector aside = vector.Zero;
			if (i > 0)
				aside = Vector(Math.Cos(i * 2.4), 0.1, Math.Sin(i * 2.4)) * (2.0 + i);
			params.Transform[3] = point + aside;
			IEntity charge = GetGame().SpawnEntityPrefab(resource, world, params);
			if (!charge)
				continue;
			BaseTriggerComponent trigger = BaseTriggerComponent.Cast(charge.FindComponent(BaseTriggerComponent));
			if (!trigger)
				continue;
			trigger.SetLive();
			trigger.OnUserTrigger(charge);
		}
	}

	//! What is seen of a burst
	static void Flash(BaseWorld world, vector point)
	{
		ParticleEffectEntitySpawnParams params = new ParticleEffectEntitySpawnParams();
		params.TargetWorld = world;
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = point;
		ParticleEffectEntity spawned = ParticleEffectEntity.SpawnParticleEffect(BLAST, params);
		if (spawned)
			spawned.SetUseFrameEvent(true);
	}

	//------------------------------------------------------------------------------------------------
	//! The model of the weapon, the flame of its motor; a glowing streak for what has no model
	protected static void Show(BaseWorld world, ISA_FC_Shot shot)
	{
		if (System.IsConsoleApp())
			return;
		// only every fourth gun round is a tracer
		if (shot.m_Ammo && shot.m_iSerial % 4 != 0)
			return;

		vector mat[4];
		vector forward = shot.m_vVelocity.Normalized();
		vector right = ISA_FC_Math.Cross(vector.Up, forward);
		if (right.LengthSq() < 0.001)
			right = vector.Right;
		right.Normalize();
		mat[0] = right;
		mat[1] = ISA_FC_Math.Cross(forward, right);
		mat[2] = forward;
		mat[3] = shot.m_vPosition;

		bool modelled = shot.m_Weapon && !shot.m_Weapon.m_sModel.IsEmpty();
		ResourceName model;
		if (modelled)
		{
			model = shot.m_Weapon.m_sModel;
			if (!shot.m_Weapon.m_sModelOut.IsEmpty() && shot.m_fTime > WINGS_OUT)
			{
				model = shot.m_Weapon.m_sModelOut;
				if (!shot.m_bWingsOut && shot.m_Body)
				{
					SCR_EntityHelper.DeleteEntityAndChildren(shot.m_Body);
					shot.m_Body = null;
				}
				shot.m_bWingsOut = true;
			}
		}
		if (!shot.m_Body)
		{
			if (modelled)
				shot.m_Body = Model(world, model, shot.m_vPosition);
			else
				shot.m_Body = Streak(world, shot.m_vPosition);
		}
		Move(shot.m_Body, mat);

		if (!modelled)
			return;
		bool burning = shot.m_fTime < shot.m_Weapon.m_fBoostTime + shot.m_Weapon.m_fSustainTime;
		if (!burning)
		{
			BurnOut(shot);
			return;
		}
		// the effect stands at the nozzle, its z along the flight
		mat[3] = shot.m_vPosition - forward * (shot.m_Weapon.m_fLength * 0.5);
		if (!shot.m_Flame)
			shot.m_Flame = Plume(world, mat);
		if (!shot.m_Flame)
			return;
		shot.m_Flame.SetWorldTransform(mat);
		shot.m_Flame.Update();
		float smoke = 1;
		if (shot.m_fTime >= shot.m_Weapon.m_fBoostTime)
			smoke = SUSTAIN_SMOKE;
		// as many puffs per metre at any speed: the effect is moved by hand, it knows no speed of its own
		smoke *= Math.Clamp(shot.m_vVelocity.Length() / 500, 0.2, 1.6);
		smoke = Math.Round(smoke * 20) / 20;
		if (smoke != shot.m_fPlume && shot.m_Flame.GetParticles())
		{
			shot.m_fPlume = smoke;
			shot.m_Flame.GetParticles().MultParam(-1, EmitterParam.BIRTH_RATE, smoke);
		}
	}

	protected static ParticleEffectEntity Plume(BaseWorld world, vector mat[4])
	{
		ParticleEffectEntitySpawnParams params = new ParticleEffectEntitySpawnParams();
		params.TargetWorld = world;
		params.TransformMode = ETransformMode.WORLD;
		for (int i = 0; i < 4; i++)
			params.Transform[i] = mat[i];
		ParticleEffectEntity spawned = ParticleEffectEntity.SpawnParticleEffect(PLUME, params);
		// left to itself an effect only runs while it is being drawn
		if (spawned)
			spawned.SetUseFrameEvent(true);
		return spawned;
	}

	//! The motor is out: the flame goes, the smoke already in the air lives out its time
	protected static void BurnOut(ISA_FC_Shot shot)
	{
		if (!shot.m_Flame)
			return;
		shot.m_Flame.SetDeleteWhenStopped(true);
		shot.m_Flame.StopEmission();
		shot.m_Flame = null;
	}

	//! Hang a model on an entity so it is drawn as far as that one: a part of it in the scene, culled with it
	static void Attach(IEntity parent, IEntity child)
	{
		parent.AddChild(child, -1);
		child.SetFlags(EntityFlags.PROXY, true);
		child.SetFixedLOD(0);
	}

	//! A prefab of a weapon's model. \return null if it cannot be made
	static IEntity Model(BaseWorld world, ResourceName prefab, vector at)
	{
		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
			return null;
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = at;
		return GetGame().SpawnEntityPrefab(resource, world, params);
	}

	protected static IEntity Streak(BaseWorld world, vector at)
	{
		if (!s_Tracer)
			s_Tracer = Resource.Load(TRACER);
		if (!s_Tracer || !s_Tracer.IsValid())
			return null;
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = at;
		IEntity streak = GetGame().SpawnEntity(GenericEntity, world, params);
		if (streak)
			streak.SetObject(s_Tracer.GetResource().ToVObject(), "");
		return streak;
	}

	protected static void Move(IEntity entity, vector mat[4])
	{
		if (!entity)
			return;
		entity.SetWorldTransform(mat);
		entity.Update();
	}

	protected static void Finish(ISA_FC_Shot shot)
	{
		shot.m_bDone = true;
		if (shot.m_Body)
			SCR_EntityHelper.DeleteEntityAndChildren(shot.m_Body);
		shot.m_Body = null;
		BurnOut(shot);
	}
}

//! The jammer: a radar finds the aircraft only nearer (its burn-through range), a ground radar takes longer to hold
//! it, and a radar guided missile's look is pulled off it and now and then lost until it is close
class ISA_FC_Ecm
{
	static const float BURN_THROUGH = 0.5;     // of a radar's range at which it sees and holds the aircraft
	static const float SLOWER_TRACK = 3;       // times longer before a ground radar holds the aircraft
	static const float MISSILE_BURN = 5000;    // [m] nearer than this the missile's seeker sees through
	static const float MISSILE_LOSS = 0.5;     // of its looks the jammed missile learns nothing
	static const float MISSILE_ERROR = 0.02;   // of the range, how far off it is told the target is

	//! Server: the aircraft's jammer reaches a radar at from: with XMIT 1 only through its aft antenna
	static bool Jams(IEntity aircraft, vector from)
	{
		if (!aircraft)
			return false;
		ISA_FC_AircraftComponent plane = ISA_FC_AircraftComponent.Cast(aircraft.FindComponent(ISA_FC_AircraftComponent));
		if (!plane)
			return false;
		int mode = plane.Jamming();
		if (mode == 0)
			return false;
		if (mode > 1)
			return true;
		ISA_FC_State state = plane.GetState();
		return vector.Dot(from - state.m_vPosition, state.m_vForward) < 0;
	}
}

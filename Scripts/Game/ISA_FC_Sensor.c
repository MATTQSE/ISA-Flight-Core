//! What there is to be seen. The server looks around every aircraft that carries a radar and tells the machine of
//! its pilot: far things are not streamed to a client, so it could not find them itself. What of this the radar
//! and the seekers can really see is decided on the pilot's machine.

//! One thing out there, as last heard of
class ISA_FC_Target
{
	static const int AIR = 1;
	static const int FRIEND = 2;
	static const int HOSTILE = 4;
	static const int HOT = 8;          // engine in afterburner
	static const int EMITTER = 16;     // a radar on the ground
	static const int RADIATING = 32;
	static const int TYPE = 64;        // 64 and 128: kind of radar
	static const int JAMMING = 256;    // its jammer transmits
	static const int SECTION = 512;    // from here on: apparent section in tenths of m2

	RplId m_Id;
	vector m_vPosition;
	vector m_vVelocity;
	vector m_vForward;
	int m_iFlags;
	float m_fTime;     // [s] when this was heard

	bool IsAir()
	{
		return (m_iFlags & AIR) != 0;
	}

	bool IsJamming()
	{
		return (m_iFlags & JAMMING) != 0;
	}

	//! Server computes each observer's aspect before packing the return. Sight points from observer to aircraft.
	void SetSection(float nose, vector up, vector sight)
	{
		float section = nose;
		if (IsAir() && m_vForward.LengthSq() > 0.001)
		{
			// Squared direction cosines in the target's body frame. Banking rotates the 30x axis too.
			float longitudinal = vector.Dot(m_vForward.Normalized(), sight);
			float vertical = vector.Dot(up.Normalized(), sight);
			float end = 1;
			if (longitudinal > 0)
				end = 3;
			float sideWeight = Math.Max(0, 1 - longitudinal * longitudinal - vertical * vertical);
			section *= end * longitudinal * longitudinal + 10 * sideWeight + 30 * vertical * vertical;
		}
		int tenths = Math.ClampInt(Math.Round(section * 10), 1, 4194303);
		m_iFlags = (m_iFlags & (SECTION - 1)) | (tenths * SECTION);
	}

	float Section()
	{
		int tenths = m_iFlags / SECTION;
		return tenths * 0.1;
	}

	vector At(float now)
	{
		return m_vPosition + m_vVelocity * (now - m_fTime);
	}
}

//! Pilot's machine: what the server has told
class ISA_FC_Contacts
{
	static ref array<ref ISA_FC_Target> s_aTargets = {};
	protected static const float KEPT = 1.6;   // [s] without word, it is gone

	static ISA_FC_Target Find(RplId id)
	{
		foreach (ISA_FC_Target target : s_aTargets)
		{
			if (target.m_Id == id)
				return target;
		}
		return null;
	}

	static void Put(RplId id, vector position, vector velocity, vector forward, int flags)
	{
		ISA_FC_Target target = Find(id);
		if (!target)
		{
			target = new ISA_FC_Target();
			target.m_Id = id;
			s_aTargets.Insert(target);
		}
		target.m_vPosition = position;
		target.m_vVelocity = velocity;
		target.m_vForward = forward;
		target.m_iFlags = flags;
		target.m_fTime = ISA_FC_Sensor.Now();
	}

	static void Prune()
	{
		float now = ISA_FC_Sensor.Now();
		for (int i = s_aTargets.Count() - 1; i >= 0; i--)
		{
			float age = now - s_aTargets[i].m_fTime;
			// a time ahead of now: left over from another game
			if (age > KEPT || age < -1)
				s_aTargets.Remove(i);
		}
	}
}

//! Server: looks around one aircraft
class ISA_FC_Sensor
{
	protected static const float PERIOD = 0.25;       // [s]
	protected static const float REACH = 160000;      // [m]
	protected static const float AIRBORNE = 15;       // [m] above the ground
	protected static const float SIGHT_STEP = 150;    // [m]
	protected static const int MOST = 32;

	protected float m_fWait;
	protected ref array<IEntity> m_aFound = {};

	static float Now()
	{
		return GetGame().GetWorld().GetWorldTime() * 0.001;
	}

	static float SeaLevel(BaseWorld world)
	{
		if (world.IsOcean())
			return world.GetOceanBaseHeight();
		return 0;
	}

	//! Height of ground or water under a point
	static float Surface(BaseWorld world, vector at)
	{
		float ground = world.GetSurfaceY(at[0], at[2]);
		if (world.IsOcean())
			return Math.Max(ground, world.GetOceanBaseHeight());
		return ground;
	}

	static bool IsWater(BaseWorld world, vector at)
	{
		return world.IsOcean() && world.GetSurfaceY(at[0], at[2]) < world.GetOceanBaseHeight();
	}

	//! \return true if no ground rises above the straight line between the two points
	static bool GroundClear(BaseWorld world, vector from, vector to)
	{
		vector way = to - from;
		float flat = Math.Sqrt(way[0] * way[0] + way[2] * way[2]);
		int steps = Math.Min(Math.Ceil(flat / SIGHT_STEP), 200);
		for (int i = 1; i < steps; i++)
		{
			float share = i;
			share = share / steps;
			vector point = from + way * share;
			if (world.GetSurfaceY(point[0], point[2]) > point[1])
				return false;
		}
		return true;
	}

	static RplId IdOf(IEntity entity)
	{
		if (!entity)
			return RplId.Invalid();
		RplComponent rpl = RplComponent.Cast(entity.FindComponent(RplComponent));
		if (!rpl)
			return RplId.Invalid();
		return rpl.Id();
	}

	static IEntity EntityOf(RplId id)
	{
		if (id == RplId.Invalid())
			return null;
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(id));
		if (!rpl)
			return null;
		return rpl.GetEntity();
	}

	static vector VelocityOf(IEntity entity)
	{
		ISA_FC_AircraftComponent plane = ISA_FC_AircraftComponent.Cast(entity.FindComponent(ISA_FC_AircraftComponent));
		if (plane)
			return plane.GetState().m_vVelocity;
		Physics physics = entity.GetPhysics();
		if (physics)
			return physics.GetVelocity();
		return vector.Zero;
	}

	//! A point of it worth aiming at
	static vector CentreOf(IEntity entity)
	{
		ISA_FC_AircraftComponent plane = ISA_FC_AircraftComponent.Cast(entity.FindComponent(ISA_FC_AircraftComponent));
		if (plane)
			return plane.GetState().m_vPosition;
		vector low, high;
		entity.GetBounds(low, high);
		return entity.CoordToParent((low + high) * 0.5);
	}

	static Faction FactionOf(IEntity entity)
	{
		if (!entity)
			return null;
		BaseCompartmentManagerComponent seats = BaseCompartmentManagerComponent.Cast(entity.FindComponent(BaseCompartmentManagerComponent));
		if (seats)
		{
			array<BaseCompartmentSlot> slots = {};
			seats.GetCompartments(slots);
			foreach (BaseCompartmentSlot slot : slots)
			{
				IEntity aboard = slot.GetOccupant();
				if (!aboard)
					continue;
				FactionAffiliationComponent theirs = FactionAffiliationComponent.Cast(aboard.FindComponent(FactionAffiliationComponent));
				if (theirs && theirs.GetAffiliatedFaction())
					return theirs.GetAffiliatedFaction();
			}
		}
		FactionAffiliationComponent own = FactionAffiliationComponent.Cast(entity.FindComponent(FactionAffiliationComponent));
		if (own)
			return own.GetAffiliatedFaction();
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when there is something new to hand on, in `found`
	bool Look(IEntity own, ISA_FC_State state, float dt, notnull array<ref ISA_FC_Target> found)
	{
		m_fWait -= dt;
		if (m_fWait > 0)
			return false;
		m_fWait = PERIOD;

		BaseWorld world = own.GetWorld();
		m_aFound.Clear();
		// radars first, so that a crowd of vehicles does not push them off the list
		foreach (ISA_FC_EmitterComponent emitter : ISA_FC_EmitterComponent.All())
		{
			if (emitter && !emitter.IsDestroyed() && vector.Distance(emitter.Radar().GetOrigin(), state.m_vPosition) < REACH)
				m_aFound.Insert(emitter.Radar());
		}
		foreach (ISA_FC_AircraftComponent plane : ISA_FC_AircraftComponent.All())
		{
			if (plane && plane.GetOwner() != own && !plane.GetState().m_bCrashed)
				m_aFound.Insert(plane.GetOwner());
		}
		world.QueryEntitiesBySphere(state.m_vPosition, REACH, Add, null, EQueryEntitiesFlags.DYNAMIC);

		Faction side = FactionOf(own);
		vector eye = state.m_vPosition;
		found.Clear();
		foreach (IEntity entity : m_aFound)
		{
			if (found.Count() >= MOST)
				break;
			vector centre = CentreOf(entity);
			vector way = centre - eye;
			// the antenna and the seekers look forward only; the HARM targeting system hears radars to the sides too
			float ahead = vector.Dot(way.Normalized(), state.m_vForward);
			if (ahead < 0.2 && (ahead < -0.3 || !ISA_FC_EmitterComponent.Of(entity)))
				continue;
			if (!GroundClear(world, eye, centre + vector.Up))
				continue;

			ISA_FC_Target target = new ISA_FC_Target();
			target.m_Id = IdOf(entity);
			if (target.m_Id == RplId.Invalid())
				continue;
			target.m_vPosition = centre;
			target.m_vVelocity = VelocityOf(entity);
			vector mat[4];
			entity.GetWorldTransform(mat);
			target.m_vForward = mat[2];

			float section = 3;
			ISA_FC_AircraftComponent other = ISA_FC_AircraftComponent.Cast(entity.FindComponent(ISA_FC_AircraftComponent));
			if (other)
			{
				section = other.FrontalSection();
				if (other.GetState().m_fAfterburner > 0.05)
					target.m_iFlags |= ISA_FC_Target.HOT;
				if (ISA_FC_Ecm.Jams(entity, eye))
					target.m_iFlags |= ISA_FC_Target.JAMMING;
			}
			ISA_FC_EmitterComponent radar = ISA_FC_EmitterComponent.Of(entity);
			if (radar)
			{
				section = 20;
				target.m_iFlags |= ISA_FC_Target.EMITTER;
				if (radar.IsRadiating())
					target.m_iFlags |= ISA_FC_Target.RADIATING;
				int type = radar.EmitterType();
				target.m_iFlags |= type * ISA_FC_Target.TYPE;
			}
			else if (centre[1] - Surface(world, centre) > AIRBORNE)
				target.m_iFlags |= ISA_FC_Target.AIR;
			Faction theirs = FactionOf(entity);
			if (side && theirs)
			{
				if (side == theirs || side.IsFactionFriendly(theirs))
					target.m_iFlags |= ISA_FC_Target.FRIEND;
				else
					target.m_iFlags |= ISA_FC_Target.HOSTILE;
			}
			target.SetSection(section, mat[1], way.Normalized());
			found.Insert(target);
		}
		return true;
	}

	//! Vehicles of the game, not destroyed. Aircraft of this mod are listed already
	protected bool Add(IEntity entity)
	{
		// a radar that is a vehicle is listed already
		if (!Vehicle.Cast(entity) || entity.FindComponent(ISA_FC_AircraftComponent) || entity.FindComponent(ISA_FC_EmitterComponent))
			return true;
		DamageManagerComponent damage = DamageManagerComponent.Cast(entity.FindComponent(DamageManagerComponent));
		if (!damage || damage.GetState() != EDamageState.DESTROYED)
			m_aFound.Insert(entity);
		return true;
	}
}

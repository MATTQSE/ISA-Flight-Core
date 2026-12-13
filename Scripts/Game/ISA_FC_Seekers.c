//! The pilot's side of the guided air to ground missiles: the seeker of the Maverick and the HARM's ear.



enum ISA_FC_EMaverick

{

	PRE,       // laid on the designated point

	VIS,       // laid on the ground where the nose was, then walked onto the target

	BORE       // straight ahead of the rail

}



//! The seeker of an AGM-65: where it looks and what it holds. Heat image and television must be locked before

//! launch, the laser versions lock on a spot they find where they look

class ISA_FC_MaverickSight

{

	protected static const float REACH = 40000;



	ISA_FC_EMaverick m_eMode = ISA_FC_EMaverick.PRE;

	bool m_bOn;                         // powered and warm

	bool m_bNarrow;

	vector m_vPoint;                    // what it looks at

	bool m_bLocked;

	RplId m_Lock = RplId.Invalid();     // a thing that is held, else the spot or the point

	protected int m_iSpot = -1;

	protected bool m_bPoint;            // m_vPoint is kept where it is on the ground

	protected bool m_bSlewed;           // walked away from the designated point by hand

	float m_fRange;

	bool m_bInRange;                    // advice only: it can be let go from any distance

	float m_fRangeMax;                  // how far off it could be let go and still reach the point [m]

	protected float m_fZoneNext;

	static const float RANGE_MIN = 900; // nearer than this it has hardly room to turn [m]

	string m_sCue;                      // why it cannot lock



	//! Vertical field of view of its picture [deg]

	float View()

	{

		if (m_bNarrow)

			return 3;

		return 6;

	}



	void Reset()

	{

		Break();

		m_bPoint = false;

		m_bSlewed = false;

	}



	void CycleMode()

	{

		m_eMode = (m_eMode + 1) % 3;

		Reset();

	}



	void Break()

	{

		m_bLocked = false;

		m_Lock = RplId.Invalid();

		m_iSpot = -1;

	}



	vector m_vRail = "0 -1.5 0";       // where the missile that goes next hangs, in the aircraft's axes

	bool m_bAuto = true;               // the heat seeing ones lock by themselves on what the pod holds

	protected float m_fCorrelate;      // [s] it has been looking at what the pod holds



	vector SeekerEye(ISA_FC_State state)

	{

		return state.m_vPosition + state.m_vRight * m_vRail[0] + state.m_vUp * m_vRail[1] + state.m_vForward * m_vRail[2];

	}



	//! Automatic handoff: the pod holds a point and the picture of the missile has the same thing in its middle. A

	//! missile that has not been boresighted looks beside it and does not take it

	void Handoff(BaseWorld world, ISA_FC_State state, ISA_FC_WeaponData weapon, vector held, vector referencePoint, float dt)

	{

		vector off = OffFrom(state, held, referencePoint);

		if (!m_bAuto || weapon.m_eSeeker != ISA_FC_ESeeker.HEAT_IMAGE || m_eMode != ISA_FC_EMaverick.PRE || m_bLocked

			|| m_bSlewed || off.Length() > 0.3)

		{

			m_fCorrelate = 0;

			return;

		}

		m_fCorrelate += dt;

		if (m_fCorrelate >= 1.5)

			Lock(world, state, weapon);

	}



	//! Back under the other sensors after being walked by hand

	void Slaved()

	{

		Break();

		m_bSlewed = false;

	}



	//! A line of sight turned by so many degrees to the right and up of the aircraft

	protected static vector Beside(ISA_FC_State state, vector way, vector off)

	{

		vector right = ISA_FC_Math.Cross(state.m_vUp, way);

		right.Normalize();

		vector up = ISA_FC_Math.Cross(way, right);

		vector turned = way + right * Math.Tan(off[0] * Math.DEG2RAD) + up * Math.Tan(off[1] * Math.DEG2RAD);

		turned.Normalize();

		return turned;

	}



	//! \param referencePoint where the sensor that holds the point looks from: the aircraft sends the missile along that line

	//! and takes no account of its own place on the wing, so a boresight made close by is off far away

	//! \return how far it looks beside that line, [deg] right and up

	vector OffFrom(ISA_FC_State state, vector point, vector referencePoint)

	{

		vector way = (point - referencePoint).Normalized();

		vector right = ISA_FC_Math.Cross(state.m_vUp, way);

		right.Normalize();

		vector up = ISA_FC_Math.Cross(way, right);

		vector seen = Direction(state);

		float ahead = vector.Dot(seen, way);

		return Vector(Math.Atan2(vector.Dot(seen, right), ahead) * Math.RAD2DEG, Math.Atan2(vector.Dot(seen, up), ahead) * Math.RAD2DEG, 0);

	}



	vector Direction(ISA_FC_State state)

	{

		return (m_vPoint - SeekerEye(state)).Normalized();

	}



	protected vector Bore(ISA_FC_State state)

	{

		vector way = state.m_vForward - state.m_vUp * 0.05;

		return way.Normalized();

	}



	//! Where a line of sight meets a thing (a building, a tree, anything solid), else ground or water

	static vector Ground(BaseWorld world, vector from, vector way)

	{

		vector end = Terrain(world, from, way);

		TraceParam trace = new TraceParam();

		// past the own airframe

		trace.Start = from + way * 15;

		trace.End = end;

		trace.Flags = TraceFlags.ENTS;

		trace.LayerMask = EPhysicsLayerPresets.Projectile;

		if (vector.Distance(from, end) <= 15)

			return end;

		float met = world.TraceMove(trace, null);

		if (met >= 1)

			return end;

		return trace.Start + (end - trace.Start) * met;

	}



	//! \return how far up a cursor may be walked (the y of its line of sight): not into the sky from the air, but from

	//! near the ground things stand above the eye

	static float Highest(BaseWorld world, vector from)

	{

		if (from[1] - ISA_FC_Sensor.Surface(world, from) < 20)

			return 0.2;

		return -0.003;

	}



	protected static vector Terrain(BaseWorld world, vector from, vector way)

	{

		float step = 100;

		float before = 0;

		for (float along = step; along < REACH; along += step)

		{

			vector point = from + way * along;

			if (point[1] <= ISA_FC_Sensor.Surface(world, point))

			{

				float low = before;

				float high = along;

				for (int i = 0; i < 8; i++)

				{

					float middle = (low + high) * 0.5;

					vector between = from + way * middle;

					if (between[1] <= ISA_FC_Sensor.Surface(world, between))

						high = middle;

					else

						low = middle;

				}

				return from + way * high;

			}

			before = along;

			step = Math.Min(step * 1.05, 400);

		}

		return from + way * 20000;

	}



	//! The cursor keys walk it over the ground and what stands on it, which lets go of a lock

	void Slew(BaseWorld world, ISA_FC_State state, float across, float away, float dt)

	{

		if (!m_bPoint || Math.AbsFloat(across) < 0.1 && Math.AbsFloat(away) < 0.1)

			return;

		Break();

		m_bSlewed = true;

		float rate = View() * 0.35 * Math.DEG2RAD * dt;

		vector way = Direction(state);

		vector right = ISA_FC_Math.Cross(vector.Up, way);

		right.Normalize();

		vector up = ISA_FC_Math.Cross(way, right);

		way = way + right * (across * rate) + up * (away * rate);

		way.Normalize();

		way[1] = Math.Min(way[1], Highest(world, SeekerEye(state)));

		way.Normalize();

		m_vPoint = Ground(world, SeekerEye(state), way);

	}



	//! How far it can make out a target in this light and weather [m], 0 when it sees nothing

	protected float Reach(BaseWorld world, ISA_FC_WeaponData weapon)

	{

		float reach = weapon.m_fSeekerRange;

		ChimeraWorld chimera = ChimeraWorld.CastFrom(world);

		if (!chimera)

			return reach;

		TimeAndWeatherManagerEntity weather = chimera.GetTimeAndWeatherManager();

		if (!weather)

			return reach;

		float rain = Math.Clamp(weather.GetRainIntensity(), 0, 1);

		if (weapon.m_eSeeker == ISA_FC_ESeeker.TELEVISION)

		{

			if (weather.IsNightHour(weather.GetTimeOfTheDay()))

				return 0;

			return reach * (1 - 0.6 * rain);

		}

		if (weapon.m_eSeeker == ISA_FC_ESeeker.LASER)

			return reach * (1 - 0.4 * rain);

		return reach * (1 - 0.3 * rain);

	}



	void Update(BaseWorld world, ISA_FC_State state, ISA_FC_WeaponData weapon, bool designated, vector target, vector bore, vector referencePoint)

	{

		float now = ISA_FC_Sensor.Now();

		vector eye = SeekerEye(state);



		if (m_bLocked)

		{

			if (m_Lock != RplId.Invalid())

			{

				ISA_FC_Target held = ISA_FC_Contacts.Find(m_Lock);

				if (held)

					m_vPoint = held.At(now);

				else

					Break();

			}

			else if (m_iSpot >= 0)

			{

				ISA_FC_Spot spot = ISA_FC_Laser.s_Heard.Of(m_iSpot);

				if (spot)

					m_vPoint = spot.m_vPosition;

				else

					Break();

			}

		}

		else if (m_eMode == ISA_FC_EMaverick.PRE && designated && !m_bSlewed)

		{

			// where it is told to look and where the missile on its rail does look are not quite the same

			vector line = target - referencePoint;

			m_vPoint = eye + Beside(state, line.Normalized(), bore) * vector.Distance(target, eye);

			m_bPoint = true;

		}

		else if (m_eMode == ISA_FC_EMaverick.BORE || !m_bPoint)

		{

			m_vPoint = Ground(world, eye, Bore(state));

			m_bPoint = true;

		}



		// at the stop of the gimbal the point is given up

		if (vector.Dot(Direction(state), state.m_vForward) < Math.Cos(weapon.m_fSeekerGimbal * Math.DEG2RAD))

		{

			Reset();

			return;

		}



		m_fRange = vector.Distance(m_vPoint, eye);

		float reach = Reach(world, weapon);

		m_sCue = "";

		if (reach <= 0)

		{

			m_sCue = "NIGHT";

			Break();

		}

		if (now >= m_fZoneNext)

		{

			m_fZoneNext = now + 0.5;

			m_fRangeMax = Carries(state, weapon, m_vPoint);

		}

		m_bInRange = m_fRange > RANGE_MIN && m_fRange < m_fRangeMax;



		if (weapon.m_eSeeker != ISA_FC_ESeeker.LASER || m_bLocked)

			return;

		m_sCue = "NO LASE";

		vector way = Direction(state);

		float widest = Math.Cos(10 * Math.DEG2RAD);

		foreach(ISA_FC_Spot found : ISA_FC_Laser.s_Heard.m_aSpots)

		{

			vector to = found.m_vPosition - eye;

			if (found.m_iCode != ISA_FC_Laser.s_iBombCode || vector.Dot(to.Normalized(), way) < widest)

				continue;

			if (!ISA_FC_Sensor.GroundClear(world, eye, found.m_vPosition + vector.Up * 2))

				continue;

			m_iSpot = found.m_iOwner;

			m_vPoint = found.m_vPosition;

			m_bLocked = true;

			m_sCue = "";

			return;

		}

	}



	//! \return how far a missile let go towards a point flies, from this speed and these two heights, before it is too

	//! \return from how far off a missile let go now would reach a point as high as this one [m]

	static float Carries(ISA_FC_State state, ISA_FC_WeaponData weapon, vector point)

	{

		vector way = point - state.m_vPosition;

		way[1] = 0;

		way.Normalize();

		return ISA_FC_Ordnance.MaxRange(weapon, state.m_vPosition[1], vector.Dot(state.m_vVelocity, way), point[1], 0);

	}



	//! Takes what is in the middle of the picture: a vehicle if there is one, else the spot of ground itself

	void Lock(BaseWorld world, ISA_FC_State state, ISA_FC_WeaponData weapon)

	{

		if (!m_bOn || weapon.m_eSeeker == ISA_FC_ESeeker.LASER || Reach(world, weapon) <= 0)

			return;

		vector eye = SeekerEye(state);

		if (!ISA_FC_Sensor.GroundClear(world, eye, m_vPoint + vector.Up * 2))

			return;

		float now = ISA_FC_Sensor.Now();

		vector way = Direction(state);

		float best = Math.Cos(View() * 0.2 * Math.DEG2RAD);

		m_Lock = RplId.Invalid();

		foreach(ISA_FC_Target target : ISA_FC_Contacts.s_aTargets)

		{

			if (target.IsAir())

				continue;

			vector to = target.At(now) - eye;

			float on = vector.Dot(to.Normalized(), way);

			if (on > best)

			{

				best = on;

				m_Lock = target.m_Id;

			}

		}

		m_bLocked = true;

		m_bPoint = true;

	}



	//! \return true when a missile let go now would know where to go

	bool Ready()

	{

		return m_bLocked;

	}

}



enum ISA_FC_EHarm

{

	HAS,       // HARM as sensor: pick one of the radars it hears

	POS        // position known: fired at the designated point, it listens for a radar there

}



//! The AGM-88 before launch

class ISA_FC_HarmSight

{

	ISA_FC_EHarm m_eMode = ISA_FC_EHarm.HAS;

	ref array<ISA_FC_Target> m_aHeard = {};     // radiating, in front

	RplId m_Selected = RplId.Invalid();

	bool m_bOn;                                 // powered

	float m_fRange;                             // [m] to what it would be fired at

	bool m_bInRange;

	protected float m_fMost;                    // [m] from how far it would still get there

	protected float m_fZoneNext;



	void Update(ISA_FC_State state, ISA_FC_WeaponData weapon, bool designated, vector point)

	{

		float now = ISA_FC_Sensor.Now();

		m_aHeard.Clear();

		if (!m_bOn)

		{

			m_Selected = RplId.Invalid();

			m_fRange = 0;

			m_bInRange = false;

			return;

		}

		foreach(ISA_FC_Target target : ISA_FC_Contacts.s_aTargets)

		{

			if ((target.m_iFlags & ISA_FC_Target.RADIATING) == 0)

				continue;

			vector way = target.At(now) - state.m_vPosition;

			if (way.Length() > weapon.m_fSeekerRange || vector.Dot(way.Normalized(), state.m_vForward) < 0.5)

				continue;

			m_aHeard.Insert(target);

		}



		ISA_FC_Target chosen = Chosen();

		m_fRange = 0;

		if (m_eMode == ISA_FC_EHarm.HAS && chosen)

			m_fRange = vector.Distance(chosen.At(now), state.m_vPosition);

		else if (m_eMode == ISA_FC_EHarm.POS && designated)

			m_fRange = vector.Distance(point, state.m_vPosition);

		// advice only, and by how it is launched and how high the radar or the point stands

		vector at = point;

		if (m_eMode == ISA_FC_EHarm.HAS && chosen)

			at = chosen.At(now);

		if (m_fRange > 0 && now >= m_fZoneNext)

		{

			m_fZoneNext = now + 0.5;

			m_fMost = Math.Min(ISA_FC_MaverickSight.Carries(state, weapon, at), weapon.m_fSeekerRange);

		}

		m_bInRange = m_fRange > 3000 && m_fRange < m_fMost;

	}



	ISA_FC_Target Chosen()

	{

		foreach(ISA_FC_Target target : m_aHeard)

		{

			if (target.m_Id == m_Selected)

				return target;

		}

		return null;

	}



	//! The next radar of those heard

	void Step()

	{

		if (m_aHeard.IsEmpty())

		{

			m_Selected = RplId.Invalid();

			return;

		}

		int at = -1;

		for (int i = 0; i < m_aHeard.Count(); i++)

		{

			if (m_aHeard[i].m_Id == m_Selected)

				at = i;

		}

		m_Selected = m_aHeard[(at + 1) % m_aHeard.Count()].m_Id;

	}

}



//------------------------------------------------------------------------------------------------

//! The HARM targeting system AN/ASQ-213: finds the radars that are on, far to either side as well, says where they

//! are, and hands one over as the target point.

class ISA_FC_Hts

{

	static const float HALF_ANGLE = 100;       // [deg] either side of the nose

	protected static const float WARM = 10;    // [s] from power on



	bool m_bAboard;

	bool m_bPower = true;                      // the left chin station

	float m_fPowered;                          // [s] since it came on

	ref array<ISA_FC_Target> m_aHeard = {};

	RplId m_Selected = RplId.Invalid();

	int m_iMiles = 40;                         // [NM] the scale of its display



	bool Active()

	{

		return m_bAboard && m_bPower;

	}



	bool Ready()

	{

		return Active() && m_fPowered >= WARM;

	}



	void StepScale(int way)

	{

		if (way > 0)

			m_iMiles = Math.Min(m_iMiles * 2, 80);

		else

			m_iMiles = Math.Max(m_iMiles / 2, 10);

	}



	void Update(ISA_FC_State state, bool aboard, float dt)

	{

		m_bAboard = aboard;

		if (Active())

			m_fPowered += dt;

		else

			m_fPowered = 0;



		m_aHeard.Clear();

		if (!Ready())

		{

			m_Selected = RplId.Invalid();

			return;

		}

		float now = ISA_FC_Sensor.Now();

		foreach(ISA_FC_Target target : ISA_FC_Contacts.s_aTargets)

		{

			if ((target.m_iFlags & ISA_FC_Target.RADIATING) == 0 || target.IsAir())

				continue;

			float azimuth, elevation;

			ISA_FC_Radar.Angles(state, target.At(now) - state.m_vPosition, false, azimuth, elevation);

			if (Math.AbsFloat(azimuth) > HALF_ANGLE)

				continue;

			// nearest first

			int at = 0;

			float far = vector.DistanceSq(target.At(now), state.m_vPosition);

			while (at < m_aHeard.Count() && vector.DistanceSq(m_aHeard[at].At(now), state.m_vPosition) <= far)

				at++;

			m_aHeard.InsertAt(target, at);

		}

	}



	ISA_FC_Target Chosen()

	{

		foreach(ISA_FC_Target target : m_aHeard)

		{

			if (target.m_Id == m_Selected)

				return target;

		}

		return null;

	}



	//! The next radar, going outwards. \return it, null if none is heard

	ISA_FC_Target Step()

	{

		if (m_aHeard.IsEmpty())

		{

			m_Selected = RplId.Invalid();

			return null;

		}

		int at = -1;

		for (int i = 0; i < m_aHeard.Count(); i++)

		{

			if (m_aHeard[i].m_Id == m_Selected)

				at = i;

		}

		ISA_FC_Target next = m_aHeard[(at + 1) % m_aHeard.Count()];

		m_Selected = next.m_Id;

		return next;

	}

}

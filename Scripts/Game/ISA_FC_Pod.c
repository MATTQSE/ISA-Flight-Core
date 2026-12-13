//! The targeting pod (AN/AAQ-33) on the pilot's machine: where its turret looks, how it holds on, its cameras.
//! Modes, track states and fields of view after the F-16C. Points are in the world; the system point of interest
//! it shares with the radar and the weapons is kept by the fire control.

enum ISA_FC_EPodTrack
{
	SLAVE,     // laid on the system point of interest
	AREA,      // holds the scene, a point on the ground
	POINT,     // holds an object
	INR        // goes on as it moved, whatever it sees
}

enum ISA_FC_EPodSensor
{
	WHOT,      // heat picture, hot is white
	BHOT,      // hot is black
	TV         // daylight camera
}

enum ISA_FC_ESoi
{
	FCR,       // the cursor and target management keys speak to the radar
	TGP,       // to the targeting pod
	WPN,       // to the seeker of the selected weapon
	HAD        // to the radars the HARM targeting system hears
}

class ISA_FC_TargetPod
{
	protected static const float XR_TIME = 3;          // [s] of a steady picture before it is sharpened
	protected static const float REACH = 40000;        // [m]
	protected static const float LASER_REACH = 20000;
	protected static const float SEARCH = 20;          // [deg] round the line of sight the spot tracker looks

	bool m_bAboard;
	float m_fPowered;                    // [s] since it was switched on
	float m_fStartTime = 60;
	bool m_bOverride;                    // held in standby
	bool m_bAir;                         // air to air
	ISA_FC_EPodTrack m_eTrack = ISA_FC_EPodTrack.SLAVE;
	ISA_FC_EPodSensor m_eSensor = ISA_FC_EPodSensor.WHOT;
	protected int m_iFlirFov;            // wide, narrow
	protected int m_iTvFov;              // wide, picture in picture, full
	bool m_bXr;
	protected float m_fXr;
	float m_fZoom = 1;
	bool m_bSnowplow;
	protected float m_fSnowAcross;       // [deg] from the heading
	protected float m_fSnowDown = 10;    // [deg] below the horizon
	bool m_bLst;                         // laser spot tracker
	bool m_bSpotFound;
	protected int m_iSpot = -1;
	vector m_vPoint;                     // what is in the middle of the picture
	protected vector m_vDrift;           // how that moves
	RplId m_Target = RplId.Invalid();    // point track
	bool m_bMasked;                      // the own aircraft is in the way
	bool m_bFree;                        // nothing is designated: what it is given to look at is only where it starts
	bool m_bTarget;                      // what it is given to look at is a designated target
	protected bool m_bKeep;              // it has had one, and stays on it when the designation goes
	protected bool m_bMoved;             // the crew has laid it somewhere of their own
	float m_fRange;                      // [m]
	protected bool m_bSlewing;
	protected float m_fSlewed;           // [s] the cursor has been held
	protected bool m_bAcquire;           // point track: take what is in the middle once the cursor is let go

	//------------------------------------------------------------------------------------------------
	bool Ready()
	{
		return m_bAboard && m_fPowered >= m_fStartTime;
	}

	//! \return true while it has a picture
	bool Active()
	{
		return Ready() && !m_bOverride;
	}

	//! Share of the start up done, 0..1
	float Warm()
	{
		return Math.Clamp(m_fPowered / Math.Max(1, m_fStartTime), 0, 1);
	}

	vector Direction(vector eye)
	{
		vector way = m_vPoint - eye;
		if (way.LengthSq() < 1)
			return vector.Forward;
		return way.Normalized();
	}

	//! \return true once the extended range processing shows
	bool Sharp()
	{
		return m_bXr && m_fXr >= XR_TIME;
	}

	//! The optics alone: 3.6 and 1 degree of the heat camera, half a degree of the daylight camera
	protected float Optics()
	{
		if (m_eSensor == ISA_FC_EPodSensor.TV)
		{
			if (m_iTvFov == 2)
				return 0.5;
			if (m_iTvFov == 1)
				return 1;
			return 3.6;
		}
		if (m_iFlirFov == 1)
			return 1;
		return 3.6;
	}

	//! Field of view of the picture [deg]
	float View()
	{
		if (Sharp())
			return Optics() / 3;
		return Optics() / m_fZoom;
	}

	//! The daylight camera in the middle of the heat picture
	bool Inset()
	{
		return m_eSensor == ISA_FC_EPodSensor.TV && m_iTvFov == 1;
	}

	string ViewName()
	{
		if (m_eSensor == ISA_FC_EPodSensor.TV)
		{
			array<string> tv = {"TV WIDE", "TV PIP", "TV"};
			return tv[m_iTvFov];
		}
		if (m_iFlirFov == 1)
			return "NARO";
		return "WIDE";
	}

	void CycleSensor()
	{
		m_eSensor = (m_eSensor + 1) % 3;
		m_fXr = 0;
	}

	//! \param step 1 the next field of view, -1 the one before
	void CycleFov(int step)
	{
		if (m_eSensor == ISA_FC_EPodSensor.TV)
			m_iTvFov = (m_iTvFov + step + 3) % 3;
		else
			m_iFlirFov = (m_iFlirFov + step + 2) % 2;
		m_fXr = 0;
	}

	void ToggleXr()
	{
		m_bXr = !m_bXr;
		m_fXr = 0;
		// the variable zoom and the processing do not go together
		if (m_bXr)
			m_fZoom = 1;
	}

	void Zoom(float way, float dt)
	{
		if (!m_bXr)
			m_fZoom = Math.Clamp(m_fZoom * Math.Pow(2, way * 1.4 * dt), 1, 32);     // by the same share each second, up to 32 times
	}

	//------------------------------------------------------------------------------------------------
	//! Back to the system point of interest
	void Slave()
	{
		m_eTrack = ISA_FC_EPodTrack.SLAVE;
		m_Target = RplId.Invalid();
		m_bAcquire = false;
		m_bLst = false;
		m_bSpotFound = false;
		m_vDrift = vector.Zero;
		m_bMoved = false;
		m_bKeep = false;
	}

	void TrackArea()
	{
		if (m_bAir)
			return;
		m_eTrack = ISA_FC_EPodTrack.AREA;
		m_Target = RplId.Invalid();
		m_bSnowplow = false;
		m_bAcquire = false;
		m_vDrift = vector.Zero;
	}

	void TrackInertial()
	{
		if (m_bAir)
			return;
		m_eTrack = ISA_FC_EPodTrack.INR;
		m_Target = RplId.Invalid();
		m_bSnowplow = false;
		m_bAcquire = false;
	}

	//! Takes the object in the middle of the picture. Without one the ground is held instead
	void TrackPoint(vector eye)
	{
		float now = ISA_FC_Sensor.Now();
		vector way = Direction(eye);
		float best = Math.Cos(Math.Max(0.4, View() * 0.2) * Math.DEG2RAD);
		RplId found = RplId.Invalid();
		foreach (ISA_FC_Target target : ISA_FC_Contacts.s_aTargets)
		{
			if (target.IsAir() != m_bAir)
				continue;
			vector to = target.At(now) - eye;
			float on = vector.Dot(to.Normalized(), way);
			if (on > best)
			{
				best = on;
				found = target.m_Id;
			}
		}
		m_bSnowplow = false;
		m_bAcquire = false;
		if (found == RplId.Invalid())
		{
			TrackArea();
			return;
		}
		m_eTrack = ISA_FC_EPodTrack.POINT;
		m_Target = found;
	}

	void ToggleSnowplow()
	{
		if (m_bAir)
			return;
		bool on = !m_bSnowplow;
		Slave();
		m_bSnowplow = on;
		m_fSnowAcross = 0;
		m_fSnowDown = 10;
	}

	void ToggleSpotTracker()
	{
		if (m_bAir)
			return;
		bool on = !m_bLst;
		Slave();
		m_bLst = on;
	}

	//------------------------------------------------------------------------------------------------
	//! The cursor keys. \return true if the line of sight moved
	bool Slew(BaseWorld world, vector eye, float across, float away, float dt)
	{
		m_bSlewing = Math.AbsFloat(across) > 0.1 || Math.AbsFloat(away) > 0.1;
		if (!m_bSlewing || !Active())
		{
			m_fSlewed = 0;
			return false;
		}
		// in pictures a second: slow for a touch, to lay it exactly, and six times as fast held on
		m_fSlewed += dt;
		float rate = View() * (0.8 + 4 * ISA_FC_Math.Share(m_fSlewed, 0.2, 1.2)) * dt;
		m_bMoved = true;
		m_fXr = 0;
		m_bLst = false;
		m_bSpotFound = false;
		if (m_bSnowplow)
		{
			rate = Math.Max(rate, 4 * dt);
			m_fSnowAcross = Math.Clamp(m_fSnowAcross + across * rate, -60, 60);
			m_fSnowDown = Math.Clamp(m_fSnowDown - away * rate, 2, 80);
			return true;
		}
		if (m_eTrack == ISA_FC_EPodTrack.POINT)
		{
			m_Target = RplId.Invalid();
			m_bAcquire = true;
		}
		vector way = Direction(eye);
		float range = vector.Distance(m_vPoint, eye);
		vector right = ISA_FC_Math.Cross(vector.Up, way);
		right.Normalize();
		vector up = ISA_FC_Math.Cross(way, right);
		way = way + right * (across * rate * Math.DEG2RAD) + up * (away * rate * Math.DEG2RAD);
		way.Normalize();
		if (m_bAir)
		{
			m_vPoint = eye + way * range;
			return true;
		}
		way[1] = Math.Min(way[1], ISA_FC_MaverickSight.Highest(world, eye));
		way.Normalize();
		m_vPoint = ISA_FC_MaverickSight.Ground(world, eye, way);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \param air the master mode is an air to air one
	//! \param aim what the pod looks at while it is slaved
	void Update(BaseWorld world, ISA_FC_State state, vector eye, float dt, bool air, vector aim)
	{
		if (!m_bAboard)
		{
			m_fPowered = 0;
			m_bSpotFound = false;
			Slave();
			return;
		}
		m_fPowered += dt;
		if (air != m_bAir)
		{
			m_bAir = air;
			m_bSnowplow = false;
			// changing over between air and ground it goes on looking at what it was on
			bool stayed = m_bKeep || m_bMoved || m_eTrack != ISA_FC_EPodTrack.SLAVE;
			Slave();
			m_bKeep = stayed;
		}
		if (!Active())
		{
			m_bMasked = false;
			return;
		}

		float now = ISA_FC_Sensor.Now();
		vector before = m_vPoint;
		if (m_bSnowplow)
		{
			vector ahead = ISA_FC_Radar.Level(state);
			vector aside = Vector(ahead[2], 0, -ahead[0]);
			float turn = m_fSnowAcross * Math.DEG2RAD;
			float down = m_fSnowDown * Math.DEG2RAD;
			vector way = (ahead * Math.Cos(turn) + aside * Math.Sin(turn)) * Math.Cos(down) - vector.Up * Math.Sin(down);
			m_vPoint = ISA_FC_MaverickSight.Ground(world, eye, way);
		}
		else if (m_bLst)
		{
			Search(world, eye, aim);
		}
		else if (m_eTrack == ISA_FC_EPodTrack.SLAVE)
		{
			if (m_bTarget && !m_bSlewing)
			{
				m_vPoint = aim;
				m_bKeep = true;
				m_bMoved = false;
			}
			else if (!m_bSlewing && !(m_bFree && (m_bKeep || m_bMoved)))
				m_vPoint = aim;
		}
		else if (m_eTrack == ISA_FC_EPodTrack.POINT)
		{
			if (m_bAcquire && !m_bSlewing)
				TrackPoint(eye);
			else if (m_Target != RplId.Invalid())
			{
				ISA_FC_Target held = ISA_FC_Contacts.Find(m_Target);
				if (held)
				{
					m_vPoint = held.At(now);
					m_vDrift = held.m_vVelocity;
				}
				else if (m_bAir)
					Slave();
				else
					TrackInertial();
			}
		}
		else if (m_eTrack == ISA_FC_EPodTrack.INR && !m_bSlewing)
		{
			m_vPoint = m_vPoint + m_vDrift * dt;
		}
		if (m_eTrack == ISA_FC_EPodTrack.INR && m_bSlewing && dt > 0)
			m_vDrift = (m_vPoint - before) * (1 / dt);

		m_fRange = vector.Distance(m_vPoint, eye);
		m_bMasked = Masked(state, Direction(eye));
		// what cannot be seen cannot be held: it coasts
		if (m_bMasked && (m_eTrack == ISA_FC_EPodTrack.POINT || m_eTrack == ISA_FC_EPodTrack.AREA))
		{
			if (m_bAir)
				Slave();
			else
				TrackInertial();
		}

		if (m_bXr && m_eTrack != ISA_FC_EPodTrack.SLAVE && !m_bSlewing)
			m_fXr += dt;
		else
			m_fXr = 0;
	}

	//! The turret hangs under the intake, right of the centre line: what is above and behind is hidden
	protected bool Masked(ISA_FC_State state, vector way)
	{
		float right = vector.Dot(way, state.m_vRight);
		float up = vector.Dot(way, state.m_vUp);
		float front = vector.Dot(way, state.m_vForward);
		return up > 0.42 || front < 0 && up > 0.09 || right < -0.7 && up > -0.1;
	}

	//! \return true if the laser can lie on the point
	bool CanLase(BaseWorld world, vector eye)
	{
		return Active() && !m_bAir && !m_bMasked && m_fRange < LASER_REACH
			&& ISA_FC_Sensor.GroundClear(world, eye, m_vPoint + vector.Up * 2);
	}

	//! The spot tracker looks for someone else's laser round where the system point is
	protected void Search(BaseWorld world, vector eye, vector aim)
	{
		int own = -1;
		PlayerController player = GetGame().GetPlayerController();
		if (player)
			own = player.GetPlayerId();
		if (m_bSpotFound)
		{
			ISA_FC_Spot held = ISA_FC_Laser.s_Heard.Of(m_iSpot);
			if (held)
			{
				m_vPoint = held.m_vPosition;
				return;
			}
			// lost: it stays on the last place and looks again from there
			m_bSpotFound = false;
		}
		else
		{
			m_vPoint = aim;
		}
		vector way = Direction(eye);
		float widest = Math.Cos(SEARCH * Math.DEG2RAD);
		foreach (ISA_FC_Spot spot : ISA_FC_Laser.s_Heard.m_aSpots)
		{
			vector to = spot.m_vPosition - eye;
			if (spot.m_iOwner == own || spot.m_iCode != ISA_FC_Laser.s_iLstCode || to.Length() > REACH || vector.Dot(to.Normalized(), way) < widest)
				continue;
			if (!ISA_FC_Sensor.GroundClear(world, eye, spot.m_vPosition + vector.Up * 2))
				continue;
			m_bSpotFound = true;
			m_iSpot = spot.m_iOwner;
			m_vPoint = spot.m_vPosition;
			return;
		}
	}
}

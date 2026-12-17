//! The fire control radar, after the AN/APG-68(V)9 of the F-16C. A mechanically steered antenna: a target is only
//! updated when the beam passes over it. Air returns depend on aspect, external stores and the terrain in the beam.
//!
//! Air: range while search (with situation awareness once a target is picked), track while scan, velocity search,
//! single target track, and the air combat modes that lock the first thing they find. Ground: map (terrain and what
//! stands), synthetic aperture image, moving target and sea. Air to ground ranging only serves the sights.

enum ISA_FC_ERadar
{
	RWS,
	TWS,
	VS,        // velocity search
	ACM20,
	ACM60,
	BORE,
	GM,
	SAR,
	GMT,
	SEA,
	AGR
}

//! A return or a track
class ISA_FC_Track
{
	RplId m_Id;
	vector m_vPosition;
	vector m_vVelocity;
	vector m_vForward;
	int m_iFlags;
	int m_iHits;
	float m_fPainted;
	float m_fChecked = -1;            // last sensor report tested in single target track
	bool m_bConfirmed;
	float m_fQuality = 1;
	bool m_bCoasting;

	void SetQuality(float quality)
	{
		m_fQuality = Math.Clamp(quality, 0, 1);
		// Separate thresholds keep brief dropouts from toggling the symbol on every update.
		if (m_fQuality <= 0.8)
			m_bCoasting = true;
		else if (m_fQuality >= 0.95)
			m_bCoasting = false;
	}

	vector At(float now)
	{
		return m_vPosition + m_vVelocity * (now - m_fPainted);
	}
}

class ISA_FC_Radar
{
	static const float MILE = 1852;
	protected static const float BAR_SPACING = 2.2;     // [deg]
	protected static const float BEAM_HALF = 1.6;       // [deg] in azimuth
	protected static const float BAR_HALF = 2.4;        // [deg] in elevation
	protected static const float MOVING = 4;            // [m/s] a vehicle this fast shows as moving
	protected static const float STALE_LOCK = 2;        // [s] a single target track not seen is lost
	protected static const float DWELL = 1;             // [s] between the looks at the target in situation awareness

	protected ref ISA_FC_RadarData m_Data;
	ISA_FC_ERadar m_eMode = ISA_FC_ERadar.RWS;
	bool m_bRadiating;

	int m_iScale = 2;                    // of the range scales
	int m_iAzimuth = 60;                 // half width of the scan chosen [deg]
	int m_iBars = 4;
	float m_fElevation;                  // antenna knob [deg] above the horizon
	float m_fCursorAzimuth;              // [deg]
	float m_fCursorRange = 0.5;          // share of the range scale

	// the antenna as it stands, for the display
	float m_fAntennaAzimuth;
	float m_fAntennaElevation;
	protected int m_iDirection = 1;
	protected int m_iBar;

	ref array<ref ISA_FC_Track> m_aTracks = {};
	RplId m_Bug = RplId.Invalid();       // the target of interest
	bool m_bSingle;                      // single target track (or a locked ground target)
	protected float m_fDwell;
	protected float m_fAcmWait;
	protected RplId m_Rejected = RplId.Invalid();
	protected float m_fRejectedUntil;

	// ground pictures
	ref ISA_FC_GroundMap m_Map = new ISA_FC_GroundMap();
	ref ISA_FC_SarPatch m_Sar = new ISA_FC_SarPatch();
	bool m_bImage;                       // there is a synthetic aperture image
	float m_fPatchX;                     // cursor on it, -0.5..0.5 to the right
	float m_fPatchY;                     // and away
	protected bool m_bPatchWanted;

	protected ref ISA_FC_State m_Own;
	protected float m_fNow;

	//------------------------------------------------------------------------------------------------
	void ISA_FC_Radar(ISA_FC_RadarData data)
	{
		m_Data = data;
	}

	bool IsAirMode()
	{
		return m_eMode <= ISA_FC_ERadar.BORE;
	}

	bool IsGroundMode()
	{
		return m_eMode >= ISA_FC_ERadar.GM && m_eMode <= ISA_FC_ERadar.SEA;
	}

	//! \return true while the picture is closing speed over azimuth, with no range
	bool IsVelocityPicture()
	{
		return m_eMode == ISA_FC_ERadar.VS && !m_bSingle;
	}

	//! Closing speed of a track [m/s]
	float Closure(ISA_FC_Track track)
	{
		vector sight = track.At(m_fNow) - m_Own.m_vPosition;
		sight.Normalize();
		return vector.Dot(m_Own.m_vVelocity - track.m_vVelocity, sight);
	}

	bool IsCombatMode()
	{
		return m_eMode >= ISA_FC_ERadar.ACM20 && m_eMode <= ISA_FC_ERadar.BORE;
	}

	float ScaleMiles()
	{
		if (IsCombatMode() && m_eMode != ISA_FC_ERadar.BORE)
			return 10;
		array<int> scales = {5, 10, 20, 40, 80, 160};
		return scales[Math.ClampInt(m_iScale, 0, 5)];
	}

	//! \return half width of the scan now [deg]: narrowed onto the target in track while scan
	int Azimuth()
	{
		if (m_eMode == ISA_FC_ERadar.TWS && m_Bug != RplId.Invalid())
			return 25;
		if (m_Bug != RplId.Invalid() && m_eMode == ISA_FC_ERadar.RWS)
			return 30;
		return m_iAzimuth;
	}

	int Bars()
	{
		if (IsGroundMode())
			return 1;
		if (m_eMode == ISA_FC_ERadar.TWS && m_Bug != RplId.Invalid())
			return 3;
		return m_iBars;
	}

	//! Middle of the scan in azimuth [deg]
	float ScanCentre()
	{
		int half = Azimuth();
		if (half >= 60)
			return 0;
		float centre = m_fCursorAzimuth;
		ISA_FC_Track bug = Find(m_Bug);
		if (bug && m_eMode == ISA_FC_ERadar.TWS)
		{
			float az, el;
			Angles(m_Own, bug.At(m_fNow) - m_Own.m_vPosition, false, az, el);
			centre = az;
		}
		return Math.Clamp(centre, -60 + half, 60 - half);
	}

	ISA_FC_Track Find(RplId id)
	{
		if (id == RplId.Invalid())
			return null;
		foreach (ISA_FC_Track track : m_aTracks)
		{
			if (track.m_Id == id)
				return track;
		}
		return null;
	}

	ISA_FC_Track Bugged()
	{
		return Find(m_Bug);
	}

	//------------------------------------------------------------------------------------------------
	//! Azimuth and elevation of a direction [deg]. Body: from the nose; else from the heading and the horizon
	static void Angles(ISA_FC_State own, vector way, bool body, out float azimuth, out float elevation)
	{
		if (body)
		{
			float x = vector.Dot(way, own.m_vRight);
			float y = vector.Dot(way, own.m_vUp);
			float z = vector.Dot(way, own.m_vForward);
			azimuth = Math.Atan2(x, z) * Math.RAD2DEG;
			elevation = Math.Atan2(y, Math.Sqrt(x * x + z * z)) * Math.RAD2DEG;
			return;
		}
		vector ahead = Level(own);
		vector aside = Vector(ahead[2], 0, -ahead[0]);
		float right = vector.Dot(way, aside);
		float forth = vector.Dot(way, ahead);
		azimuth = Math.Atan2(right, forth) * Math.RAD2DEG;
		elevation = Math.Atan2(way[1], Math.Sqrt(right * right + forth * forth)) * Math.RAD2DEG;
	}

	//! The heading as a level direction
	static vector Level(ISA_FC_State own)
	{
		vector ahead = Vector(own.m_vForward[0], 0, own.m_vForward[2]);
		if (ahead.LengthSq() < 0.0004)
			ahead = Vector(own.m_vUp[0], 0, own.m_vUp[2]) * -ISA_FC_Math.Sign(own.m_vForward[1]);
		ahead.Normalize();
		return ahead;
	}

	//------------------------------------------------------------------------------------------------
	protected static float Smooth(float x)
	{
		x = Math.Clamp(x, 0, 1);
		return x * x * (3 - 2 * x);
	}

	protected float Surface(vector at)
	{
		return ISA_FC_Sensor.Surface(GetGame().GetWorld(), at);
	}

	//! Game approximation. Sample beneath the return and twice beyond it; terrain masking is handled by the server.
	protected float Background(vector way, float range)
	{
		float spread = Math.Max(1, range * Math.Tan(BAR_HALF * Math.DEG2RAD));
		float clutter = Smooth(-way[1] / spread);
		float step = Math.Min(0.125, 2000 / Math.Max(range, 1));
		for (int i = 0; i < 3 && clutter < 1; i++)
		{
			float factor = 1 + i * step;
			vector at = m_Own.m_vPosition + way * factor;
			float clearance = at[1] - Surface(at);
			clutter = Math.Max(clutter, 1 - Smooth(clearance / (spread * factor)));
		}
		return clutter;
	}

	//! Can the beam see it at all, wherever it is pointed now: antenna travel, range and the ground behind
	protected bool Detectable(ISA_FC_Target target, bool certain)
	{
		vector way = target.At(m_fNow) - m_Own.m_vPosition;
		float range = way.Length();
		float az, el;
		Angles(m_Own, way, true, az, el);
		if (Math.AbsFloat(az) > m_Data.m_fGimbal || Math.AbsFloat(el) > m_Data.m_fGimbal)
			return false;

		float speed = target.m_vVelocity.Length();
		if (IsGroundMode())
		{
			if (target.IsAir() || range > ScaleMiles() * MILE * 1.05)
				return false;
			if (m_eMode == ISA_FC_ERadar.SEA)
				return ISA_FC_Sensor.IsWater(GetGame().GetWorld(), target.m_vPosition);
			if (m_eMode == ISA_FC_ERadar.GMT)
				return speed >= MOVING;
			return speed < MOVING;
		}

		if (!target.IsAir() || m_fNow - target.m_fTime > 0.6)
			return false;
		vector sight = way.Normalized();
		float rangeScale = MILE * Math.Pow(Math.Max(0.1, target.Section()) / 5, 0.25);
		if (m_Data.m_fMaxDetectRange > 0 && range >= m_Data.m_fMaxDetectRange * rangeScale)
			return false;
		float limit = m_Data.m_fDetectRange * rangeScale;
		// a jammer hides it until its echo is stronger than the noise: the burn-through range
		if (target.IsJamming())
			limit *= ISA_FC_Ecm.BURN_THROUGH;
		float coming = -vector.Dot(target.m_vVelocity, sight);
		float band = m_Data.m_fClutterSpeed / 1.94384;
		if (IsVelocityPicture())
		{
			// velocity search: only what comes this way, but farther out
			if (coming < band)
				return false;
			limit *= 1.3;
		}
		if (range >= limit * 1.1)
			return false;
		float clutter = Background(way, range);
		limit *= Math.Lerp(1, m_Data.m_fLookDown, clutter);
		if (band > 0)
			limit *= 1 - clutter * (1 - Smooth(Math.AbsFloat(coming) / (1.5 * band)));
		if (certain)
			return range < limit * 1.1;
		return range < limit * (0.8 + 0.3 * Math.RandomFloat01());
	}

	//! The beam has passed over it
	protected void Paint(ISA_FC_Target target)
	{
		ISA_FC_Track track = Find(target.m_Id);
		if (!track)
		{
			// track while scan has only so many files
			if (m_eMode == ISA_FC_ERadar.TWS && m_aTracks.Count() >= m_Data.m_iTracks)
				return;
			track = new ISA_FC_Track();
			track.m_Id = target.m_Id;
			m_aTracks.Insert(track);
		}
		track.m_vPosition = target.At(m_fNow);
		track.m_vVelocity = target.m_vVelocity;
		track.m_vForward = target.m_vForward;
		track.m_iFlags = target.m_iFlags;
		track.m_fPainted = m_fNow;
		track.m_fChecked = target.m_fTime;
		track.m_bConfirmed = true;
		if (!m_bSingle)
			track.SetQuality(1);
		track.m_iHits++;
	}

	//------------------------------------------------------------------------------------------------
	void Update(ISA_FC_State own, float dt, bool radiate)
	{
		m_Own = own;
		m_fNow = ISA_FC_Sensor.Now();
		m_bRadiating = radiate && m_eMode != ISA_FC_ERadar.AGR;
		if (!m_bRadiating)
		{
			Clear();
			return;
		}

		if (m_eMode == ISA_FC_ERadar.SAR)
			TakeImage();
		else if (m_bSingle)
			Hold(dt);
		else if (IsCombatMode())
			Acquire(dt);
		else
			Sweep(dt);

		Age();
		Bump();
	}

	//! Synthetic aperture: a patch is taken where the map cursor stood
	protected void TakeImage()
	{
		BaseWorld world = GetGame().GetWorld();
		if (m_bPatchWanted)
		{
			m_bPatchWanted = false;
			m_bImage = false;
			float azimuth = m_fCursorAzimuth * Math.DEG2RAD;
			vector ahead = Level(m_Own);
			vector aside = Vector(ahead[2], 0, -ahead[0]);
			float range = m_fCursorRange * ScaleMiles() * MILE;
			vector centre = m_Own.m_vPosition + ahead * (Math.Cos(azimuth) * range) + aside * (Math.Sin(azimuth) * range);
			centre[1] = ISA_FC_Sensor.Surface(world, centre);
			// dead ahead and out of the antenna's travel no image can be formed
			if (Math.AbsFloat(m_fCursorAzimuth) < ISA_FC_SarPatch.BLIND)
				return;
			m_Sar.Start(centre, m_Own.m_vPosition);
			m_bImage = true;
			m_fPatchX = 0;
			m_fPatchY = 0;
		}
		if (!m_bImage)
			return;
		if (!m_Sar.Done())
			m_Sar.Build(world);
		float az, el;
		Angles(m_Own, m_Sar.m_vCentre - m_Own.m_vPosition, false, az, el);
		m_fAntennaAzimuth = Math.Clamp(az, -m_Data.m_fGimbal, m_Data.m_fGimbal);
		m_fAntennaElevation = el;
	}

	//! \return the ground under the cursor of the image
	vector PatchPoint()
	{
		vector at = m_Sar.Point(m_fPatchX, m_fPatchY);
		at[1] = ISA_FC_Sensor.Surface(GetGame().GetWorld(), at);
		return at;
	}

	//! A new image where the cursor of the old one is
	void Retake()
	{
		if (m_eMode != ISA_FC_ERadar.SAR || !m_bImage || !m_Own)
			return;
		float az, el;
		vector way = PatchPoint() - m_Own.m_vPosition;
		Angles(m_Own, way, false, az, el);
		m_fCursorAzimuth = Math.Clamp(az, -60, 60);
		m_fCursorRange = Math.Clamp(Math.Sqrt(way[0] * way[0] + way[2] * way[2]) / (ScaleMiles() * MILE), 0.04, 1);
		m_bPatchWanted = true;
	}

	//! Single target track: the antenna stays on it
	protected void Hold(float dt)
	{
		ISA_FC_Track track = Find(m_Bug);
		if (!track)
		{
			Release();
			return;
		}
		ISA_FC_Target target = ISA_FC_Contacts.Find(m_Bug);
		if (IsAirMode())
		{
			// The contacts feed is slower than the cockpit. Extrapolating a packet is not a new hit.
			if (target && target.m_fTime > track.m_fChecked)
			{
				track.m_fChecked = target.m_fTime;
				track.m_bConfirmed = Detectable(target, true);
				if (track.m_bConfirmed)
					Paint(target);
			}
			bool fresh = target && track.m_bConfirmed && m_fNow - track.m_fChecked <= 0.4;
			if (fresh)
				track.SetQuality(track.m_fQuality + dt);
			else
				track.SetQuality(track.m_fQuality - dt / STALE_LOCK);
			if (track.m_fQuality <= 0 || m_fNow - track.m_fPainted > STALE_LOCK)
			{
				Release();
				m_aTracks.RemoveItem(track);
				return;
			}
		}
		else if (target && !target.IsAir())
			Paint(target);
		else if (m_fNow - track.m_fPainted > STALE_LOCK)
		{
			Release();
			return;
		}
		float az, el;
		Angles(m_Own, track.At(m_fNow) - m_Own.m_vPosition, false, az, el);
		m_fAntennaAzimuth = az;
		m_fAntennaElevation = el;
	}

	//! Air combat modes: a small volume close ahead, the first one found is locked
	protected void Acquire(float dt)
	{
		// the antenna runs through its volume, for the display
		float half = 15;
		float low = -16;
		float high = 4;
		if (m_eMode == ISA_FC_ERadar.ACM60)
		{
			half = 5;
			low = -7;
			high = 53;
		}
		if (m_eMode == ISA_FC_ERadar.BORE)
		{
			m_fAntennaAzimuth = 0;
			m_fAntennaElevation = -3;
		}
		else
		{
			float phase = m_fNow * 3;
			m_fAntennaAzimuth = Math.Sin(phase * 4) * half;
			m_fAntennaElevation = low + (high - low) * (0.5 + 0.5 * Math.Sin(phase));
		}

		m_fAcmWait += dt;
		if (m_fAcmWait < 0.6)
			return;
		ISA_FC_Target best;
		float nearest = ScaleMiles() * MILE;
		foreach (ISA_FC_Target target : ISA_FC_Contacts.s_aTargets)
		{
			if (target.m_Id == m_Rejected && m_fNow < m_fRejectedUntil)
				continue;
			vector way = target.At(m_fNow) - m_Own.m_vPosition;
			float range = way.Length();
			if (range >= nearest)
				continue;
			float az, el;
			Angles(m_Own, way, true, az, el);
			bool inside;
			if (m_eMode == ISA_FC_ERadar.BORE)
				inside = Math.AbsFloat(az) < 3 && Math.AbsFloat(el + 3) < 3;
			else
				inside = Math.AbsFloat(az) < half && el > low && el < high;
			if (!inside || !Detectable(target, true))
				continue;
			best = target;
			nearest = range;
		}
		if (!best)
			return;
		Paint(best);
		m_Bug = best.m_Id;
		m_bSingle = true;
	}

	//! Search: the antenna goes to and fro, a bar at a time
	protected void Sweep(float dt)
	{
		float half = Azimuth();
		float centre = ScanCentre();
		int bars = Bars();
		bool ground = IsGroundMode();

		float elevation = m_fElevation;
		ISA_FC_Track bug = Find(m_Bug);
		if (bug && m_eMode == ISA_FC_ERadar.TWS)
		{
			float bugAz;
			Angles(m_Own, bug.At(m_fNow) - m_Own.m_vPosition, false, bugAz, elevation);
		}

		float before = Math.Clamp(m_fAntennaAzimuth, centre - half, centre + half);
		float after = before + m_iDirection * m_Data.m_fScanSpeed * dt;
		if (after >= centre + half || after <= centre - half)
		{
			after = Math.Clamp(after, centre - half, centre + half);
			m_iDirection = -m_iDirection;
			m_iBar++;
		}
		m_iBar = m_iBar % bars;
		m_fAntennaAzimuth = after;
		m_fAntennaElevation = elevation + (m_iBar - (bars - 1) * 0.5) * BAR_SPACING;

		float from = Math.Min(before, after) - BEAM_HALF;
		float to = Math.Max(before, after) + BEAM_HALF;
		if (ground)
			m_Map.Paint(GetGame().GetWorld(), m_Own.m_vPosition, Level(m_Own), ScaleMiles() * MILE, from, to);
		foreach (ISA_FC_Target target : ISA_FC_Contacts.s_aTargets)
		{
			float az, el;
			Angles(m_Own, target.At(m_fNow) - m_Own.m_vPosition, false, az, el);
			if (az < from || az > to)
				continue;
			// on the ground the antenna is laid onto the surface by itself
			if (!ground && Math.AbsFloat(el - m_fAntennaElevation) > BAR_HALF)
				continue;
			ISA_FC_Track known = Find(target.m_Id);
			if (known && (m_fNow - known.m_fPainted < 0.4 || (!ground && target.m_fTime <= known.m_fChecked)))
				continue;
			if (Detectable(target, false))
				Paint(target);
		}

		// situation awareness: between the bars a look at the target of interest
		if (m_eMode != ISA_FC_ERadar.TWS && m_Bug != RplId.Invalid())
		{
			m_fDwell -= dt;
			ISA_FC_Target held = ISA_FC_Contacts.Find(m_Bug);
			if (m_fDwell <= 0 && held)
			{
				m_fDwell = DWELL;
				if ((ground || !bug || held.m_fTime > bug.m_fChecked) && Detectable(held, true))
					Paint(held);
			}
		}
	}

	protected void Age()
	{
		float memory = m_Data.m_fTrackMemory;
		float sweepTime = Azimuth() * 2 * Bars() / Math.Max(1, m_Data.m_fScanSpeed);
		if (m_eMode == ISA_FC_ERadar.RWS || m_eMode == ISA_FC_ERadar.VS || IsGroundMode())
		{
			// returns stay about as long as the next frame of the scan takes
			memory = Math.Max(3, sweepTime * 2);
		}
		for (int i = m_aTracks.Count() - 1; i >= 0; i--)
		{
			ISA_FC_Track track = m_aTracks[i];
			float keep = memory;
			if (track.m_Id == m_Bug)
				keep = Math.Min(m_Data.m_fTrackMemory, Math.Max(memory, 4));
			float age = m_fNow - track.m_fPainted;
			if (IsAirMode() && !(m_bSingle && track.m_Id == m_Bug))
			{
				// A routine interval between sweeps is not a lost return.
				float revisit = sweepTime;
				if (track.m_Id == m_Bug && m_eMode == ISA_FC_ERadar.RWS)
					revisit = DWELL;
				track.SetQuality(1 - ISA_FC_Math.Share(age, Math.Min(revisit, keep * 0.8), keep));
			}
			if (age <= keep)
				continue;
			if (track.m_Id == m_Bug)
				Release();
			m_aTracks.Remove(i);
		}
	}

	//! The range scale follows the target of interest, and close in it is taken into single target track
	protected void Bump()
	{
		ISA_FC_Track bug = Find(m_Bug);
		if (!bug)
		{
			m_bSingle = false;
			return;
		}
		float miles = vector.Distance(bug.At(m_fNow), m_Own.m_vPosition) / MILE;
		if (miles > ScaleMiles() * 0.9 && m_iScale < 5)
			m_iScale++;
		else if (miles < ScaleMiles() * 0.4 && m_iScale > 0)
			m_iScale--;
		if (!m_bSingle && m_eMode == ISA_FC_ERadar.RWS && miles < 3)
			m_bSingle = true;
	}

	//------------------------------------------------------------------------------------------------
	void Clear()
	{
		m_aTracks.Clear();
		Release();
	}

	//! Lets the target of interest go
	void Release()
	{
		m_Bug = RplId.Invalid();
		m_bSingle = false;
		m_fAcmWait = 0;
	}

	void SetMode(ISA_FC_ERadar mode)
	{
		if (mode == m_eMode)
			return;
		bool air = IsAirMode();
		m_eMode = mode;
		// a lock is carried between the air modes only
		if (air != IsAirMode() || !IsAirMode())
			Clear();
		// velocity search holds no target unless in single target track
		if (mode == ISA_FC_ERadar.VS && !m_bSingle)
			Release();
		if (!IsAirMode())
			m_iScale = Math.ClampInt(m_iScale, 1, 5);
		m_Map.Clear();
		m_bImage = false;
		m_bPatchWanted = mode == ISA_FC_ERadar.SAR;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the track under the cursor, null if none
	protected ISA_FC_Track UnderCursor()
	{
		if (!m_Own)
			return null;
		ISA_FC_Track best;
		float nearest = 0.12;
		foreach (ISA_FC_Track track : m_aTracks)
		{
			vector way = track.At(m_fNow) - m_Own.m_vPosition;
			float az, el;
			Angles(m_Own, way, false, az, el);
			float dx = (az - m_fCursorAzimuth) / 120;
			float dy = way.Length() / (ScaleMiles() * MILE) - m_fCursorRange;
			if (IsVelocityPicture())
				dy = Closure(track) * 1.94384 / 1200 - m_fCursorRange;
			float off = Math.Sqrt(dx * dx + dy * dy);
			if (off < nearest)
			{
				best = track;
				nearest = off;
			}
		}
		return best;
	}

	//! Target management forward. \return false if there was nothing to take
	bool Designate()
	{
		if (!m_bRadiating || m_eMode == ISA_FC_ERadar.SAR)
			return false;
		if (IsCombatMode())
		{
			SetMode(ISA_FC_ERadar.BORE);
			return true;
		}
		ISA_FC_Track track = UnderCursor();
		ISA_FC_Track bug = Find(m_Bug);
		// again on the one already held: nothing but that one
		if (bug && (!track || track == bug))
		{
			m_bSingle = true;
			return true;
		}
		if (!track)
			return false;
		m_Bug = track.m_Id;
		// on the ground, and out of velocity search, taking one means holding it alone
		m_bSingle = IsGroundMode() || m_eMode == ISA_FC_ERadar.VS;
		m_fDwell = 0;
		return true;
	}

	//! Target management aft
	void Reject()
	{
		if (IsCombatMode())
		{
			m_Rejected = m_Bug;
			m_fRejectedUntil = m_fNow + 3;
			Clear();
			return;
		}
		if (m_bSingle && m_eMode == ISA_FC_ERadar.VS)
			Release();
		else if (m_bSingle && IsAirMode())
			m_bSingle = false;
		else if (m_Bug != RplId.Invalid())
			Release();
		else
			m_aTracks.Clear();
	}

	//! Target management right: the next track by range becomes the one of interest
	void Step()
	{
		if (!m_bRadiating || m_bSingle || m_eMode == ISA_FC_ERadar.VS)
			return;
		float after = -1;
		ISA_FC_Track bug = Find(m_Bug);
		if (bug)
			after = vector.Distance(bug.At(m_fNow), m_Own.m_vPosition);
		ISA_FC_Track next;
		ISA_FC_Track first;
		float nextRange = 10000000;
		float firstRange = 10000000;
		foreach (ISA_FC_Track track : m_aTracks)
		{
			if (m_eMode == ISA_FC_ERadar.TWS && track.m_iHits < 2)
				continue;
			float range = vector.Distance(track.At(m_fNow), m_Own.m_vPosition);
			if (range < firstRange)
			{
				first = track;
				firstRange = range;
			}
			if (range > after && range < nextRange)
			{
				next = track;
				nextRange = range;
			}
		}
		if (!next)
			next = first;
		if (next)
			m_Bug = next.m_Id;
	}

	//! \param dx -1..1 azimuth, \param dy -1..1 range
	void Slew(float dx, float dy, float dt)
	{
		if (m_eMode == ISA_FC_ERadar.SAR)
		{
			m_fPatchX = Math.Clamp(m_fPatchX + dx * 0.35 * dt, -0.5, 0.5);
			m_fPatchY = Math.Clamp(m_fPatchY + dy * 0.35 * dt, -0.5, 0.5);
			return;
		}
		m_fCursorAzimuth = Math.Clamp(m_fCursorAzimuth + dx * 40 * dt, -60, 60);
		m_fCursorRange += dy * 0.5 * dt;
		// past the edge the range scale changes
		if (m_fCursorRange > 1)
		{
			m_fCursorRange = 1;
			if (m_iScale < 5 && !IsVelocityPicture())
			{
				m_iScale++;
				m_fCursorRange = 0.55;
			}
		}
		else if (m_fCursorRange < 0.04)
		{
			m_fCursorRange = 0.04;
			if (m_iScale > 0 && (IsAirMode() || m_iScale > 1) && !IsVelocityPicture())
			{
				m_iScale--;
				m_fCursorRange = 0.9;
			}
		}
	}

	void Tilt(float dy, float dt)
	{
		m_fElevation = Math.Clamp(m_fElevation + dy * 8 * dt, -30, 30);
	}

	void StepScale(int way)
	{
		m_iScale = Math.ClampInt(m_iScale + way, 0, 5);
	}

	void CycleAzimuth()
	{
		if (m_iAzimuth == 60)
			m_iAzimuth = 30;
		else if (m_iAzimuth == 30)
			m_iAzimuth = 10;
		else
			m_iAzimuth = 60;
	}

	void CycleBars()
	{
		if (m_iBars == 4)
			m_iBars = 2;
		else if (m_iBars == 2)
			m_iBars = 1;
		else
			m_iBars = 4;
	}

	//! Heights [ft above the sea] the scan covers at the cursor
	void CursorCoverage(float sea, out float low, out float high)
	{
		low = 0;
		high = 0;
		if (!m_Own)
			return;
		float range = m_fCursorRange * ScaleMiles() * MILE;
		float half = (Bars() - 1) * 0.5 * BAR_SPACING + BAR_HALF;
		float own = m_Own.m_vPosition[1] - sea;
		low = (own + range * Math.Tan((m_fElevation - half) * Math.DEG2RAD)) * 3.28084;
		high = (own + range * Math.Tan((m_fElevation + half) * Math.DEG2RAD)) * 3.28084;
	}
}

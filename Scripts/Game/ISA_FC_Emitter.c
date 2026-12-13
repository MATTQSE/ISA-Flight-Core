//! What the guided air to ground missiles home on: radar emitters on the ground and laser spots.

enum ISA_FC_EEmitter
{
	SEARCH,
	SAM,
	GUN,
	UNKNOWN                  // a radar the warning receiver cannot name
}

//! Which radar it is, for the warning receiver: its symbol and its sounds
enum ISA_FC_ERadarModel
{
	GENERIC,                 // told by the kind above; of the kind SAM it is a Nike Hercules
	SA2,
	SA5,
	SA8,
	SA10,
	PATRIOT,
	SA3,
	SA6,
	SA11,
	SA15,
	HAWK,
	// aircraft, for the receiver only: the mod does not have them. Put on whatever is to be heard as one
	MIG21,
	MIG23,
	MIG25,
	MIG29,                   // the Su-27 family is heard the same
	MIG31,
	F4,
	F5,
	F14,
	F15,
	F18,
	MIRAGE
}

[ComponentEditorProps(category: "ISA/FlightCore", description: "A radar an anti radiation missile can home on")]
class ISA_FC_EmitterComponentClass : ScriptComponentClass
{
}

//! Put on anything with a replication component, it is a radar. All of it is decided on the server
class ISA_FC_EmitterComponent : ScriptComponent
{
	[Attribute("1", UIWidgets.ComboBox, "Kind, shown on the weapon page", "", ParamEnumArray.FromEnum(ISA_FC_EEmitter))]
	protected ISA_FC_EEmitter m_eType;
	[Attribute("1", desc: "Radiating from the start")]
	protected bool m_bOn;
	[Attribute("1", desc: "Its crew may shut it down when a missile comes at it")]
	protected bool m_bShutsDown;
	[Attribute("0", UIWidgets.ComboBox, "Which radar the warning receiver takes it for", "", ParamEnumArray.FromEnum(ISA_FC_ERadarModel))]
	protected ISA_FC_ERadarModel m_eModel;
	[Attribute("-1", desc: "[km] An enemy aircraft this near is tracked. 0 never, -1 as usual for the radar")]
	protected float m_fTrackRange;

	protected static ref array<ISA_FC_EmitterComponent> s_aAll = {};

	protected bool m_bDestroyed;
	protected float m_fSilentFrom;
	protected float m_fSilentTo;
	protected float m_fNextDecision;

	static array<ISA_FC_EmitterComponent> All()
	{
		return s_aAll;
	}

	static ISA_FC_EmitterComponent Of(IEntity entity)
	{
		if (!entity)
			return null;
		return ISA_FC_EmitterComponent.Cast(entity.FindComponent(ISA_FC_EmitterComponent));
	}

	override void OnPostInit(IEntity owner)
	{
		if (GetGame().InPlayMode())
			s_aAll.Insert(this);
	}

	override void OnDelete(IEntity owner)
	{
		s_aAll.RemoveItem(this);
		super.OnDelete(owner);
	}

	IEntity Radar()
	{
		return GetOwner();
	}

	ISA_FC_EEmitter EmitterType()
	{
		return m_eType;
	}

	//! The number the warning receiver knows it by: 3 is a missile's and 4 a fighter's
	int RwrCode()
	{
		if (m_eModel != ISA_FC_ERadarModel.GENERIC)
			return 5 + m_eModel;
		if (m_eType == ISA_FC_EEmitter.UNKNOWN)
			return 5;
		return m_eType;
	}

	//! [m] inside this it goes from searching to tracking
	float TrackRange()
	{
		if (m_fTrackRange >= 0)
			return m_fTrackRange * 1000;
		switch (m_eModel)
		{
			case ISA_FC_ERadarModel.SA2: return 40000;
			case ISA_FC_ERadarModel.SA5: return 80000;
			case ISA_FC_ERadarModel.SA8: return 10000;
			case ISA_FC_ERadarModel.SA10: return 75000;
			case ISA_FC_ERadarModel.PATRIOT: return 70000;
			case ISA_FC_ERadarModel.SA3: return 25000;
			case ISA_FC_ERadarModel.SA6: return 24000;
			case ISA_FC_ERadarModel.SA11: return 35000;
			case ISA_FC_ERadarModel.SA15: return 12000;
			case ISA_FC_ERadarModel.HAWK: return 40000;
			case ISA_FC_ERadarModel.MIG21: return 20000;
			case ISA_FC_ERadarModel.MIG23: return 35000;
			case ISA_FC_ERadarModel.MIG25: return 50000;
			case ISA_FC_ERadarModel.MIG29: return 50000;
			case ISA_FC_ERadarModel.MIG31: return 90000;
			case ISA_FC_ERadarModel.F4: return 40000;
			case ISA_FC_ERadarModel.F5: return 20000;
			case ISA_FC_ERadarModel.F14: return 90000;
			case ISA_FC_ERadarModel.F15: return 70000;
			case ISA_FC_ERadarModel.F18: return 60000;
			case ISA_FC_ERadarModel.MIRAGE: return 50000;
		}
		if (m_eType == ISA_FC_EEmitter.SAM)
			return 80000;
		if (m_eType == ISA_FC_EEmitter.GUN)
			return 6000;
		return 0;
	}

	//! For missions and other mods
	void SetRadiating(bool on)
	{
		m_bOn = on;
	}

	bool IsDestroyed()
	{
		if (m_bDestroyed)
			return true;
		DamageManagerComponent damage = DamageManagerComponent.Cast(GetOwner().FindComponent(DamageManagerComponent));
		return damage && damage.GetState() == EDamageState.DESTROYED;
	}

	bool IsRadiating()
	{
		if (!m_bOn || IsDestroyed())
			return false;
		float now = ISA_FC_Sensor.Now();
		return now < m_fSilentFrom || now >= m_fSilentTo;
	}

	//! A missile is coming: sometimes it is noticed, and a while later the set goes quiet for half a minute or more
	void Warn()
	{
		float now = ISA_FC_Sensor.Now();
		if (!m_bShutsDown || now < m_fNextDecision)
			return;
		m_fNextDecision = now + 20;
		if (Math.RandomFloat01() > 0.5)
			return;
		m_fSilentFrom = now + Math.RandomFloat(3, 10);
		m_fSilentTo = m_fSilentFrom + Math.RandomFloat(30, 60);
	}

	void Destroy()
	{
		m_bDestroyed = true;
	}
}

class ISA_FC_Spot
{
	int m_iOwner;              // player who lases
	int m_iCode;               // pulse code, 1111 to 1788
	vector m_vPosition;
	vector m_vVelocity;        // from how the spot has moved
	float m_fTime;
}

//! Laser spots: the server keeps those being lased, the pilot's machine those it has been told of
class ISA_FC_Laser
{
	protected static const float KEPT = 1;     // [s] without word, the laser is off

	static ref ISA_FC_Laser s_Server = new ISA_FC_Laser();
	static ref ISA_FC_Laser s_Heard = new ISA_FC_Laser();

	ref array<ref ISA_FC_Spot> m_aSpots = {};

	//! Of this player's aircraft. The weapons' code is set on the ground when rearming, the rest on the LASR page of
	//! the data entry display
	static int s_iBombCode = 1688;      // bombs and laser Maverick look for it
	static int s_iTgpCode = 1688;       // the pod lases with it
	static int s_iLstCode = 1688;       // the pod's spot tracker looks for it
	static int s_iLaserTime = 8;        // [s] before impact the laser comes on by itself
	static bool s_bTrainAg;             // training: ranges, but no weapon sees the spot
	static bool s_bTrainAa = true;

	static bool IsCode(int code)
	{
		int second = code / 100 % 10;
		int third = code / 10 % 10;
		int fourth = code % 10;
		return code / 1000 == 1 && second >= 1 && second <= 7 && third >= 1 && third <= 8 && fourth >= 1 && fourth <= 8;
	}

	//! \param digit 1 to 3 from the left, the first of the four being always 1
	//! \return the code with that wheel turned on by one
	static int Turned(int code, int digit)
	{
		int place = 100;
		int most = 7;
		if (digit == 2)
			place = 10;
		else if (digit == 3)
			place = 1;
		if (digit > 1)
			most = 8;
		int was = code / place % 10;
		int now = was % most + 1;
		return code + (now - was) * place;
	}

	void Put(int owner, vector position, int code)
	{
		float now = ISA_FC_Sensor.Now();
		ISA_FC_Spot spot = Of(owner);
		if (!spot)
		{
			spot = new ISA_FC_Spot();
			spot.m_iOwner = owner;
			spot.m_iCode = code;
			spot.m_vPosition = position;
			spot.m_fTime = now;
			m_aSpots.Insert(spot);
			return;
		}
		float since = now - spot.m_fTime;
		if (since < 0.05)
			return;
		vector moved = (position - spot.m_vPosition) * (1 / since);
		// a jump to something else is not a speed
		if (moved.Length() > 60)
			moved = vector.Zero;
		spot.m_vVelocity = spot.m_vVelocity * 0.5 + moved * 0.5;
		spot.m_vPosition = position;
		spot.m_iCode = code;
		spot.m_fTime = now;
	}

	ISA_FC_Spot Of(int owner)
	{
		Prune();
		foreach (ISA_FC_Spot spot : m_aSpots)
		{
			if (spot.m_iOwner == owner)
				return spot;
		}
		return null;
	}

	//! The one of this code nearest a point, no farther than this
	ISA_FC_Spot Near(vector point, float most, int code)
	{
		Prune();
		ISA_FC_Spot best;
		float nearest = most;
		foreach (ISA_FC_Spot spot : m_aSpots)
		{
			float away = vector.Distance(spot.m_vPosition, point);
			if (spot.m_iCode == code && away <= nearest)
			{
				nearest = away;
				best = spot;
			}
		}
		return best;
	}

	void Prune()
	{
		float now = ISA_FC_Sensor.Now();
		for (int i = m_aSpots.Count() - 1; i >= 0; i--)
		{
			float age = now - m_aSpots[i].m_fTime;
			if (age > KEPT || age < -1)
				m_aSpots.Remove(i);
		}
	}
}

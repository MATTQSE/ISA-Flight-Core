// The radio aids of the ground: for each runway end its instrument landing system, and the TACAN of its field.
// The game's worlds carry none, so they are listed here by world.

class ISA_FC_Station
{
	string m_sName;
	int m_iChannel;          // TACAN channel of the field, all on band X
	int m_iIls;              // localizer frequency in hundredths of a megahertz
	vector m_vThreshold;     // where the landing starts, at the runway's height
	float m_fHeading;        // the way one lands [deg]
	float m_fLength;         // [m]

	void ISA_FC_Station(string name, int channel, int ils, vector threshold, float heading, float length)
	{
		m_sName = name;
		m_iChannel = channel;
		m_iIls = ils;
		m_vThreshold = threshold;
		m_fHeading = heading;
		m_fLength = length;
	}

	vector Way()
	{
		return Vector(Math.Sin(m_fHeading * Math.DEG2RAD), 0, Math.Cos(m_fHeading * Math.DEG2RAD));
	}

	//! Where the TACAN stands: beside the middle of the runway
	vector Beacon()
	{
		return m_vThreshold + Way() * (m_fLength * 0.5);
	}
}

class ISA_FC_Nav
{
	static const float GLIDE = 3.0;              // the glide path [deg]
	static const float TOUCHDOWN = 300;          // where it meets the runway, from the threshold [m]
	static const float LOCALIZER_FULL = 2.5;     // full scale of the two needles [deg]
	static const float GLIDE_FULL = 0.7;

	protected static ref array<ref ISA_FC_Station> s_aStations;
	protected static string s_sWorld;

	//------------------------------------------------------------------------------------------------
	static array<ref ISA_FC_Station> Stations()
	{
		string world = GetGame().GetWorldFile();
		if (s_aStations && world == s_sWorld)
			return s_aStations;
		s_sWorld = world;
		s_aStations = {};
		string name = world;
		name.ToLower();
		if (name.Contains("arland"))
		{
			// the runway measured in the world: its middle, its heading and its height
			vector middle = "1181.5 39.0 2706.9";
			float heading = 75.1;
			float length = 1200;
			vector half = Vector(Math.Sin(heading * Math.DEG2RAD), 0, Math.Cos(heading * Math.DEG2RAD)) * (length * 0.5);
			s_aStations.Insert(new ISA_FC_Station("RWY 07", 75, 11030, middle - half, heading, length));
			s_aStations.Insert(new ISA_FC_Station("RWY 25", 75, 11110, middle + half, heading + 180, length));
		}
		return s_aStations;
	}

	//! The TACAN of a channel, or nothing
	static ISA_FC_Station Tacan(int channel, bool bandY)
	{
		if (bandY)
			return null;
		foreach (ISA_FC_Station station : Stations())
		{
			if (station.m_iChannel == channel)
				return station;
		}
		return null;
	}

	static ISA_FC_Station Ils(int frequency)
	{
		foreach (ISA_FC_Station station : Stations())
		{
			if (station.m_iIls == frequency)
				return station;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! How far off the beams a place is. \param localizer positive right of the centre line [deg]
	//! \param glide positive above the path [deg] \param glideValid whether the glide path is received
	//! \return whether the localizer is received
	static bool Beams(ISA_FC_Station station, vector position, out float localizer, out float glide, out bool glideValid)
	{
		localizer = 0;
		glide = 0;
		glideValid = false;
		if (!station)
			return false;
		vector way = station.Way();
		vector aside = Vector(way[2], 0, -way[0]);
		vector from = position - station.m_vThreshold;
		float along = vector.Dot(from, way);
		float across = vector.Dot(from, aside);
		float toAerial = station.m_fLength - along;
		if (toAerial < 50 || from.Length() > 33000)
			return false;
		localizer = Math.Atan2(across, toAerial) * Math.RAD2DEG;
		if (Math.AbsFloat(localizer) > 35)
			return false;
		float toAim = TOUCHDOWN - along;
		if (toAim > 50 && from.Length() < 18500 && Math.AbsFloat(localizer) < 8)
		{
			glide = Math.Atan2(from[1], toAim) * Math.RAD2DEG - GLIDE;
			glideValid = true;
		}
		return true;
	}
}

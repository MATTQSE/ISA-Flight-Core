//! The pictures of the ground: the map of the sweeping beam, and the sharp image of a patch (synthetic aperture).
//! Both are made from the height of the terrain, with the shadows a beam from the aircraft would leave. No signal
//! processing is imitated, only what comes out of it.

class ISA_FC_GroundMap
{
	static const int COLUMNS = 40;        // 3 degrees each, 60 to either side
	static const int RANGES = 32;
	ref array<float> m_aCells = {};       // brightness 0..1, column by column
	protected float m_fReach;             // [m] the cells were made for

	void ISA_FC_GroundMap()
	{
		for (int i = 0; i < COLUMNS * RANGES; i++)
			m_aCells.Insert(0);
	}

	void Clear()
	{
		for (int i = 0; i < m_aCells.Count(); i++)
			m_aCells[i] = 0;
	}

	//! The beam has gone from one azimuth to the other [deg from the heading]
	void Paint(BaseWorld world, vector own, vector ahead, float reach, float from, float to)
	{
		if (reach != m_fReach)
		{
			m_fReach = reach;
			Clear();
		}
		vector aside = Vector(ahead[2], 0, -ahead[0]);
		int first = Math.ClampInt(Math.Floor((from + 60) / 3), 0, COLUMNS - 1);
		int last = Math.ClampInt(Math.Floor((to + 60) / 3), 0, COLUMNS - 1);
		float step = reach / RANGES;
		for (int column = first; column <= last; column++)
		{
			float azimuth = (column * 3 - 58.5) * Math.DEG2RAD;
			vector way = ahead * Math.Cos(azimuth) + aside * Math.Sin(azimuth);
			float highest = -10;        // steepest line of sight so far: behind it lies shadow
			float previous = ISA_FC_Sensor.Surface(world, own);
			for (int ring = 0; ring < RANGES; ring++)
			{
				float range = (ring + 0.5) * step;
				vector at = own + way * range;
				float ground = ISA_FC_Sensor.Surface(world, at);
				float angle = (ground - own[1]) / range;
				float brightness = 0.03;
				if (angle >= highest)
				{
					highest = angle;
					if (ISA_FC_Sensor.IsWater(world, at))
						brightness = 0.05;       // water throws the beam away from the aircraft
					else
						brightness = Math.Clamp(0.38 + (ground - previous) / step * 3, 0.15, 1);
				}
				previous = ground;
				m_aCells[column * RANGES + ring] = brightness;
			}
		}
	}
}

class ISA_FC_SarPatch
{
	static const int CELLS = 56;
	static const float SIZE = 1100;       // [m] square
	static const float BLIND = 10;        // [deg] straight ahead there is no cross range to be had
	protected static const int ROWS_PER_CALL = 1;

	vector m_vCentre;
	vector m_vAhead;                      // away from the aircraft when the image was begun
	ref array<float> m_aCells = {};
	int m_iRows;                          // rows made so far
	protected vector m_vFrom;             // the aircraft then
	protected ref array<vector> m_aObjects = {};

	void ISA_FC_SarPatch()
	{
		for (int i = 0; i < CELLS * CELLS; i++)
			m_aCells.Insert(0);
	}

	void Start(vector centre, vector own)
	{
		m_vCentre = centre;
		m_vFrom = own;
		m_vAhead = Vector(centre[0] - own[0], 0, centre[2] - own[2]);
		m_vAhead.Normalize();
		m_iRows = 0;
		for (int i = 0; i < m_aCells.Count(); i++)
			m_aCells[i] = 0;
	}

	bool Done()
	{
		return m_iRows >= CELLS;
	}

	//! Where a point of the picture lies. \param u -0.5..0.5 to the right, \param v -0.5..0.5 away
	vector Point(float u, float v)
	{
		vector aside = Vector(m_vAhead[2], 0, -m_vAhead[0]);
		return m_vCentre + aside * (u * SIZE) + m_vAhead * (v * SIZE);
	}

	//! The picture builds up, near edge first
	void Build(BaseWorld world)
	{
		for (int n = 0; n < ROWS_PER_CALL && !Done(); n++)
		{
			float v = (m_iRows + 0.5) / CELLS - 0.5;
			for (int column = 0; column < CELLS; column++)
			{
				float u = (column + 0.5) / CELLS - 0.5;
				vector at = Point(u, v);
				float ground = ISA_FC_Sensor.Surface(world, at);
				float brightness = 0.06;
				if (!ISA_FC_Sensor.IsWater(world, at))
				{
					vector nearer = at - m_vAhead * (SIZE / CELLS);
					float slope = (ground - ISA_FC_Sensor.Surface(world, nearer)) * CELLS / SIZE;
					brightness = Math.Clamp(0.34 + slope * 2.5 + Math.RandomFloat(-0.05, 0.05), 0.12, 0.8);
					// hidden from where the image was taken
					vector eye = at;
					eye[1] = ground + 1;
					if (!ISA_FC_Sensor.GroundClear(world, m_vFrom, eye))
						brightness = 0.03;
				}
				m_aCells[m_iRows * CELLS + column] = brightness;
			}
			m_iRows++;
			if (Done())
				Objects(world);
		}
	}

	//! Buildings, and what stands about, come out bright
	protected void Objects(BaseWorld world)
	{
		m_aObjects.Clear();
		world.QueryEntitiesBySphere(m_vCentre, SIZE * 0.71, AddBuilding, null, EQueryEntitiesFlags.STATIC);
		foreach (ISA_FC_Target target : ISA_FC_Contacts.s_aTargets)
		{
			if (!target.IsAir())
				m_aObjects.Insert(target.m_vPosition);
		}
		vector aside = Vector(m_vAhead[2], 0, -m_vAhead[0]);
		foreach (vector at : m_aObjects)
		{
			vector way = at - m_vCentre;
			int column = Math.Floor((vector.Dot(way, aside) / SIZE + 0.5) * CELLS);
			int row = Math.Floor((vector.Dot(way, m_vAhead) / SIZE + 0.5) * CELLS);
			if (column >= 0 && column < CELLS && row >= 0 && row < CELLS)
				m_aCells[row * CELLS + column] = 1;
		}
	}

	protected bool AddBuilding(IEntity entity)
	{
		if (Building.Cast(entity))
			m_aObjects.Insert(entity.GetOrigin());
		return true;
	}
}

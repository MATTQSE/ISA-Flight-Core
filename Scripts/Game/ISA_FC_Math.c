class ISA_FC_Math
{
	static const float GRAVITY = 9.80665;
	static const float SEA_DENSITY = 1.225;
	static const float SEA_PRESSURE = 101325;

	// Reference adjustment for cockpit instruments only. Pressure is stored as integer hundredths of inHg.
	static float IndicatedAltitude(float feet, int pressure)
	{
		if (pressure == 2992)
			return feet;
		return feet + (145366.45 - feet) * (1 - Math.Pow(2992.0 / pressure, 0.190284));
	}

	static void PressureDrums(array<float> values, int pressure)
	{
		values[ISA_FC_EGauge.QNH_KNOB] = pressure - 2992;
		for (int index = ISA_FC_EGauge.QNH_001; index <= ISA_FC_EGauge.QNH_10; index++)
		{
			int digit = pressure % 10;
			values[index] = digit;
			pressure = pressure / 10;
		}
	}

	//! World height of the sea, for the air of everything that flies (set by the flight model)
	static float s_fSeaLevel;

	//------------------------------------------------------------------------------------------------
	static vector Cross(vector a, vector b)
	{
		return ISA_VC_Math.Cross(a, b);
	}

	//! 0 at and below from, 1 at and above to, linear between
	static float Share(float value, float from, float to)
	{
		return ISA_VC_Math.Share(value, from, to);
	}

	//! value moved toward target by at most step
	static float Approach(float value, float target, float step)
	{
		return ISA_VC_Math.Approach(value, target, step);
	}

	//! First order lag with a time constant
	static float Lag(float value, float target, float time, float dt)
	{
		return ISA_VC_Math.Lag(value, target, time, dt);
	}

	static float Sign(float value)
	{
		if (value < 0)
			return -1;
		return 1;
	}

	//! Height above the sea of a world height [m]
	static float AboveSea(float worldHeight)
	{
		return worldHeight - s_fSeaLevel;
	}

	//! Mission time in seconds since midnight, shared by clocks and the data display.
	static int TimeOfDay()
	{
		ChimeraWorld world = GetGame().GetWorld();
		if (!world)
			return 0;
		TimeAndWeatherManagerEntity manager = world.GetTimeAndWeatherManager();
		if (!manager)
			return world.GetWorldTime() * 0.001;
		int h, m, s;
		manager.GetHoursMinutesSeconds(h, m, s);
		return h * 3600 + m * 60 + s;
	}

	//! Standard atmosphere (ISA) up to 32 km: troposphere, tropopause, lower stratosphere.
	//! Air density [kg/m3], speed of sound [m/s], static pressure [Pa] and temperature [K] at a height above the sea [m]
	static void Air(float height, out float density, out float soundSpeed, out float pressure, out float temperature)
	{
		float h = Math.Clamp(height, -500, 32000);
		if (h <= 11000)
		{
			temperature = 288.15 - 0.0065 * h;
			pressure = SEA_PRESSURE * Math.Pow(temperature / 288.15, 5.25588);
		}
		else if (h <= 20000)
		{
			temperature = 216.65;
			pressure = 22632.1 * Math.Pow(2.718281828, -(h - 11000) / 6341.62);
		}
		else
		{
			temperature = 216.65 + 0.001 * (h - 20000);
			pressure = 5474.89 * Math.Pow(temperature / 216.65, -34.1632);
		}
		density = pressure / (287.05 * temperature);
		soundSpeed = Math.Sqrt(1.4 * 287.05 * temperature);
	}

	//! Air density [kg/m3] and speed of sound [m/s] at a height above the sea [m]
	static void Atmosphere(float height, out float density, out float soundSpeed)
	{
		float pressure, temperature;
		Air(height, density, soundSpeed, pressure, temperature);
	}

	//! Skin friction against its sea level value at the same speed. Thin air lowers the Reynolds number
	//! (density / viscosity, Sutherland's law) and turbulent friction rises with its -0.2 power
	static float Friction(float density, float temperature)
	{
		float viscosity = 0.000001458 * Math.Pow(temperature, 1.5) / (temperature + 110.4);
		float reynolds = density / SEA_DENSITY * 0.000017894 / Math.Max(0.000001, viscosity);
		return Math.Clamp(Math.Pow(Math.Max(reynolds, 0.01), -0.2), 0.9, 2.5);
	}

	//! A rocket's thrust against its sea level value: the nozzle pushes more as the air outside thins
	static float Nozzle(float height)
	{
		float density, sound, pressure, temperature;
		Air(height, density, sound, pressure, temperature);
		return 1 + 0.1 * (1 - pressure / SEA_PRESSURE);
	}

	//! Compass heading of a direction [deg], 0 north, 90 east
	static float Heading(vector direction)
	{
		return ISA_VC_Math.Heading(direction);
	}
}

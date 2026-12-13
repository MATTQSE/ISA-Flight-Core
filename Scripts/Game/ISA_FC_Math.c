class ISA_FC_Math
{
	static const float GRAVITY = 9.80665;
	static const float SEA_DENSITY = 1.225;

	//------------------------------------------------------------------------------------------------
	static vector Cross(vector a, vector b)
	{
		return Vector(a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]);
	}

	//! 0 at and below from, 1 at and above to, linear between
	static float Share(float value, float from, float to)
	{
		if (to <= from)
		{
			if (value < from)
				return 0;
			return 1;
		}
		return Math.Clamp((value - from) / (to - from), 0, 1);
	}

	//! value moved toward target by at most step
	static float Approach(float value, float target, float step)
	{
		return value + Math.Clamp(target - value, -step, step);
	}

	//! First order lag with a time constant
	static float Lag(float value, float target, float time, float dt)
	{
		if (time <= 0)
			return target;
		return value + (target - value) * Math.Clamp(dt / time, 0, 1);
	}

	static float Sign(float value)
	{
		if (value < 0)
			return -1;
		return 1;
	}

	//! Standard atmosphere: air density [kg/m3] and speed of sound [m/s] at a height above the sea [m]
	static void Atmosphere(float height, out float density, out float soundSpeed)
	{
		float h = Math.Clamp(height, 0, 20000);
		float temperature = 288.15 - 0.0065 * Math.Min(h, 11000);
		if (h <= 11000)
			density = SEA_DENSITY * Math.Pow(temperature / 288.15, 4.256);
		else
			density = 0.3639 * Math.Pow(2.718281828, -(h - 11000) / 6341.6);
		soundSpeed = Math.Sqrt(1.4 * 287.05 * temperature);
	}

	//! Compass heading of a direction [deg], 0 north, 90 east
	static float Heading(vector direction)
	{
		float heading = Math.Atan2(direction[0], direction[2]) * Math.RAD2DEG;
		if (heading < 0)
			heading += 360;
		return heading;
	}
}

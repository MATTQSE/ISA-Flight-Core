//! What drives the instruments' moving parts: the order of tools/gen_f16_cockpit.py GAUGE_VALUES
enum ISA_FC_EGauge
{
	KIAS,
	MACH,
	RPM,          // [%]
	FTIT,         // [deg C]
	NOZZLE,       // 0 shut .. 1 open
	FUEL_FR,      // [lb]
	FUEL_AL,
	FUEL_10,      // what the drums of the totalizer show: the pounds modulo 10, 100 ...
	FUEL_100,
	FUEL_1000,
	FUEL_10000,
	FUEL_100000,
	FLOW_100,     // the drums of the fuel flow: its digits of hundreds, thousands and ten thousands [pph]
	FLOW_1000,
	FLOW_10000,
	ROLL,         // [deg] right wing down
	PITCH,
	HEADING,      // [deg] the standby compass's card        // [deg] nose up
	ALT,          // [ft] the altimeter's needle: the feet modulo 1000
	ALT_100,      // its drums: the digit of hundreds, thousands and ten thousands, 0 .. 10, rolling as FlightGear's
	ALT_1000,
	ALT_10000,
	ALT_NEG,      // its flags: 1 shown
	ALT_BELOW_1000,
	ALT_BELOW_10000,
	QNH_001,      // hundredths through tens of inches of mercury, independent of electrical power
	QNH_01,
	QNH_1,
	QNH_10,
	QNH_KNOB,
	STANDBY_ROLL,
	STANDBY_PITCH,
	COUNT
}

//! FlightGear's needles, dials and drums in the cockpit, turned as FlightGear turns them, on the pilot's machine
class ISA_FC_Gauges
{
	protected ISA_FC_CockpitData m_Data;
	protected ref array<IEntity> m_aModels = {};

	//------------------------------------------------------------------------------------------------
	void ISA_FC_Gauges(IEntity owner, ISA_FC_CockpitData data)
	{
		m_Data = data;
		if (!data.m_aGauges)
			return;
		foreach (ISA_FC_GaugeData gauge : data.m_aGauges)
		{
			IEntity model = ISA_FC_Ordnance.Model(owner.GetWorld(), gauge.m_sModel, owner.GetOrigin());
			m_aModels.Insert(model);
			if (model)
				ISA_FC_Ordnance.Attach(owner, model);
		}
		array<float> rest = {};
		rest.Resize(ISA_FC_EGauge.COUNT);
		ISA_FC_Math.PressureDrums(rest, 2992);
		Pose(rest);
	}

	//------------------------------------------------------------------------------------------------
	//! \param values by ISA_FC_EGauge
	void Pose(array<float> values)
	{
		for (int i = 0; i < m_aModels.Count(); i++)
		{
			IEntity model = m_aModels[i];
			if (!model)
				continue;
			ISA_FC_GaugeData gauge = m_Data.m_aGauges[i];
			vector mat[4];
			mat[0] = vector.Right;
			mat[1] = vector.Up;
			mat[2] = vector.Forward;
			mat[3] = gauge.m_vPivot;
			// the innermost turn first
			for (int k = gauge.m_aTerms.Count() - 1; k >= 0; k--)
			{
				ISA_FC_GaugeTerm term = gauge.m_aTerms[k];
				float amount = Lookup(term, values[term.m_iValue]);
				vector axis = term.m_vAxis.Normalized();
				if (term.m_bSlide)
				{
					mat[3] = mat[3] + axis * amount;
					continue;
				}
				float a = amount * Math.DEG2RAD;
				mat[0] = Turn(mat[0], axis, a);
				mat[1] = Turn(mat[1], axis, a);
				mat[2] = Turn(mat[2], axis, a);
				mat[3] = term.m_vCentre + Turn(mat[3] - term.m_vCentre, axis, a);
			}
			model.SetLocalTransform(mat);
			model.Update();
		}
	}

	protected static float Lookup(ISA_FC_GaugeTerm term, float value)
	{
		array<float> ins = term.m_aIn;
		array<float> outs = term.m_aOut;
		int n = Math.Min(ins.Count(), outs.Count());
		if (n == 0)
			return 0;
		if (value <= ins[0])
			return outs[0];
		for (int i = 1; i < n; i++)
		{
			if (value <= ins[i])
			{
				float span = ins[i] - ins[i - 1];
				if (span <= 0)
					return outs[i];
				return outs[i - 1] + (outs[i] - outs[i - 1]) * (value - ins[i - 1]) / span;
			}
		}
		return outs[n - 1];
	}

	//! Rodrigues: v turned by angle [rad] about the unit axis
	protected static vector Turn(vector v, vector axis, float angle)
	{
		float c = Math.Cos(angle);
		float s = Math.Sin(angle);
		vector across = Vector(axis[1] * v[2] - axis[2] * v[1], axis[2] * v[0] - axis[0] * v[2], axis[0] * v[1] - axis[1] * v[0]);
		return v * c + across * s + axis * (vector.Dot(axis, v) * (1 - c));
	}

	//------------------------------------------------------------------------------------------------
	void Delete()
	{
		foreach (IEntity model : m_aModels)
		{
			if (model)
				SCR_EntityHelper.DeleteEntityAndChildren(model);
		}
		m_aModels.Clear();
	}
}

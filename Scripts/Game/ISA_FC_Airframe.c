//! One moving part of an airframe: a model whose origin lies on its hinge.
//! Its angle is the sum of what drives it, degrees per unit, kept within the limits, plus the way a leg folds.
//! A positive angle turns by the right hand rule of the numbers: about +x it lifts a trailing edge.
[BaseContainerProps()]
class ISA_FC_PartData
{
	[Attribute(desc: "Prefab with the model", uiwidget: UIWidgets.ResourcePickerThumbnail, params: "et")]
	ResourceName m_sModel;
	[Attribute("0", desc: "This part samples the cockpit annunciator render target")]
	bool m_bLampSheet;
	[Attribute("0", desc: "Combined models for an inactive cockpit. 1 pilot, 2 rear seat")]
	int m_iControlSeat;
	[Attribute("0 0 0", desc: "Where the hinge is, from the origin of the aircraft [m]")]
	vector m_vHinge;
	[Attribute("1 0 0", desc: "Direction of the hinge")]
	vector m_vAxis;
	[Attribute("0", desc: "Degrees at full back stick")]
	float m_fPitch;
	[Attribute("0", desc: "Degrees at full right stick")]
	float m_fRoll;
	[Attribute("0", desc: "Degrees at full right pedal")]
	float m_fYaw;
	[Attribute("0", desc: "Follow the cockpit controls even with the hydraulics off")]
	bool m_bPilotControl;
	[Attribute("0", desc: "Stick bank at full right roll [deg]")]
	float m_fStickBank;
	[Attribute("0", desc: "Pedal travel at full right yaw [m]")]
	float m_fPedalSlide;
	[Attribute("0", desc: "Toe angle at full brake on this side [deg]")]
	float m_fBrake;
	[Attribute("0", desc: "Degrees at full throttle")]
	float m_fThrottle;
	[Attribute("0", desc: "Degrees with flaps fully down")]
	float m_fFlaps;
	[Attribute("0", desc: "Rotation at full wing sweep [deg]")]
	float m_fSweep;
	[Attribute("0", desc: "Degrees with the speed brake fully out")]
	float m_fAirbrake;
	[Attribute("0", desc: "Degrees with the arresting hook down")]
	float m_fHook;
	[Attribute("0", desc: "Degrees with the canopy open")]
	float m_fCanopy;
	[Attribute("0", desc: "Degrees with the refuelling probe out")]
	float m_fProbe;
	[Attribute("0", desc: "Degrees per degree of angle of attack")]
	float m_fAoa;
	[Attribute("0", desc: "Moving inlet cowl, degrees down at low speed. Set Min to its raised angle")]
	float m_fIntake;
	[Attribute("0", desc: "Angle with everything at rest")]
	float m_fOffset;
	[Attribute("-90")]
	float m_fMin;
	[Attribute("90")]
	float m_fMax;
	[Attribute("0", desc: "Further degrees with the gear up")]
	float m_fRetract;
	[Attribute("0", desc: "A gear door: degrees it opens. It opens before the legs move and shuts after")]
	float m_fDoor;
	[Attribute("0", desc: "A gear door shut with the gear down as well as up: degrees it opens while the legs travel")]
	float m_fCycle;
	[Attribute("0", desc: "A wheel that rolls: its radius [m]")]
	float m_fSpin;
	[Attribute("1 0 0", desc: "Wheel axle in model space, independent of the retraction hinge")]
	vector m_vSpinAxis;
	[Attribute("0 0 0", desc: "Point on the axle relative to the model origin [m]")]
	vector m_vSpinCenter;
	[Attribute("0", desc: "Degrees of nose wheel steering at full pedal, on the ground")]
	float m_fSteer;
	[Attribute("0", desc: "A flap of the engine's nozzle: degrees from shut to wide open")]
	float m_fNozzle;
	[Attribute("0", desc: "A rotor of the engine: degrees per second at full rpm")]
	float m_fTurns;
	[Attribute("0", desc: "Degrees the whole part, hinge and all, is set round the aircraft's long axis")]
	float m_fAround;
	[Attribute("-1", desc: "Number of the part this one rides on, which must stand before it in the list")]
	int m_iParent;
	[Attribute("0", desc: "Part of the gear: not drawn when it is up")]
	bool m_bGear;
	[Attribute("0", desc: "Shut bay doors: drawn only while the gear is fully up")]
	bool m_bStowed;
}

//! The moving parts as one still model, a child in the aircraft's prefab: what the world editor and the placing of
//! Game Master show. In play it gives way to the parts that move
class ISA_FC_ParkedPartsClass : GenericEntityClass
{
}

class ISA_FC_ParkedParts : GenericEntity
{
	static void Remove(IEntity aircraft)
	{
		IEntity child = aircraft.GetChildren();
		while (child)
		{
			IEntity next = child.GetSibling();
			if (ISA_FC_ParkedParts.Cast(child))
				SCR_EntityHelper.DeleteEntityAndChildren(child);
			child = next;
		}
	}
}

//! The moving parts of one aircraft on one machine
class ISA_FC_Airframe
{
	protected static const float STEP = 0.1;   // degrees of change worth moving a part for
	protected static const float DOORS = 0.2;  // share of the gear's travel in which the doors work
	protected static const float CLOSED = 0.9; // from here down, doors that shut over the legs down do so

	protected ref array<ref ISA_FC_PartData> m_aData;
	protected ref array<IEntity> m_aEntities = {};
	protected ref ISA_FC_LampPanel m_LampPanel;
	protected ref array<float> m_aAngle = {};
	protected ref array<float> m_aBank = {};
	protected ref array<float> m_aSlide = {};
	protected ref array<bool> m_aShown = {};
	protected ref array<float> m_aLift = {};       // [m] how far a leg has given more than standing
	protected ref array<float> m_aRoll = {};       // [deg] how far round a wheel stands
	protected ref array<float> m_aRate = {};       // [deg/s] how fast it turns
	protected ref array<float> m_aPlaced = {};     // the roll it was last placed with
	protected ref array<bool> m_aMoved = {};
	protected ref array<ref ISA_FC_Pose> m_aPoses = {};
	protected float m_fStickPitch;
	protected float m_fStickRoll;
	protected float m_fStickYaw;
	protected float m_fWind;
	protected float m_fNozzleLeft, m_fNozzleRight;
	protected float m_fTime = -1;                  // [ms]

	//------------------------------------------------------------------------------------------------
	void Build(IEntity owner, array<ref ISA_FC_PartData> parts)
	{
		m_aData = parts;
		foreach (ISA_FC_PartData part : parts)
		{
			IEntity entity = ISA_FC_Ordnance.Model(owner.GetWorld(), part.m_sModel, owner.GetOrigin());
			if (entity)
				ISA_FC_Ordnance.Attach(owner, entity);
			else
				PrintFormat("[ISA_FC] cannot show the part '%1'", part.m_sModel);
			m_aEntities.Insert(entity);
			m_aAngle.Insert(1000);
			m_aBank.Insert(0);
			m_aSlide.Insert(0);
			m_aShown.Insert(true);
			m_aLift.Insert(0);
			m_aRoll.Insert(0);
			m_aRate.Insert(0);
			m_aPlaced.Insert(0);
			m_aMoved.Insert(false);
			m_aPoses.Insert(new ISA_FC_Pose());
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The nozzle's petals are small and move slowly: coarse steps would be seen
	protected float Finest(ISA_FC_PartData part)
	{
		if (part.m_fIntake > 0) return 0.001;
		if (part.m_fNozzle != 0)
			return 0.05;
		return STEP;
	}

	// External animation only. The cowl on each side follows its own engine.
	static float Intake(ISA_FC_State state, ISA_FC_PartData part)
	{
		float power = ISA_FC_Math.Share(state.EngineAt(part.m_vHinge[0]).m_fRpm, 0.15, 0.55);
		float flight = 0;
		if (!state.m_bOnGround)
			flight = ISA_FC_Math.Share(state.m_fSpeed, 20, 85);
		float angle = Math.Lerp(state.m_fAlpha * Math.RAD2DEG, part.m_fMin, ISA_FC_Math.Share(state.m_fMach, 0.9, 1.6));
		return power * Math.Lerp(part.m_fIntake, Math.Clamp(angle, part.m_fMin, part.m_fIntake), flight);
	}

	void Update(IEntity owner, ISA_FC_GearData gear, ISA_FC_Environment environment, ISA_FC_State state, ISA_FC_Inputs inputs,
		float nozzle, float idleRpm = -1, bool pilotControls = false, bool rearControls = false)
	{
		float now = owner.GetWorld().GetWorldTime();
		float dt = 0;
		if (m_fTime >= 0)
			dt = Math.Clamp((now - m_fTime) * 0.001, 0, 0.2);
		m_fTime = now;
		// the control surfaces follow the stick only while there is hydraulic pressure
		if (state.Hydraulics())
		{
			// where the flight model runs, the surfaces go where the flight control computer puts them
			float pitch = inputs.m_fPitch;
			float roll = inputs.m_fRoll;
			float yaw = inputs.m_fYaw;
			if (state.m_bSurfaces)
			{
				pitch = state.m_fSurfacePitch;
				roll = state.m_fSurfaceRoll;
				yaw = state.m_fSurfaceYaw;
			}
			m_fStickPitch = ISA_FC_Math.Approach(m_fStickPitch, pitch, dt * 6);
			m_fStickRoll = ISA_FC_Math.Approach(m_fStickRoll, roll, dt * 6);
			m_fStickYaw = ISA_FC_Math.Approach(m_fStickYaw, yaw, dt * 6);
			m_fWind = state.m_fAlpha * Math.RAD2DEG;
		}
		// Simulated actuators already include travel time. Keep the visual fallback for older frames.
		m_fNozzleLeft = Opening(state.EngineAt(-1), idleRpm, nozzle, m_fNozzleLeft, dt);
		m_fNozzleRight = Opening(state.EngineAt(1), idleRpm, nozzle, m_fNozzleRight, dt);
		// stateless: the same gear position gives the same picture, going up or coming down
		float up = 1 - Eased((state.m_fGear - DOORS) / (1 - DOORS));
		float opened = Eased(state.m_fGear / DOORS);
		// open while the legs travel, shut again once they are down
		float cycled = opened * (1 - Eased((state.m_fGear - CLOSED) / (1 - CLOSED)));

		for (int i = 0; i < m_aEntities.Count(); i++)
		{
			IEntity entity = m_aEntities[i];
			if (!entity)
				continue;
			ISA_FC_PartData part = m_aData[i];

			// stowed, the legs are inside: gone while the doors shut over them
			bool shown = !part.m_bGear || state.m_fGear > DOORS + 0.1;
			if (part.m_iControlSeat == 1) shown = !pilotControls;
			if (part.m_iControlSeat == 2) shown = !rearControls;
			if (part.m_bStowed)
				shown = state.m_fGear < 0.02;
			if (shown != m_aShown[i])
			{
				m_aShown[i] = shown;
				if (shown)
					entity.SetFlags(EntityFlags.VISIBLE, true);
				else
					entity.ClearFlags(EntityFlags.VISIBLE, true);
				m_aAngle[i] = 1000;
			}

			float control = part.m_fPitch * m_fStickPitch + part.m_fRoll * m_fStickRoll + part.m_fYaw * m_fStickYaw;
			float bank = 0;
			float slide = 0;
			if (part.m_bPilotControl)
			{
				control = part.m_fPitch * inputs.m_fPitch + part.m_fRoll * inputs.m_fRoll + part.m_fYaw * inputs.m_fYaw
					+ part.m_fBrake * inputs.Pedal(part.m_vHinge[0]);
				bank = part.m_fStickBank * inputs.m_fRoll;
				slide = part.m_fPedalSlide * inputs.m_fYaw;
			}
			float angle = part.m_fOffset + control + part.m_fThrottle * ISA_FC_Engine.Lever(state, inputs.m_fThrottle) + part.m_fFlaps * state.m_fFlaps
				+ part.m_fAirbrake * state.m_fAirbrake + part.m_fAoa * m_fWind;
			angle = Math.Clamp(angle, part.m_fMin, part.m_fMax) + part.m_fRetract * up + part.m_fDoor * opened
				+ part.m_fCycle * cycled;
			float opening = m_fNozzleRight;
			if (part.m_vHinge[0] < 0)
				opening = m_fNozzleLeft;
			angle += part.m_fNozzle * opening + part.m_fHook * state.m_fHook + part.m_fCanopy * state.m_fCanopy
				+ part.m_fProbe * state.m_fProbe + part.m_fSweep * state.m_fSweep;
			if (part.m_fIntake > 0)
			{
				angle = Intake(state, part);
				if (m_aAngle[i] != 1000)
					angle = ISA_FC_Math.Approach(m_aAngle[i], angle, 12 * dt);
			}
			if (part.m_fTurns != 0)
			{
				m_aRoll[i] = Math.Repeat(m_aRoll[i] + part.m_fTurns * state.m_fRpm * dt, 360);
				angle += m_aRoll[i];
			}
			if (part.m_fSteer != 0 && state.m_bOnGround && !state.m_bCrashed && state.m_fGear >= 0.95)
				angle += Math.Clamp(inputs.m_fYaw, -1, 1) * gear.SteeringLimit(part.m_fSteer, state.m_fSpeed, gear.Wheelbase()) * Math.RAD2DEG;
			float lift = 0;
			if (part.m_bGear && part.m_fRetract != 0 && part.m_iParent < 0 && state.m_fGear > 0.95)
				lift = Given(owner, gear, environment, part);
			if (part.m_fSpin > 0)
				Roll(i, part, state, dt);

			bool carried = part.m_iParent >= 0 && part.m_iParent < i && m_aMoved[part.m_iParent];
			m_aMoved[i] = carried || slide != m_aSlide[i] || Math.AbsFloat(bank - m_aBank[i]) >= STEP
				|| Math.AbsFloat(angle - m_aAngle[i]) >= Finest(part) || Math.AbsFloat(lift - m_aLift[i]) >= 0.005
				|| part.m_fSpin > 0 && Math.AbsFloat(m_aRoll[i] - m_aPlaced[i]) >= 1;
			if (!m_aMoved[i])
				continue;
			m_aAngle[i] = angle;
			m_aBank[i] = bank;
			m_aSlide[i] = slide;
			m_aLift[i] = lift;
			m_aPlaced[i] = m_aRoll[i];
			Place(entity, i, angle, lift);
		}
	}

	protected float Eased(float share)
	{
		share = Math.Clamp(share, 0, 1);
		return share * share * (3 - 2 * share);
	}

	//! A wheel takes the speed of the ground it is on, and runs down after it leaves it
	protected void Roll(int i, ISA_FC_PartData part, ISA_FC_State state, float dt)
	{
		if (state.m_bOnGround)
			m_aRate[i] = vector.Dot(state.m_vVelocity, state.m_vForward) / part.m_fSpin * Math.RAD2DEG;
		else
			m_aRate[i] = ISA_FC_Math.Approach(m_aRate[i], 0, 4000 * dt);
		// faster than this the eye reads it as standing or running backwards
		float turn = Math.Clamp(m_aRate[i] * dt, -50, 50);
		m_aRoll[i] = m_aRoll[i] + turn;
		if (m_aRoll[i] >= 360)
			m_aRoll[i] = m_aRoll[i] - 360;
		if (m_aRoll[i] < 0)
			m_aRoll[i] = m_aRoll[i] + 360;
	}

	//------------------------------------------------------------------------------------------------
	//! A leg that gives under braking or a hard landing slides up into the body, so that the tyre stays on the
	//! ground. The model is drawn as the aircraft stands. Read off the ground, so every machine sees it
	protected float Given(IEntity owner, ISA_FC_GearData gear, ISA_FC_Environment environment, ISA_FC_PartData part)
	{
		float nearest = float.MAX;
		vector wheel;
		int found = -1;
		for (int i = 0; i < gear.m_aWheels.Count(); i++)
		{
			ISA_FC_Wheel candidate = gear.m_aWheels[i];
			vector apart = candidate.m_vPosition - part.m_vHinge;
			float distance = apart[0] * apart[0] + apart[2] * apart[2];
			if (distance < nearest)
			{
				nearest = distance;
				wheel = candidate.m_vPosition;
				found = i;
			}
		}
		vector place = owner.CoordToParent(wheel);
		float ground = owner.GetWorld().GetSurfaceY(place[0], place[2]);
		// what the wheel stands on, where this machine has felt for it: it may lie above the terrain
		if (environment && found >= 0 && found < environment.m_aWheels.Count() && environment.m_aWheels[found].m_bValid)
			ground = environment.m_aWheels[found].HeightAt(place);
		float depth = ground - place[1];
		return Math.Clamp(depth - gear.m_fStaticCompression, 0, Math.Max(0, gear.m_fTravel - gear.m_fStaticCompression));
	}

	//------------------------------------------------------------------------------------------------
	protected float Opening(ISA_FC_State side, float idle, float target, float previous, float dt)
	{
		if (idle >= 0)
		{
			if (side.m_fNozzlePosition >= 0)
				return side.m_fNozzlePosition;
			target = ISA_FC_Engine.Nozzle(side, idle);
		}
		return ISA_FC_Math.Approach(previous, target, dt * 0.8);
	}

	protected void Place(IEntity entity, int i, float angle, float lift)
	{
		ISA_FC_PartData part = m_aData[i];
		vector axis = part.m_vAxis;
		axis.Normalize();
		float cosine = Math.Cos(angle * Math.DEG2RAD);
		float sine = Math.Sin(angle * Math.DEG2RAD);
		float rolled = 0;
		if (part.m_fSpin > 0)
			rolled = m_aRoll[i] * Math.DEG2RAD;
		float round = Math.Cos(rolled);
		float across = Math.Sin(rolled);
		float bank = (part.m_fAround + m_aBank[i]) * Math.DEG2RAD;
		float seated = Math.Cos(bank);
		float swung = Math.Sin(bank);
		vector axle = part.m_vSpinAxis;
		if (part.m_fSpin > 0)
		{
			if (axle.LengthSq() < 0.000001) axle = Vector(1, 0, 0);
			else axle.Normalize();
		}
		vector mat[4];
		for (int k = 0; k < 3; k++)
		{
			vector unit = vector.Zero;
			unit[k] = 1;
			// a wheel rolls on its axle first, then turns with whatever lays it down
			vector own = Turned(Turned(unit, axle, round, across), axis, cosine, sine);
			mat[k] = Turned(own, Vector(0, 0, 1), seated, swung);
		}
		mat[3] = part.m_vHinge + Vector(0, lift, m_aSlide[i]);
		if (part.m_fSpin > 0)
		{
			// Rotate about the hub before the leg carries the wheel into its bay.
			vector shift = part.m_vSpinCenter - Turned(part.m_vSpinCenter, axle, round, across);
			mat[3] = mat[3] + Turned(Turned(shift, axis, cosine, sine), Vector(0, 0, 1), seated, swung);
		}
		if (part.m_iParent >= 0 && part.m_iParent < i)
		{
			ISA_FC_Pose above = m_aPoses[part.m_iParent];
			vector offset = mat[3] - m_aData[part.m_iParent].m_vHinge;
			mat[3] = above.m_aMat[3] + above.m_aMat[0] * offset[0] + above.m_aMat[1] * offset[1] + above.m_aMat[2] * offset[2];
			for (int n = 0; n < 3; n++)
			{
				vector carried = mat[n];
				mat[n] = above.m_aMat[0] * carried[0] + above.m_aMat[1] * carried[1] + above.m_aMat[2] * carried[2];
			}
		}
		ISA_FC_Pose pose = m_aPoses[i];
		for (int c = 0; c < 4; c++)
		{
			pose.m_aMat[c] = mat[c];
		}
		ISA_VC_Motion.SetLocal(entity, mat);
	}

	//! Rodrigues. Written out so that the sense of rotation is the one of tools/gen_f16_model.py
	protected vector Turned(vector v, vector k, float cosine, float sine)
	{
		return ISA_VC_Math.Rotate(v, k, cosine, sine);
	}

	//------------------------------------------------------------------------------------------------
	// Share one texture across both seats and all marked parts on this client.
	void ShowLegends(ISA_FC_CockpitData cockpit, ISA_FC_DisplayStation station)
	{
		if (!station)
		{
			if (m_LampPanel) m_LampPanel.Delete();
			m_LampPanel = null;
			return;
		}
		if (!m_LampPanel)
		{
			m_LampPanel = new ISA_FC_LampPanel(cockpit);
			foreach (int i, ISA_FC_PartData part : m_aData)
				if (part.m_bLampSheet && m_aEntities[i]) m_LampPanel.Attach(m_aEntities[i]);
		}
		m_LampPanel.Draw(station.m_Annunciators.m_iLights, station.m_iCautionLight);
	}

	void Delete()
	{
		if (m_LampPanel) m_LampPanel.Delete();
		m_LampPanel = null;
		foreach (IEntity entity : m_aEntities)
		{
			if (entity)
				SCR_EntityHelper.DeleteEntityAndChildren(entity);
		}
		m_aEntities.Clear();
	}
}

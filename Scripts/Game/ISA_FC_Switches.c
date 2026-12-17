//! The switches, knobs and buttons of a cockpit, clickable without the game's own interaction: the one under the
//! pointer is ringed and named, a click works it. What it then does is the pilot controller's affair.
class ISA_FC_Switches
{
	protected static const ResourceName FONT = "{D3E75BCBECEB273E}UI/Fonts/NotoSans/NotoSans-Enhanced-Regular-JP-KOR-SC-LAT.fnt";
	protected static const float LEAST = 11;     // [px] the smallest a switch can be aimed at

	protected ISA_FC_AircraftComponent m_Plane;
	protected ref array<int> m_aStates;
	protected ref ISA_FC_Lights m_SeatLights;
	protected ref ISA_FC_CockpitData m_Data;
	protected ref array<IEntity> m_aModels = {};    // by switch, null for a button
	protected WorkspaceWidget m_Workspace;
	protected Widget m_wCanvas;
	protected TextWidget m_wName;
	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};
	protected ref array<vector> m_aProjected = {};
	protected bool m_bFromEye;                      // projected from the eye's place in the aircraft
	protected vector m_vEye;
	protected vector m_vRight;
	protected vector m_vUp;
	protected vector m_vAhead;
	protected float m_fFocal;                       // [px] on the screen for a tangent of one
	protected float m_fPressed;                     // [s] until which the ring shows the press
	protected ref set<int> m_Back = new set<int>(); // switches the button is stepping back down
	protected int m_iLeftLever = -1;
	protected int m_iRightLever = -1;
	protected int m_iLeftLevel = -1;
	protected int m_iRightLevel = -1;
	protected float m_fPickX, m_fPickY;
	protected int m_iRockerWay;
	protected float m_fCrankRelease;
	protected float m_fFuelTestRelease;
	protected float m_fLampRelease;
	protected int m_iPushed = -1;                   // the button shown pushed in, until m_fPressed

	//------------------------------------------------------------------------------------------------
	void ISA_FC_Switches(ISA_FC_AircraftComponent plane, ISA_FC_CockpitData data, Widget parent, array<int> localStates = null)
	{
		m_Plane = plane;
		m_aStates = localStates;
		if (!m_aStates)
			m_aStates = plane.SwitchStates();
		m_Data = data;
		m_iLeftLever = Find("FC_LIMIT_L");
		m_iRightLever = Find("FC_LIMIT_R");
		if (Find("FC_PANEL_BRT") >= 0) m_SeatLights = new ISA_FC_Lights();
		m_Workspace = GetGame().GetWorkspace();
		int flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wCanvas = m_Workspace.CreateWidget(WidgetType.CanvasWidgetTypeID, flags, Color.FromInt(0xFFFFFFFF), 2, parent);
		FrameSlot.SetAnchorMin(m_wCanvas, 0, 0);
		FrameSlot.SetAnchorMax(m_wCanvas, 1, 1);
		FrameSlot.SetOffsets(m_wCanvas, 0, 0, 0, 0);
		m_wName = TextWidget.Cast(m_Workspace.CreateWidget(WidgetType.TextWidgetTypeID, flags, Color.FromInt(0xFFFFFFFF), 3, parent));
		FrameSlot.SetAnchorMin(m_wName, 0, 0);
		FrameSlot.SetAnchorMax(m_wName, 0, 0);
		FrameSlot.SetSizeToContent(m_wName, true);
		m_wName.SetFont(FONT);
		m_wName.SetExactFontSize(15);
		m_wName.SetVisible(false);

		// where they were left; the first time, where they belong
		array<int> states = m_aStates;
		if (states.Count() != data.m_aSwitches.Count())
		{
			states.Clear();
			int seconds = ISA_FC_Math.TimeOfDay();
			bool night = seconds < 21600 || seconds >= 64800;
			foreach (ISA_FC_SwitchData first : data.m_aSwitches)
			{
				int initial = first.m_iStart;
				if (night && initial == 0)
				{
					if (first.m_sId == "CONSOLES" || first.m_sId == "INST_PNL") initial = 2;
					if (first.m_sId == "FLOOD") initial = 1;
					if (first.m_sId == "FC_FLOOD")
					{
						initial = 4;
						if (first.m_iPositions == 3) initial = 1;
					}
				}
				states.Insert(initial);
			}
		}

		IEntity owner = m_Plane.GetOwner();
		for (int i = 0; i < data.m_aSwitches.Count(); i++)
		{
			ResourceName prefab = data.m_aSwitches[i].m_sModel;
			if (!data.m_aSwitches[i].m_bEmbedded && prefab.IsEmpty())
				prefab = Prefab(data.m_aSwitches[i].m_iKind);
			IEntity model;
			if (!prefab.IsEmpty())
				model = ISA_FC_Ordnance.Model(owner.GetWorld(), prefab, owner.GetOrigin());
			m_aModels.Insert(model);
			if (!model)
				continue;
			ISA_FC_Ordnance.Attach(owner, model);
			Turn(i);
		}
	}

	protected ResourceName Prefab(int kind)
	{
		switch (kind)
		{
			case ISA_FC_ESwitch.TOGGLE: return m_Data.m_sToggle;
			case ISA_FC_ESwitch.KNOB: return m_Data.m_sKnob;
			case ISA_FC_ESwitch.HANDLE: return m_Data.m_sHandle;
			case ISA_FC_ESwitch.GUARD: return m_Data.m_sGuard;
		}
		return ResourceName.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Puts the model of a switch where its state says. The turns are those of tools/gen_f16_model.py
	protected void Turn(int index)
	{
		IEntity model = m_aModels[index];
		if (!model)
			return;
		ISA_FC_SwitchData data = m_Data.m_aSwitches[index];
		int state = m_aStates[index];
		if (data.m_bStaticOnly) state = data.m_iStart;
		if (!data.m_sModel.IsEmpty())
		{
			if (data.m_bRocker)
			{
				state = data.m_iStart;
				if (index == m_iPushed) state += m_iRockerWay;
			}
			else if (data.m_iKind == ISA_FC_ESwitch.BUTTON)
			{
				state = 0;
				if (index == m_iPushed)
					state = 1;
			}
			Pose(model, data, state);
			return;
		}
		float turn;
		if (data.m_iKind == ISA_FC_ESwitch.KNOB)
			turn = (state - (data.m_iPositions - 1) * 0.5) * 50;
		else if (data.m_iKind == ISA_FC_ESwitch.HANDLE)
		{
			turn = -5;
			if (state == 0)
				turn = 45;
		}
		else
		{
			float most = Math.Max(1, data.m_iPositions - 1);
			turn = (state / most - 0.5) * 52;
		}
		float c = Math.Cos(turn * Math.DEG2RAD);
		float s = Math.Sin(turn * Math.DEG2RAD);
		vector up = data.m_vUp.Normalized();
		vector on = data.m_vOn.Normalized();
		vector right = Cross(up, on);
		vector mat[4];
		if (data.m_iKind == ISA_FC_ESwitch.KNOB)
		{
			mat[0] = right * c - on * s;
			mat[1] = up;
			mat[2] = on * c + right * s;
		}
		else
		{
			mat[0] = right;
			mat[1] = up * c + on * s;
			mat[2] = on * c - up * s;
		}
		mat[3] = data.m_vPosition;
		model.SetLocalTransform(mat);
		model.Update();
	}

	//! Its own model, as FlightGear moves it: turned about the axis through the pivot and slid along it
	protected void Pose(IEntity model, ISA_FC_SwitchData data, int state)
	{
		float turn = data.m_fDetentAngle * (state - data.m_iStart);
		float slide;
		if (data.m_aTurns && data.m_aTurns.Count() > 0)
			turn = data.m_aTurns[Math.ClampInt(state, 0, data.m_aTurns.Count() - 1)];
		if (data.m_aSlides && data.m_aSlides.Count() > 0)
			slide = Slide(data, state);
		vector a = data.m_vAxis.Normalized();
		float c = Math.Cos(turn * Math.DEG2RAD);
		float s = Math.Sin(turn * Math.DEG2RAD);
		float t = 1 - c;
		// the rows are where the model's own x, y and z go (Rodrigues)
		vector mat[4];
		mat[0] = Vector(t * a[0] * a[0] + c, t * a[0] * a[1] + s * a[2], t * a[0] * a[2] - s * a[1]);
		mat[1] = Vector(t * a[0] * a[1] - s * a[2], t * a[1] * a[1] + c, t * a[1] * a[2] + s * a[0]);
		mat[2] = Vector(t * a[0] * a[2] + s * a[1], t * a[1] * a[2] - s * a[0], t * a[2] * a[2] + c);
		mat[3] = data.m_vPivot + a * slide;
		model.SetLocalTransform(mat);
		model.Update();
	}

	protected vector Cross(vector a, vector b)
	{
		return Vector(a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]);
	}

	//! \param own project from this eye, given in the aircraft with its across, up and ahead, and not through the world
	void SetEye(bool own, vector eye, vector right, vector up, vector ahead)
	{
		m_bFromEye = own;
		m_vEye = eye;
		m_vRight = right;
		m_vUp = up;
		m_vAhead = ahead;
	}

	//! Where a switch is on the screen and how large [px]. False when behind the eye
	protected bool OnScreen(ISA_FC_SwitchData data, out float x, out float y, out float size)
	{
		// no radius: worked by keys only, not with the pointer (the throttle's cutoff stop)
		if (data.m_bStaticOnly || data.m_fRadius <= 0)
			return false;
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		vector view[4];
		camera.GetWorldTransform(view);
		IEntity owner = m_Plane.GetOwner();
		BaseWorld world = owner.GetWorld();
		if (!m_bFromEye)
		{
			vector at = owner.CoordToParent(Where(data));
			vector seen = m_Workspace.ProjWorldToScreenNative(at, world);
			vector edge = m_Workspace.ProjWorldToScreenNative(at + view[0] * data.m_fRadius, world);
			x = seen[0];
			y = seen[1];
			size = Math.Max(LEAST, Math.Sqrt((edge[0] - x) * (edge[0] - x) + (edge[1] - y) * (edge[1] - y)));
			return seen[2] > 0;
		}
		vector way = Where(data) - m_vEye;
		float depth = vector.Dot(way, m_vAhead);
		if (depth < 0.05)
			return false;
		x = m_Workspace.GetWidth() * 0.5 + m_fFocal * vector.Dot(way, m_vRight) / depth;
		y = m_Workspace.GetHeight() * 0.5 - m_fFocal * vector.Dot(way, m_vUp) / depth;
		size = Math.Max(LEAST, m_fFocal * data.m_fRadius / depth);
		return true;
	}

	//! How wide the view is, asked of the game with points so far off that a camera a few metres behind does not matter
	protected void Focal(CameraBase camera)
	{
		vector view[4];
		camera.GetWorldTransform(view);
		BaseWorld world = m_Plane.GetOwner().GetWorld();
		vector middle = m_Workspace.ProjWorldToScreenNative(view[3] + view[2] * 10000, world);
		vector aside = m_Workspace.ProjWorldToScreenNative(view[3] + (view[2] + view[0] * 0.1) * 10000, world);
		m_fFocal = Math.Sqrt((aside[0] - middle[0]) * (aside[0] - middle[0]) + (aside[1] - middle[1]) * (aside[1] - middle[1])) * 10;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the switch nearest the pointer [px] among those it is on, -1 none
	int Pick(CameraBase camera, float x, float y)
	{
		Focal(camera);
		m_aProjected.Resize(m_Data.m_aSwitches.Count());
		for (int i = 0; i < m_aProjected.Count(); i++)
		{
			float sx, sy, size;
			if (OnScreen(m_Data.m_aSwitches[i], sx, sy, size))
				m_aProjected[i] = Vector(sx, sy, size);
			else
				m_aProjected[i] = vector.Zero;
		}
		return PickDrawn(x, y);
	}

	//! Click against the frame that was shown, even if the aircraft has moved since.
	int PickDrawn(float x, float y)
	{
		m_fPickX = x;
		m_fPickY = y;
		return ISA_VC_Input.Pick(m_aProjected, x, y);
	}

	//! For the log: the switch whose middle is nearest the point, and how far off [px]
	string Nearest(float x, float y)
	{
		string found = "none";
		float least = 100000;
		for (int i = 0; i < m_Data.m_aSwitches.Count(); i++)
		{
			float sx, sy, size;
			if (!OnScreen(m_Data.m_aSwitches[i], sx, sy, size))
				continue;
			float apart = Math.Sqrt((sx - x) * (sx - x) + (sy - y) * (sy - y));
			if (apart >= least)
				continue;
			least = apart;
			found = m_Data.m_aSwitches[i].m_sId;
		}
		return found + " " + Math.Round(least).ToString();
	}

	// The limit dial keeps its detent while the grip follows the effective throttle.
	protected float Slide(ISA_FC_SwitchData data, int state)
	{
		if ((data.m_sId == "FC_LIMIT_L" || data.m_sId == "FC_LIMIT_R") && m_Plane.GetState().m_Twin)
		{
			float level = m_Plane.GetState().m_Twin.Throttle(m_Plane.GetInputs().m_fThrottle, data.m_sId == "FC_LIMIT_R");
			return data.m_aSlides[0] * (1 - level * state * 0.1);
		}
		return data.m_aSlides[Math.ClampInt(state, 0, data.m_aSlides.Count() - 1)];
	}

	void FollowThrottles()
	{
		ISA_FC_TwinSystems twin = m_Plane.GetState().m_Twin;
		float mean = m_Plane.GetInputs().m_fThrottle;
		int left = Math.Round(twin.Throttle(mean, false) * 100);
		int right = Math.Round(twin.Throttle(mean, true) * 100);
		if (m_iLeftLever < 0 && m_iRightLever < 0)
		{
			Follow("FC_THROTTLE_L", left);
			Follow("FC_THROTTLE_R", right);
			return;
		}
		if (left != m_iLeftLevel && m_iLeftLever >= 0) Turn(m_iLeftLever);
		if (right != m_iRightLevel && m_iRightLever >= 0) Turn(m_iRightLever);
		m_iLeftLevel = left;
		m_iRightLevel = right;
	}

	//! Where a switch is now: those on the throttle go with it
	protected vector Where(ISA_FC_SwitchData data)
	{
		// Follow long levers after they move, including when operated by a keyboard binding.
		if ((data.m_sId == "FC_LIMIT_L" || data.m_sId == "FC_LIMIT_R" || data.m_sId.IndexOf("FC_THROTTLE_") == 0) && data.m_aSlides && !data.m_aSlides.IsEmpty())
			return data.m_vPosition + data.m_vAxis.Normalized() * Slide(data, State(data.m_sId, data.m_iStart));
		if (data.m_fDetentAngle != 0 && (data.m_iKind != ISA_FC_ESwitch.KNOB || data.m_sId.IndexOf("FC_THROTTLE_") == 0))
		{
			float turn = data.m_fDetentAngle * (State(data.m_sId, data.m_iStart) - data.m_iStart) * Math.DEG2RAD;
			return data.m_vPivot + ISA_VC_Math.Rotate(data.m_vPosition - data.m_vPivot, data.m_vAxis.Normalized(), Math.Cos(turn), Math.Sin(turn));
		}
		ISA_FC_HandsData hands = m_Plane.GetData().m_Hands;
		if (!hands || data.m_sId != "SPD_BRK" && data.m_sId.IndexOf("THR_") != 0)
			return data.m_vPosition;
		float lever = ISA_FC_Engine.Lever(m_Plane.GetState(), m_Plane.GetInputs().m_fThrottle);
		float angle = (lever - 0.5) * hands.m_fThrottleSwing * Math.DEG2RAD;
		vector arm = data.m_vPosition - hands.m_vThrottleAxle;
		return hands.m_vThrottleAxle + Vector(arm[0], arm[1] * Math.Cos(angle) - arm[2] * Math.Sin(angle),
			arm[2] * Math.Cos(angle) + arm[1] * Math.Sin(angle));
	}

	//------------------------------------------------------------------------------------------------
	//! Works the switch: way +1 up or clockwise, -1 the other way, 0 the button: on, and back from the end.
	//! \return its new state
	int Work(int index, int way)
	{
		ISA_FC_SwitchData data = m_Data.m_aSwitches[index];
		if (data.m_bStaticOnly) return -1;
		array<int> states = m_aStates;
		m_fPressed = ISA_FC_Sensor.Now() + 0.15;
		if (data.m_bRocker)
		{
			if (way == 0) way = ClickStep(index);
			m_iRockerWay = Math.ClampInt(way, -1, 1);
			int lastRocker = m_iPushed;
			m_iPushed = index;
			if (lastRocker >= 0 && lastRocker != index) Turn(lastRocker);
		}
		if (data.m_sId == "FC_LAMP_TEST")
		{
			m_fLampRelease = m_fPressed;
			states[index] = 1;
			if (way < 0) states[index] = 0;
			Turn(index);
			return states[index];
		}
		if (data.m_sId == "FC_CRANK")
		{
			m_fCrankRelease = m_fPressed;
			states[index] = 1 + Math.ClampInt(way, -1, 1);
			Turn(index);
			return states[index];
		}
		if (data.m_iKind == ISA_FC_ESwitch.BUTTON)
		{
			int was = m_iPushed;
			m_iPushed = index;
			if (was >= 0 && was != index)
				Turn(was);
			Turn(index);
			return states[index];
		}
		int count = Math.MaxInt(2, data.m_iPositions);
		if (way == 0 && count == 2)
		{
			states[index] = 1 - states[index];
		}
		// only the heading and course knobs go round; the others stop at their ends
		else if (data.m_iKind == ISA_FC_ESwitch.KNOB && (Id(index).IndexOf("EHSI_") == 0 || Id(index) == "FC_HDG" || Id(index) == "FC_CRS"
			|| Id(index) == "FC_REF_HDG" || Id(index) == "FC_REF_CRS"))
		{
			states[index] = (states[index] + way + count) % count;
		}
		else
		{
			if (way == 0)
				way = NextStep(index, count);
			states[index] = Math.ClampInt(states[index] + way, 0, count - 1);
		}
		if (data.m_sId == "FC_FUEL_IND" && states[index] == 0)
			m_fFuelTestRelease = m_fPressed;
		Turn(index);
		return states[index];
	}

	//! Brings a switch to what the aircraft says, as after a key was pressed
	void Follow(string id, int state)
	{
		int index = Find(id);
		if (index < 0)
			return;
		array<int> states = m_aStates;
		if (states[index] == state)
			return;
		states[index] = state;
		Turn(index);
	}

	int Initial(int index)
	{
		return m_Data.m_aSwitches[index].m_iStart;
	}

	int Find(string id)
	{
		for (int i = 0; i < m_Data.m_aSwitches.Count(); i++)
		{
			if (m_Data.m_aSwitches[i].m_sId == id)
				return i;
		}
		return -1;
	}

	//! \return the state of a switch, or the given one if there is none
	int State(string id, int otherwise)
	{
		int index = Find(id);
		if (index < 0)
			return otherwise;
		return m_aStates[index];
	}

	//! Click advances one detent. Reverse at a stop, but keep winding circular knobs.
	int ClickStep(int index)
	{
		if (m_Data.m_aSwitches[index].m_bRocker)
		{
			if (index < m_aProjected.Count() && m_fPickY > m_aProjected[index][1]) return -1;
			return 1;
		}
		if (Id(index) == "FC_CRANK")
		{
			if (index < m_aProjected.Count() && m_fPickX < m_aProjected[index][0]) return -1;
			return 1;
		}
		if (!Knob(index) || Id(index) == "EHSI_CRS")
			return 0;
		ISA_FC_SwitchData data = m_Data.m_aSwitches[index];
		if (data.m_iPositions == 360)
			return 1;
		return NextStep(index, Math.MaxInt(2, data.m_iPositions));
	}

	protected int NextStep(int index, int count)
	{
		if (m_aStates[index] >= count - 1)
			m_Back.Insert(index);
		else if (m_aStates[index] <= 0)
			m_Back.RemoveItem(index);
		if (m_Back.Contains(index))
			return -1;
		return 1;
	}

	bool Knob(int index)
	{
		// the thumb wheels of the control panel are listed as keys, having no places
		string id = Id(index);
		return m_Data.m_aSwitches[index].m_iKind == ISA_FC_ESwitch.KNOB || id.IndexOf("WHEEL_") == 0
			|| id.IndexOf("MFD") == 0 && id.IndexOf("_BRT") > 0
			|| id == "THR_DGFT" || id == "THR_ANT";
	}

	//! \return whether the wheel moves it: a knob, or a switch with more than two places
	bool Turns(int index)
	{
		ISA_FC_SwitchData data = m_Data.m_aSwitches[index];
		return Knob(index) || data.m_iKind != ISA_FC_ESwitch.BUTTON;
	}

	string Id(int index)
	{
		return m_Data.m_aSwitches[index].m_sId;
	}

	//------------------------------------------------------------------------------------------------
	//! Rings and names the switch under the pointer. \param dot a mark where the eye aims, without a cursor
	void Draw(int index, bool dot, float x, float y)
	{
		m_aCommands.Clear();
		if (m_fFuelTestRelease > 0 && ISA_FC_Sensor.Now() >= m_fFuelTestRelease)
		{
			m_fFuelTestRelease = 0;
			if (State("FC_FUEL_IND", 1) == 0) Follow("FC_FUEL_IND", 1);
		}
		if (m_fCrankRelease > 0 && ISA_FC_Sensor.Now() >= m_fCrankRelease)
		{
			m_fCrankRelease = 0;
			Follow("FC_CRANK", 1);
		}
		// the button pushed comes back out
		if (m_iPushed >= 0 && ISA_FC_Sensor.Now() >= m_fPressed)
		{
			int pushed = m_iPushed;
			m_iPushed = -1;
			Turn(pushed);
		}
		bool named = false;
		if (index >= 0)
		{
			ISA_FC_SwitchData data = m_Data.m_aSwitches[index];
			vector drawn = m_aProjected[index];
			float sx = drawn[0];
			float sy = drawn[1];
			float radius = drawn[2];
			int colour = 0xFFE8F0E8;
			if (ISA_FC_Sensor.Now() < m_fPressed)
				colour = 0xFF40FF60;
			Ring(sx, sy, radius, colour);
			// with where it stands now
			string words = data.m_sName;
			array<string> places = {};
			data.m_sPlaces.Split("|", places, false);
			int state = m_aStates[index];
			if (state >= 0 && state < places.Count())
				words = string.Format("%1 : %2", words, places[state]);
			if (data.m_sId.IndexOf("FC_THROTTLE_") == 0)
				words = string.Format("%1  %2", data.m_sName, state);
			if (data.m_sId == "FC_REF_HDG" || data.m_sId == "FC_REF_CRS")
				words = string.Format("%1  %2 DEG", data.m_sName, state.ToString(3));
			if (data.m_sId == "FC_QNH" || data.m_sId == "FC_BARO")
			{
				int pressure = 2500 + state;
				if (data.m_sId == "FC_BARO") pressure += 300;
				int fraction = pressure % 100;
				words = string.Format("%1  %2.%3 inHg", data.m_sName, pressure / 100, fraction.ToString(2));
			}
			m_wName.SetText(words);
			FrameSlot.SetPos(m_wName, m_Workspace.DPIUnscale(sx + radius + 6), m_Workspace.DPIUnscale(sy - radius - 6));
			named = true;
			if (dot)
				Ring(x, y, 2, colour);
		}
		m_wName.SetVisible(named);
		CanvasWidget.Cast(m_wCanvas).SetDrawCommands(m_aCommands);
	}

	protected void Ring(float x, float y, float radius, int colour)
	{
		LineDrawCommand line = new LineDrawCommand();
		line.m_iColor = colour;
		line.m_fWidth = 2;
		line.m_Vertices = {};
		for (int i = 0; i <= 20; i++)
		{
			float a = i * 18 * Math.DEG2RAD;
			line.m_Vertices.Insert(x + Math.Cos(a) * radius);
			line.m_Vertices.Insert(y + Math.Sin(a) * radius);
		}
		m_aCommands.Insert(line);
	}

	//------------------------------------------------------------------------------------------------
	void SeatLighting(bool powered, vector eye)
	{
		if (!m_SeatLights) return;
		float level = 0;
		if (powered) level = 0.1;
		int index = Find("FC_FLOOD");
		int flood = State("FC_FLOOD", 0);
		if (index >= 0 && m_Data.m_aSwitches[index].m_iPositions == 3)
		{
			if (flood == 0) flood = 4;
			else if (flood == 1) flood = 0;
			else flood = 10;
		}
		if (m_fLampRelease > 0 && ISA_FC_Sensor.Now() >= m_fLampRelease)
		{
			Follow("FC_LAMP_TEST", 0);
			m_fLampRelease = 0;
		}
		float dimmer = level;
		int panel = Find("FC_PANEL_BRT");
		if (powered && panel >= 0) dimmer = 1.0 / Math.MaxInt(1, m_Data.m_aSwitches[panel].m_iPositions - 1);
		float red = 0;
		int redSwitch = State("FC_RED_FLOOD", -1);
		if (redSwitch >= 0) red = dimmer * State("FC_CONSOLE_BRT", 0) * (redSwitch + 1) / 3.0;
		float indexer = 0;
		ISA_FC_State flight = m_Plane.GetState();
		if (flight && flight.m_fGear > 0.99) indexer = dimmer * State("FC_INDEX_BRT", 0);
		if (indexer > 0 && State("FC_HOOK_BYPASS", 1) == 0 && flight.m_fHook < 0.99 && Math.Mod(ISA_FC_Sensor.Now(), 1) >= 0.5)
			indexer = 0;
		m_SeatLights.ExtraLighting(m_Plane.GetOwner(), eye, dimmer * State("FC_PANEL_BRT", 0) * State("FC_COMPASS_LT", 0),
			red, redSwitch == 2, dimmer * State("FC_ACM_BRT", 0), indexer);
		m_SeatLights.SeatLighting(m_Plane.GetOwner(), eye, dimmer * State("FC_CONSOLE_BRT", 0),
			dimmer * State("FC_PANEL_BRT", 0), level * flood, m_Data, level * State("FC_CHART_BRT", 0));
	}

	void Delete()
	{
		if (m_SeatLights) m_SeatLights.Delete();
		foreach (IEntity model : m_aModels)
		{
			if (model)
				SCR_EntityHelper.DeleteEntityAndChildren(model);
		}
		m_aModels.Clear();
		if (m_wCanvas)
			m_wCanvas.RemoveFromHierarchy();
		if (m_wName)
			m_wName.RemoveFromHierarchy();
		m_wCanvas = null;
		m_wName = null;
	}
}

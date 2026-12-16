//! In the seat of an aircraft the head turns all the way round, to read what is behind. In the first person with the
//! mouse the view is turned here and nowhere else: the game's own head is held looking ahead, since a head turning
//! under the camera drags it about and the switches cannot be aimed at. With a gamepad the game's own look stays.
modded class CharacterCamera1stPersonVehicle
{
	protected static const float ISA_LEAN = 0.20;        // [m] the head comes aside, toward the way it looks: to reach the consoles behind
	protected static const float ISA_LEAN_FROM = 10;     // [deg] of turn where the head starts to come aside
	protected static const float ISA_LEAN_FULL = 110;    // [deg] and where it is all the way over
	protected static const float ISA_NOD = 0.11;         // [m] and forward over the lap when looking down
	protected static const float ISA_PER_COUNT = 2.2;    // [deg] for one count of the mouse, at the game's sensitivity 1
	protected static const float ISA_SHIFT_PER_COUNT = 0.004; // [m] the head moves for one count of the mouse, Alt held
	protected static const float ISA_SHIFT_UP = 0.12;    // [m] how far the head moves up or down with Alt
	protected static const float ISA_ZOOM_STEP = 1.15;   // the view narrows by this for a notch of the wheel, Alt held
	protected static const float ISA_ZOOM_MOST = 5;
	// where the seated pilot's eye is from the cockpit's design eye
	protected static const float ISA_LOW = -0.063;   // the eye level with a third down the HUD's glass (2.66 to 2.915 m up)
	protected static const float ISA_BACK = 0;
	protected static const float ISA_REST_PITCH = 0;   // [deg] the view at rest: level, a third down the HUD
	protected float m_fIsaYaw;
	protected float m_fIsaPitch;
	protected float m_fIsaWide;                          // [deg] the widest the view has been: not zoomed
	protected vector m_aIsaSeat[4];                      // the pilot's body in the aircraft
	protected bool m_bIsaSeat;
	protected bool m_bIsaRear;
	protected vector m_aIsaTurn[3];                      // the way the view is turned, in the aircraft
	protected vector m_vIsaShift;                        // [m] where the pilot moved the head with Alt and the mouse
	protected float m_fIsaZoom = 1;
	protected float m_fIsaWheelAt;                       // [s] the last notch of the wheel taken for the zoom                      // how far the view is zoomed with Alt and the wheel, kept

	override void OnActivate(ScriptedCameraItem pPrevCamera, ScriptedCameraItemResult pPrevCameraResult)
	{
		super.OnActivate(pPrevCamera, pPrevCameraResult);
		m_fIsaYaw = 0;
		m_fIsaPitch = ISA_REST_PITCH;
		m_fIsaWide = 0;
		m_bIsaSeat = false;
		m_bIsaRear = false;
		m_vIsaShift = vector.Zero;
		m_fIsaZoom = 1;
	}

	override void OnUpdate(float pDt, out ScriptedCameraItemResult pOutResult)
	{
		InputManager input = GetGame().GetInputManager();
		ISA_FC_AircraftComponent plane;
		if (!m_bCameraTransition && m_OwnerVehicle)
			plane = ISA_FC_AircraftComponent.Cast(m_OwnerVehicle.FindComponent(ISA_FC_AircraftComponent));
		bool observer = plane && plane.RearView(m_OwnerCharacter);
		if (m_bIsaRear != observer)
		{
			m_bIsaRear = observer;
			m_fIsaYaw = 0;
			m_fIsaPitch = ISA_REST_PITCH;
			m_fIsaZoom = 1;
			m_vIsaShift = vector.Zero;
		}
		bool ours = plane && input.IsUsingMouseAndKeyboard();
		if (observer && plane.GetData().m_Cockpit.m_vObserverEye == vector.Zero)
			ours = false;
		// before the game works out where its head and camera are
		if (ours)
			m_Input.SetLookAtAngles(vector.Zero);
		super.OnUpdate(pDt, pOutResult);
		if (!ours)
		{
			if (plane && !observer)
				IsaTell(plane, false, vector.Zero);
			else if (observer && plane.SoloRear())
			{
				// A gamepad keeps the native camera's look rotation, but the pilot's body is still in front.
				IsaSeat(plane);
				if (m_bIsaSeat)
				{
					vector rearEye = plane.GetData().m_Cockpit.m_vObserverEye + Vector(0, ISA_LOW, ISA_BACK);
					pOutResult.m_iDirectBone = -1;
					pOutResult.m_iDirectBoneMode = EDirectBoneMode.None;
					pOutResult.m_CameraTM[3] = IsaInSeat(rearEye - m_aIsaSeat[3]);
					IsaTell(plane, false, rearEye);
				}
			}
			return;
		}

		MenuManager menus = GetGame().GetMenuManager();
		bool away = ISA_FC_CockpitMenu.CursorOut() || ISA_FC_PilotController.s_bSlewing || (menus && (menus.IsAnyMenuOpen() || menus.IsAnyDialogOpen()))
			|| SCR_EditorManagerEntity.IsOpenedInstance();
		if (!away)
		{
			float step = ISA_PER_COUNT * IsaSensitivity();
			float across = input.GetActionValue("ISA_FC_LookRight") - input.GetActionValue("ISA_FC_LookLeft");
			float up = input.GetActionValue("ISA_FC_LookUp") - input.GetActionValue("ISA_FC_LookDown");
			if (input.GetActionValue("ISA_FC_HeadMove") > 0.5)
			{
				// Alt held: the mouse moves the head up and down only, to see past the canopy's frame; the wheel
				// zooms, and the zoom stays when Alt is let go. J puts both back, Alt held or not
				float move = ISA_SHIFT_PER_COUNT * IsaSensitivity();
				input.ActivateContext("ISA_FC_CursorContext");    // where the wheel is read
				// a step for each notch, whatever the size of the value: the wheel's is read only for its sign
				float turned = input.GetActionValue("ISA_FC_Wheel");
				float now = ISA_FC_Sensor.Now();
				if (turned != 0 && now - m_fIsaWheelAt > 0.04)
				{
					m_fIsaWheelAt = now;
					float notch = ISA_ZOOM_STEP;
					if (turned < 0)
						notch = 1 / ISA_ZOOM_STEP;
					m_fIsaZoom = Math.Clamp(m_fIsaZoom * notch, 1, ISA_ZOOM_MOST);
				}
				m_vIsaShift = Vector(0, Math.Clamp(m_vIsaShift[1] + up * move, -ISA_SHIFT_UP, ISA_SHIFT_UP), 0);
			}
			else
			{
				m_fIsaYaw = Math.Clamp(m_fIsaYaw + across * step, -180, 180);
				m_fIsaPitch = Math.Clamp(m_fIsaPitch + up * step, -89, 89);
			}
			if (input.GetActionTriggered("ISA_FC_HeadReset"))
			{
				m_vIsaShift = vector.Zero;
				m_fIsaZoom = 1;
				m_fIsaYaw = 0;
				m_fIsaPitch = ISA_REST_PITCH;
			}
		}

		Math3D.AnglesToMatrix(Vector(m_fIsaYaw, m_fIsaPitch, 0), m_aIsaTurn);

		// the head comes aside as it turns, smoothly from a little off ahead
		float share = ISA_VC_Math.Share(Math.AbsFloat(m_fIsaYaw), ISA_LEAN_FROM, ISA_LEAN_FULL);
		share = share * share * (3 - 2 * share);
		float back = ISA_VC_Math.Share(Math.AbsFloat(m_fIsaYaw), 60, 150);
		float side = 1;
		if (m_fIsaYaw < 0)
			side = -1;
		// the head turns on the neck: looking down brings the eyes forward and a little lower
		float down = ISA_VC_Math.Share(-m_fIsaPitch, 20, 89);
		vector eye = vector.Zero;
		if (observer)
			eye = plane.GetData().m_Cockpit.m_vObserverEye;
		else if (plane.GetData().m_Cockpit)
			eye = plane.GetData().m_Cockpit.m_vEye;
		eye = eye + Vector(side * ISA_LEAN * share, ISA_LOW - 0.03 * down, ISA_BACK + 0.05 * back + ISA_NOD * down) + m_vIsaShift;

		// The game hangs the camera on a bone of the head, and the seated body sways, which would carry the view aside.
		// Hung on no bone, it is placed from the body's seat: the eye stays where the cockpit is built round it
		IsaSeat(plane);
		if (!m_bIsaSeat)
			return;
		pOutResult.m_iDirectBone = -1;
		pOutResult.m_iDirectBoneMode = EDirectBoneMode.None;
		pOutResult.m_fUseHeading = 0;
		for (int i = 0; i < 3; i++)
			pOutResult.m_CameraTM[i] = IsaInSeat(m_aIsaTurn[i]);
		pOutResult.m_CameraTM[3] = IsaInSeat(eye - m_aIsaSeat[3]);
		if (m_fIsaZoom > 1.001)
		{
			float half = Math.Atan2(Math.Tan(pOutResult.m_fFOV * 0.5 * Math.DEG2RAD), m_fIsaZoom) * Math.RAD2DEG;
			pOutResult.m_fFOV = half * 2;
		}
		if (!observer || plane.GetData().m_Cockpit.m_aObserverSwitches)
			IsaTell(plane, true, eye);
	}

	//! Where the body sits in the aircraft. As a child of it that is known at every moment; otherwise it is taken
	//! while standing, when the two are surely of the same instant
	protected void IsaSeat(ISA_FC_AircraftComponent plane)
	{
		if (!m_OwnerCharacter)
			return;
		if (m_OwnerCharacter.GetParent() == m_OwnerVehicle)
		{
			m_OwnerCharacter.GetLocalTransform(m_aIsaSeat);
		}
		else if (!m_bIsaSeat || plane.GetState().m_vVelocity.LengthSq() < 0.25)
		{
			vector body[4];
			m_OwnerCharacter.GetWorldTransform(body);
			for (int i = 0; i < 3; i++)
				m_aIsaSeat[i] = m_OwnerVehicle.VectorToLocal(body[i]);
			m_aIsaSeat[3] = m_OwnerVehicle.CoordToLocal(body[3]);
		}
		if (!m_bIsaSeat)
			PrintFormat("[ISA_FC] seat at %1, ahead %2, child %3", m_aIsaSeat[3], m_aIsaSeat[2],
				m_OwnerCharacter.GetParent() == m_OwnerVehicle);
		m_bIsaSeat = true;
	}

	//! A direction in the aircraft, as the body sees it
	protected vector IsaInSeat(vector way)
	{
		return Vector(vector.Dot(way, m_aIsaSeat[0]), vector.Dot(way, m_aIsaSeat[1]), vector.Dot(way, m_aIsaSeat[2]));
	}

	//! Where the eye is in the aircraft, for those who draw on the screen over it
	protected void IsaTell(ISA_FC_AircraftComponent plane, bool own, vector eye)
	{
		if (!own && eye == vector.Zero && plane.GetData() && plane.GetData().m_Cockpit)
			eye = plane.GetData().m_Cockpit.m_vEye + Vector(0, ISA_LOW, ISA_BACK);
		ISA_FC_PilotController.s_bLook = own;
		ISA_FC_PilotController.s_vLookRight = m_aIsaTurn[0];
		ISA_FC_PilotController.s_vLookUp = m_aIsaTurn[1];
		ISA_FC_PilotController.s_vLookAhead = m_aIsaTurn[2];
		ISA_FC_PilotController.s_EyeIn = m_OwnerVehicle;
		ISA_FC_PilotController.s_vEyeThere = eye;
		ISA_FC_PilotController.s_fEyeTold = ISA_FC_Sensor.Now();
	}

	//! The mouse sensitivity of the game's settings, and slower when zoomed in by as much as the settings ask
	protected float IsaSensitivity()
	{
		float sensitivity = 1;
		float curve = 1;
		BaseContainer settings = GetGame().GetGameUserSettings().GetModule("SCR_AimSensitivitySettings");
		if (settings)
		{
			settings.Get("m_fMouseSensitivity", sensitivity);
			settings.Get("m_fFOVInputCurveMouse", curve);
		}
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		if (!camera)
			return sensitivity;
		float now = camera.GetVerticalFOV();
		m_fIsaWide = Math.Max(m_fIsaWide, now);
		if (m_fIsaWide > 1)
			sensitivity *= Math.Lerp(1, Math.Clamp(now / m_fIsaWide, 0.1, 1), Math.Clamp(curve, 0, 1));
		return sensitivity;
	}
}

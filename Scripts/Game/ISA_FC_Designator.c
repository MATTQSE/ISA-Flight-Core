//! The hand held laser designator AN/PEQ-1: binoculars that carry this can lase (ISA_FC_Network.c). Its controls are

//! worked while it is inspected (the inspect key held), what is seen through it is drawn here



enum ISA_FC_EDesignator

{

	OFF,

	RANGE,     // a press takes one range

	MARK       // a press turns the laser on and off

}



[ComponentEditorProps(category:"ISA Flight Core", description : "Laser designator")]

class ISA_FC_DesignatorComponentClass : ScriptComponentClass

{

}



class ISA_FC_DesignatorComponent : ScriptComponent

{

	[Attribute("19995", desc: "How far the laser and the range finder reach [m]")]

	float m_fReach;

	[Attribute("1688", desc: "Pulse code it is handed out with, 1111 to 1788")]

		int m_iCode;



	ISA_FC_EDesignator m_iMode = ISA_FC_EDesignator.MARK;

	bool m_bLast;          // the last return counts instead of the first

	int m_iLight;          // brightness of the reticle light, 0 pushed in and off

	protected int m_iZoom = 4;       // times. 4 as in the item's prefab (gen_soflam.py), the real sight is fixed at ten



	//! \param way over 0 closer, under 0 wider, a time at a notch of the wheel

	void Zoom(float way)

	{

		if (way > 0)

			m_iZoom = Math.MinInt(m_iZoom + 1, 16);

		else

			m_iZoom = Math.MaxInt(m_iZoom - 1, 4);

		SCR_2DOpticsComponent optic = SCR_2DOpticsComponent.Cast(GetOwner().FindComponent(SCR_2DOpticsComponent));

		// under 0: the field of view is worked out from this magnification when it is next asked for

		if (!optic)

			return;

		optic.SetFovZoomed(-m_iZoom);

		// the round of the eyepiece is drawn from these two when the sight is raised: it keeps its size at every zoom

		optic.SetObjectiveFov(50.0 / m_iZoom);

	}



	override void OnPostInit(IEntity owner)

	{

		super.OnPostInit(owner);

		// the parts are in their slots a moment later

		if (!System.IsConsoleApp())

			GetGame().GetCallqueue().CallLater(Pose, 500, false, false);

	}



	//! Turns the knob, the drums and the buttons to where the settings are

	void Pose(bool firing)

	{

		SlotManagerComponent slots = SlotManagerComponent.Cast(GetOwner().FindComponent(SlotManagerComponent));

		if (!slots)

			return;

		int mode = m_iMode;

		Turn(slots, "mode", 2, -(mode - 1) * 50, vector.Zero);

		Turn(slots, "code1", 0, -((m_iCode / 100 - (m_iCode / 1000) * 10) - 1) * 45, vector.Zero);

		Turn(slots, "code2", 0, -((m_iCode / 10 - (m_iCode / 100) * 10) - 1) * 45, vector.Zero);

		Turn(slots, "code3", 0, -((m_iCode - (m_iCode / 10) * 10) - 1) * 45, vector.Zero);

		float last = 45;

		if (m_bLast)

			last = -45;

		Turn(slots, "return", 2, last, vector.Zero);

		vector out_;

		if (m_iLight > 0)

			out_ = "0 0 -0.002";

		Turn(slots, "light", 2, -m_iLight * 90, out_);

		vector down;

		if (firing)

			down = "0 -0.0025 0";

		Turn(slots, "fire", 1, 0, down);

		GetOwner().Update();

	}



	//! \param axis 0 across, 1 up, 2 forward

	protected void Turn(SlotManagerComponent slots, string name, int axis, float degrees, vector shift)

	{

		EntitySlotInfo slot = slots.GetSlotByName(name);

		if (!slot)

			return;

		float c = Math.Cos(degrees * Math.DEG2RAD);

		float s = Math.Sin(degrees * Math.DEG2RAD);

		vector mat[4];

		Math3D.MatrixIdentity4(mat);

		if (axis == 0)

		{

			mat[1] = Vector(0, c, s);

			mat[2] = Vector(0, -s, c);

		}

		else if (axis == 2)

		{

			mat[0] = Vector(c, s, 0);

			mat[1] = Vector(-s, c, 0);

		}

		mat[3] = shift;

		slot.SetAdditiveTransformLS(mat);

	}

}



//! The camera of the binoculars takes its field of view once, when they are raised. The designator's follows its zoom

modded class CharacterCameraBinoculars

{

	override void OnUpdate(float pDt, out ScriptedCameraItemResult pOutResult)

	{

		super.OnUpdate(pDt, pOutResult);

		if (m_Optics && m_Optics.GetOwner() && m_Optics.GetOwner().FindComponent(ISA_FC_DesignatorComponent))

			pOutResult.m_fFOV = m_Optics.GetFovZoomed();

	}

}



//! One control of the designator, shown while it is inspected

class ISA_FC_DesignatorAction : ScriptedUserAction

{

	[Attribute("0", desc: "0 mode knob, 1 to 3 code wheels, 4 first or last return, 5 reticle light")]

	protected int m_iControl;



	protected ISA_FC_DesignatorComponent m_Designator;



	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)

	{

		m_Designator = ISA_FC_DesignatorComponent.Cast(pOwnerEntity.FindComponent(ISA_FC_DesignatorComponent));

	}



	override bool CanBeShownScript(IEntity user)

	{

		ChimeraCharacter character = ChimeraCharacter.Cast(user);

		if (!m_Designator || !character)

			return false;

		CharacterControllerComponent controller = character.GetCharacterController();

		return controller && controller.GetInspectEntity() == GetOwner();

	}



	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)

	{

		if (!m_Designator)

			return;

		if (m_iControl == 0)

		{

			int next = m_Designator.m_iMode + 1;
			if (next >= 3)
				next = 0;
			m_Designator.m_iMode = next;

		}

		else if (m_iControl <= 3)

			m_Designator.m_iCode = ISA_FC_Laser.Turned(m_Designator.m_iCode, m_iControl);

		else if (m_iControl == 4)

			m_Designator.m_bLast = !m_Designator.m_bLast;

		else
		{
			m_Designator.m_iLight = m_Designator.m_iLight + 1;
			if (m_Designator.m_iLight >= 4)
				m_Designator.m_iLight = 0;
		}

		m_Designator.Pose(false);

	}



	override bool GetActionNameScript(out string outName)

	{

		if (!m_Designator)

			return false;

		if (m_iControl == 0)

		{

			array<string> modes = { "OFF", "RANGE", "MARK" };

			outName = "MODE: " + modes[m_Designator.m_iMode];

		}

		else if (m_iControl <= 3)

			outName = string.Format("PRF CODE %1 (digit %2)", m_Designator.m_iCode, m_iControl + 1);

		else if (m_iControl == 4)

		{

			if (m_Designator.m_bLast)

				outName = "RETURN: LAST";

			else

				outName = "RETURN: FIRST";

		}

		else

		{

			if (m_Designator.m_iLight == 0)

				outName = "RETICLE LIGHT: OFF";

			else

				outName = "RETICLE LIGHT: " + m_Designator.m_iLight.ToString();

		}

		return true;

	}



	// the settings are of the device in this player's hands, and only their own machine lases with it

	override bool HasLocalEffectOnlyScript()

	{

		return true;

	}



	override bool CanBroadcastScript()

	{

		return false;

	}

}



//! The eyepiece: an open cross 0.2 mil thick, and five red figures with the range

class ISA_FC_DesignatorView

{

	protected static const int DARK = 0xFF0C0C0C;

	protected static const int FIGURES = 0xFFFF3A24;



	protected Widget m_wRoot;

	protected CanvasWidget m_wCanvas;

	protected TextWidget m_wRange;

	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};

	protected float m_fX;          // middle of the screen [pixels]

	protected float m_fY;

	protected float m_fMil;        // pixels to a milliradian

	protected int m_iColour;



	void ~ISA_FC_DesignatorView()

	{

		if (m_wRoot)

			m_wRoot.RemoveFromHierarchy();

	}



	void Hide()

	{

		if (m_wRoot)

			m_wRoot.SetVisible(false);

	}



	//! \param range [m], under 0 nothing came back

	void Draw(ISA_FC_DesignatorComponent designator, bool ranged, float range)

	{

		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();

		WorkspaceWidget workspace = GetGame().GetWorkspace();

		if (!camera || !workspace)

			return;

		if (!m_wRoot)

			Make(workspace);

		m_wRoot.SetVisible(true);



		float width = workspace.GetWidth();

		float height = workspace.GetHeight();

		m_fX = width * 0.5;

		m_fY = height * 0.5;

		m_fMil = height * 0.5 / Math.Tan(camera.GetVerticalFOV() * 0.5 * Math.DEG2RAD) * 0.001;

		// unlit the cross is black, lit it glows red, the brighter the farther the knob is turned

		m_iColour = DARK;

		if (designator.m_iLight == 1)

			m_iColour = 0xFF7A1C12;

		else if (designator.m_iLight == 2)

			m_iColour = 0xFFBC2A1A;

		else if (designator.m_iLight == 3)

			m_iColour = 0xFFFF3A24;



		m_aCommands.Clear();

		float thick = Math.Max(1.2, 0.2 * m_fMil);

		for (int side = -1; side <= 1; side += 2)

		{

			Line(side * 2, 0, side * 14, 0, thick);

			Line(0, side * 2, 0, side * 14, thick);

		}

		m_wCanvas.SetDrawCommands(m_aCommands);



		// the counter is dark until a pulse has been sent; five noughts when none came back

		m_wRange.SetVisible(ranged && designator.m_iMode != ISA_FC_EDesignator.OFF);

		int metres = 0;

		if (range >= 200)

			metres = Math.Round(range / 5) * 5;

		m_wRange.SetText(metres.ToString(5));

	}



	protected void Make(WorkspaceWidget workspace)

	{

		int flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;

		m_wRoot = workspace.CreateWidget(WidgetType.FrameWidgetTypeID, flags, Color.FromInt(0xFFFFFFFF), 100, null);

		FrameSlot.SetAnchorMin(m_wRoot, 0, 0);

		FrameSlot.SetAnchorMax(m_wRoot, 1, 1);

		FrameSlot.SetOffsets(m_wRoot, 0, 0, 0, 0);

		m_wCanvas = CanvasWidget.Cast(workspace.CreateWidget(WidgetType.CanvasWidgetTypeID, flags, Color.FromInt(0xFFFFFFFF), 0, m_wRoot));

		FrameSlot.SetAnchorMin(m_wCanvas, 0, 0);

		FrameSlot.SetAnchorMax(m_wCanvas, 1, 1);

		FrameSlot.SetOffsets(m_wCanvas, 0, 0, 0, 0);

		m_wRange = TextWidget.Cast(workspace.CreateWidget(WidgetType.TextWidgetTypeID, flags, Color.FromInt(FIGURES), 1, m_wRoot));

		FrameSlot.SetSizeToContent(m_wRange, true);

		FrameSlot.SetAlignment(m_wRange, 0.5, 0.5);

		FrameSlot.SetAnchorMin(m_wRange, 0.5, 0.74);

		FrameSlot.SetAnchorMax(m_wRange, 0.5, 0.74);

		FrameSlot.SetPos(m_wRange, 0, 0);

		m_wRange.SetExactFontSize(30);

	}



	//! A line of the reticle, in mil from the middle, y downward

	protected void Line(float x0, float y0, float x1, float y1, float wide)

	{

		LineDrawCommand line = new LineDrawCommand();

		line.m_iColor = m_iColour;

		line.m_fWidth = wide;

		line.m_Vertices = { m_fX + x0 * m_fMil, m_fY + y0 * m_fMil, m_fX + x1 * m_fMil, m_fY + y1 * m_fMil };

		m_aCommands.Insert(line);

	}



}

//! The head up display of the cockpit, after that of the F-16 in its navigation mode.
//!
//! It is an instrument of the aircraft, not an overlay of the screen: everything is placed by angles from the nose, as
//! on a collimated combining glass, and is projected into the view of the pilot. Looking aside, it stays where it is.
//! The horizon, the pitch ladder and the flight path marker lie on what they mark outside.
//!
//! HUD coordinates: degrees on a flat plane ahead, x to the right of the nose, y above it.
class ISA_FC_Hud
{
	protected static const ResourceName FONT = "{D3E75BCBECEB273E}UI/Fonts/NotoSans/NotoSans-Enhanced-Regular-JP-KOR-SC-LAT.fnt";
	protected static const int COLOUR = 0xFF40FF60;
	protected static const float FEET = 3.28084;
	protected static const float KNOTS = 1.94384;
	protected static const float FAR = 1000;             // [m] where the symbols are projected from

	// the glass
	protected static const float GLASS_HALF = 10.5;
	protected static const float GLASS_TOP = 2;
	protected static const float GLASS_BOTTOM = -17;
	protected static const float FIXED_HALF = 9.2;       // the room the tapes and figures take
	protected static const float FIXED_TOP = -2.9;
	protected static const float FIXED_BOTTOM = -13.6;

	// places of the instruments, as on the F-16's glass
	static int s_iGunSight;                              // air to air gun: 0 EEGS, 1 SNAP (SMS OSB 3 changes it)
	// in degrees from the boresight cross, as measured on a picture of the F-16's HUD in NAV
	protected static const float TAPE_X = 6.0;           // speed left, altitude right: inner end of the scale's ticks
	protected static const float TAPE_Y = -6.3;
	protected static const float TAPE_HALF = 2.25;
	protected static const float HEADING_Y = -9.2;       // foot of the heading scale's ticks; its window below
	protected static const float ROLL_Y = -9.0;          // centre of the arc of the roll scale
	protected static const float ROLL_RADIUS = 4.0;
	protected static const float RIGHT_X = 4.5;          // left edge of the block of numbers at the right
	protected static const float LETTERS = 0.6;          // [deg] high
	// its rows
	protected static const float ROW_RADAR = -9.4;
	protected static const float ROW_ALOW = -10.1;
	protected static const float ROW_RANGE = -10.75;
	protected static const float ROW_TIME = -11.4;
	protected static const float ROW_POINT = -12.1;
	protected static const float ROW_MORE = -12.8;

	protected ref ISA_FC_HudData m_Data;
	protected ref ISA_FC_CombatData m_Combat;
	protected WorkspaceWidget m_Workspace;
	protected Widget m_wRoot;
	protected Widget m_wCanvas;
	protected ref array<TextWidget> m_aTexts = {};
	protected int m_iTexts;
	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};

	// of the frame being drawn
	protected BaseWorld m_World;
	protected vector m_vEye;
	protected vector m_vOrigin;      // centre of gravity of the aircraft
	protected vector m_vRight;
	protected vector m_vUp;
	protected vector m_vForward;
	protected float m_fPixels;       // per degree, in reference resolution
	// clip window of the lines [HUD degrees]
	protected float m_fLeft;
	protected float m_fRight;
	protected float m_fTop;
	protected float m_fBottom;

	protected ISA_FC_Avionics m_Avionics;
	protected bool m_bLanding;
	protected ref ISA_FC_DisplayText m_Stroke;
	protected float m_fReference = 1;
	protected float m_fOutline;
	protected int m_iBacking;

	void UseStrokeDisplay()
	{
		m_Stroke = new ISA_FC_DisplayText();
	}
	protected int m_iColour = COLOUR;
	protected bool m_bCombiner;      // seen through the cockpit's glass
	static bool s_bHelmet = true;                    // the helmet's sight on: the HMCS knob, and Insert with the panels
	static float s_fHelmetBright = 1;                // the HMCS knob's brightness, 1/3 to 1
	protected static const float HMCS_BLANK = 12;   // [deg] off the nose the helmet's symbols show: over the HUD they blank
	protected float m_fFit = 1;      // the fixed layout in the cockpit: made smaller
	protected float m_fRaise;        // [HUD deg] and moved up, to stay on the glass
	protected bool m_bFit;           // drawing the fixed layout
	protected vector m_vScreenRight; // seen from outside: the screen's own across and up, about the nose
	protected vector m_vScreenUp;
	protected bool m_bRanged;        // a weapon has put its own range in the block at the right
	// the combining glass as it is seen this frame, in HUD degrees; wide open without a cockpit
	protected float m_fSize = 1;
	protected float m_fCockpitSize = 1;
	protected float m_fSeenLeft = -1000;
	protected float m_fSeenRight = 1000;
	protected float m_fSeenBottom = -1000;
	protected float m_fSeenTop = 1000;

	//------------------------------------------------------------------------------------------------
	void ISA_FC_Hud(ISA_FC_HudData data, ISA_FC_CombatData combat, Widget parent)
	{
		m_Data = data;
		m_Combat = combat;
		m_Workspace = GetGame().GetWorkspace();
		int flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wRoot = m_Workspace.CreateWidget(WidgetType.FrameWidgetTypeID, flags, Color.FromInt(0xFFFFFFFF), 0, parent);
		Fill(m_wRoot);
		m_wCanvas = m_Workspace.CreateWidget(WidgetType.CanvasWidgetTypeID, flags, Color.FromInt(0xFFFFFFFF), 0, m_wRoot);
		Fill(m_wCanvas);
		m_wRoot.SetVisible(false);
	}

	protected void Fill(Widget widget)
	{
		FrameSlot.SetAnchorMin(widget, 0, 0);
		FrameSlot.SetAnchorMax(widget, 1, 1);
		FrameSlot.SetOffsets(widget, 0, 0, 0, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! In a cockpit only what falls within the glass is seen, as through a collimator.
	//! \param cockpit null outside \param eye of the view, in the aircraft's own frame
	void SetCombiner(ISA_FC_CockpitData cockpit, vector eye)
	{
		m_bCombiner = false;
		m_fCockpitSize = 1;
		m_fSeenLeft = -1000;
		m_fSeenRight = 1000;
		m_fSeenBottom = -1000;
		m_fSeenTop = 1000;
		m_fFit = 1;
		m_fRaise = 0;
		if (!cockpit || cockpit.m_fHudZ - eye[2] < 0.1)
			return;
		m_bCombiner = true;
		m_fCockpitSize = cockpit.m_fHudScale;
		// the glass leans back: its edges are each seen at their own distance, from wherever the eye happens to be
		float bottomZ = cockpit.m_fHudZ;
		float topZ = cockpit.m_fHudZ;
		if (cockpit.m_fHudBottomZ > 0)
			bottomZ = cockpit.m_fHudBottomZ;
		if (cockpit.m_fHudTopZ > 0)
			topZ = cockpit.m_fHudTopZ;
		float ahead = (bottomZ + topZ) * 0.5 - eye[2];
		float degrees = Math.RAD2DEG / (m_Data.m_fScale * m_fCockpitSize);
		m_fSeenLeft = Math.Atan2(-cockpit.m_fHudHalf - eye[0], ahead) * degrees;
		m_fSeenRight = Math.Atan2(cockpit.m_fHudHalf - eye[0], ahead) * degrees;
		m_fSeenBottom = Math.Atan2(cockpit.m_fHudBottom - eye[1], Math.Max(0.1, bottomZ - eye[2])) * degrees;
		m_fSeenTop = Math.Atan2(cockpit.m_fHudTop - eye[1], Math.Max(0.1, topZ - eye[2])) * degrees;

		// the glass shows less than the whole screen does: all of the tapes and figures must still be on it. They keep
		// their places about the boresight, as on the F-16, and are moved only as far as needed to stay on the glass
		float high = FIXED_TOP - FIXED_BOTTOM;
		m_fFit = Math.Clamp(Math.Min((m_fSeenTop - m_fSeenBottom - 0.8) / high, (Math.Min(m_fSeenRight, -m_fSeenLeft) - 0.3) / FIXED_HALF), 0.35, 1);
		if (m_Stroke)
		{
			// Centre the speed and altitude tapes, keeping both ends of the fixed layout on the glass.
			float lowest = m_fSeenBottom + 0.4 - FIXED_BOTTOM * m_fFit;
			float highest = m_fSeenTop - 0.4 - FIXED_TOP * m_fFit;
			m_fRaise = Math.Max(lowest, Math.Min(highest, -TAPE_Y * m_fFit));
			return;
		}
		m_fRaise = Math.Max(0, m_fSeenBottom + 0.4 - FIXED_BOTTOM * m_fFit);
		m_fRaise = Math.Min(m_fRaise, Math.Max(0, m_fSeenTop - 0.4 - FIXED_TOP * m_fFit));
	}

	//------------------------------------------------------------------------------------------------
	//! Around the fixed layout: what is conformal, laid on the outside world, is drawn without
	protected void Fit(bool on)
	{
		if (on == m_bFit)
			return;
		m_bFit = on;
		// what can be seen, in the layout's own measure
		if (on)
		{
			m_fSeenLeft = m_fSeenLeft / m_fFit;
			m_fSeenRight = m_fSeenRight / m_fFit;
			m_fSeenBottom = (m_fSeenBottom - m_fRaise) / m_fFit;
			m_fSeenTop = (m_fSeenTop - m_fRaise) / m_fFit;
		}
		else
		{
			m_fSeenLeft = m_fSeenLeft * m_fFit;
			m_fSeenRight = m_fSeenRight * m_fFit;
			m_fSeenBottom = m_fSeenBottom * m_fFit + m_fRaise;
			m_fSeenTop = m_fSeenTop * m_fFit + m_fRaise;
		}
		Glass();
	}

	//------------------------------------------------------------------------------------------------
	void Hide()
	{
		if (m_wRoot)
			m_wRoot.SetVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	//! Draws it for this frame. \param eye of the pilot's view
	void Draw(ISA_FC_State state, BaseWorld world, vector eye, float ground, float sea, vector origin,
		ISA_FC_FireControl weapons, ISA_FC_Loadout loadout, ISA_FC_Avionics avionics, bool gearDown)
	{
		m_bLanding = gearDown;
		if (!m_wRoot || !avionics)
			return;
		// without power, or turned right down, there is no picture, on the glass or outside
		if (!avionics.m_bHudPower || avionics.m_fSymbology < 0.05 || (m_Stroke && avionics.m_fBright <= 0))
		{
			Hide();
			return;
		}
		m_Avionics = avionics;
		int strength = 255;
		if (m_bCombiner)
			strength = 50 + 205 * Math.Clamp(avionics.m_fBright, 0, 1);
		m_iColour = ARGB(strength, 0x40, 0xFF, 0x60);
		if (m_Stroke)
		{
			m_Stroke.Begin();
			m_fReference = m_Workspace.DPIUnscale(m_Workspace.GetHeight()) / 1080.0;
			strength = Math.Round(255 * Math.Clamp(avionics.m_fBright, 0, 1));
			m_iColour = ARGB(strength, 0x58, 0xFF, 0x6C);
			m_fOutline = m_Workspace.DPIScale(0.9 * m_fReference);
			m_iBacking = ARGB(Math.Round(strength * 0.33), 0, 0, 0);
		}
		m_World = world;
		m_vEye = eye;
		m_vRight = state.m_vRight;
		m_vUp = state.m_vUp;
		m_vForward = state.m_vForward;
		m_vOrigin = state.m_vPosition;
		m_bRanged = false;
		LevelWithScreen();

		// how large a degree is seen, for the lettering: zoomed in it grows with the rest
		m_fSize = m_Data.m_fScale * m_fCockpitSize;
		// the helmet's sight, once the head turns off the HUD: over the HUD it blanks
		bool helmet = s_bHelmet && m_bCombiner && ISA_FC_PilotController.s_bLook
			&& vector.Dot(ISA_FC_PilotController.s_vLookAhead, vector.Forward) < Math.Cos(HMCS_BLANK * Math.DEG2RAD);
		float x0, y0, x1, y1;
		bool glass = ToScreen(0, 0, x0, y0) && ToScreen(0, -5, x1, y1);
		if (!glass && !helmet)
		{
			Hide();
			return;
		}
		if (glass)
			m_fPixels = Math.Sqrt((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0)) / (5 * m_fSize);

		m_wRoot.SetVisible(true);
		m_aCommands.Clear();
		m_iTexts = 0;

		// the standby reticle puts everything else away
		if (glass && avionics.m_iReticle != 2)
			Symbology(state, ground, sea, origin, weapons, loadout);
		if (glass && avionics.m_iReticle > 0)
			Reticle();
		if (helmet)
			Helmet(state, sea, weapons, loadout);

		for (int i = m_iTexts; i < m_aTexts.Count(); i++)
			m_aTexts[i].SetVisible(false);
		CanvasWidget.Cast(m_wCanvas).SetDrawCommands(m_aCommands);
	}

	protected void Symbology(ISA_FC_State state, float ground, float sea, vector origin, ISA_FC_FireControl weapons,
		ISA_FC_Loadout loadout)
	{
		// in the dogfight the ladder and the roll scale are put away
		bool dogfight = weapons && (weapons.Master() == ISA_FC_EMaster.DGFT || weapons.Master() == ISA_FC_EMaster.AA && weapons.m_bAaGun);
		float radar = (origin[1] - ground) * FEET;
		float altitude = ISA_FC_Math.IndicatedAltitude((origin[1] - sea) * FEET, m_Avionics.m_iBaro);
		Glass();
		GunCross();
		// the ladder, the heading and the bank come from the inertial set
		if ((m_bLanding || (!dogfight && m_Avionics.m_iFpm == 2)) && m_Avionics.m_bAttitude)
			Ladder(state);
		Glass();
		// without the inertial set there is no flight path to show
		if ((m_bLanding || m_Avionics.m_iFpm > 0) && m_Avionics.m_bNav)
			FlightPath(state);
		if (m_Avionics.Landing())
			Needles(state);

		// the speed: with the wheels down or in the dogfight always the calibrated one
		int velocity = m_Avionics.m_iVelocity;
		if (dogfight || m_bLanding)
			velocity = 2;
		Fit(true);
		SpeedTape(state, velocity);

		// RDR, or AUTO close to the ground, gives the height above it
		bool above = m_Avionics.m_bRadarAlt && (m_Avionics.m_iAltitude == 2 || m_Avionics.m_iAltitude == 0 && radar < 1500);
		if (above)
			AltitudeTape(radar, "R");
		else
			AltitudeTape(altitude, "");
		if (m_Avionics.m_iScales == 2)
			Climb(state);

		float heading = ISA_FC_Math.Heading(m_vForward);
		vector motion = state.m_vVelocity;
		motion[1] = 0;
		if (velocity == 0 && motion.LengthSq() > 25)
			heading = ISA_FC_Math.Heading(motion);
		if (m_Avionics.m_bAttitude)
			HeadingTape(heading, velocity == 0, HEADING_Y);
		if ((m_bLanding || !dogfight) && m_Avionics.m_iRepeat == 0 && m_Avionics.m_bAttitude)
			RollScale(Math.Atan2(-m_vRight[1], m_vUp[1]) * Math.RAD2DEG);

		Fit(false);
		if (weapons)
			Weapons(state, weapons, loadout);
		Glass();
		Fit(true);
		string mode = "NAV";
		if (weapons)
			mode = ModeText(weapons, loadout);
		if (weapons && weapons.m_bJettisonPage)
			mode = "JETT";
		mode = ModeWindow(state, mode, weapons);
		Readouts(state, radar, mode, weapons);
		if (m_Avionics.m_iRepeat > 0)
			RepeatLines(state, sea);
		WarningWords(state, ground);
		AlignWord();
		Fit(false);
	}

	//! The camera's up and across, square to the nose
	protected void LevelWithScreen()
	{
		m_vScreenRight = m_vRight;
		m_vScreenUp = m_vUp;
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		if (!camera)
			return;
		vector view[4];
		camera.GetWorldTransform(view);
		vector up = view[1] - m_vForward * vector.Dot(view[1], m_vForward);
		if (up.LengthSq() < 0.01)
			return;
		up.Normalize();
		m_vScreenUp = up;
		m_vScreenRight = Vector(up[1] * m_vForward[2] - up[2] * m_vForward[1], up[2] * m_vForward[0] - up[0] * m_vForward[2],
			up[0] * m_vForward[1] - up[1] * m_vForward[0]);
	}

	//------------------------------------------------------------------------------------------------
	//! HUD degrees to the screen. False behind the eye
	protected bool ToScreen(float x, float y, out float screenX, out float screenY)
	{
		if (m_bFit)
		{
			x = x * m_fFit;
			y = m_fRaise + y * m_fFit;
		}
		float across = Math.Tan(x * m_fSize * Math.DEG2RAD);
		float above = Math.Tan(y * m_fSize * Math.DEG2RAD);
		vector way = m_vForward + m_vRight * across + m_vUp * above;
		// outside the cockpit the tapes and figures do not turn with the bank
		if (m_bFit && !m_bCombiner)
			way = m_vForward + m_vScreenRight * across + m_vScreenUp * above;
		way.Normalize();
		vector shown = m_Workspace.ProjWorldToScreen(m_vEye + way * FAR, m_World);
		screenX = shown[0];
		screenY = shown[1];
		return shown[2] > 0;
	}

	//! A direction of the world in HUD degrees. False when far off the nose
	protected bool OnGlass(vector way, out float x, out float y)
	{
		float ahead = vector.Dot(way, m_vForward);
		if (ahead < 0.3)
			return false;
		x = Math.Atan2(vector.Dot(way, m_vRight), ahead) * Math.RAD2DEG / m_fSize;
		y = Math.Atan2(vector.Dot(way, m_vUp), ahead) * Math.RAD2DEG / m_fSize;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Window(float left, float right, float bottom, float top)
	{
		m_fLeft = Math.Max(left, m_fSeenLeft);
		m_fRight = Math.Min(right, m_fSeenRight);
		m_fBottom = Math.Max(bottom, m_fSeenBottom);
		m_fTop = Math.Min(top, m_fSeenTop);
	}

	//! In the cockpit the whole of the glass is used; outside the screen has room for the F-16's own field
	protected void Glass()
	{
		if (m_bCombiner)
			Window(m_fSeenLeft, m_fSeenRight, m_fSeenBottom, m_fSeenTop);
		else
			Window(-GLASS_HALF, GLASS_HALF, GLASS_BOTTOM, GLASS_TOP);
	}

	protected float GlassHalf()
	{
		if (m_bCombiner)
			return Math.Min(-m_fSeenLeft, m_fSeenRight);
		return GLASS_HALF;
	}

	protected float GlassTop()
	{
		if (m_bCombiner)
			return m_fSeenTop;
		return GLASS_TOP;
	}

	protected float GlassBottom()
	{
		if (m_bCombiner)
			return m_fSeenBottom;
		return GLASS_BOTTOM;
	}

	//------------------------------------------------------------------------------------------------
	//! A line in HUD degrees, cut at the clip window
	protected void Line(float x0, float y0, float x1, float y1)
	{
		float from = 0;
		float to = 1;
		float dx = x1 - x0;
		float dy = y1 - y0;
		if (!Cut(-dx, x0 - m_fLeft, from, to) || !Cut(dx, m_fRight - x0, from, to)
			|| !Cut(-dy, y0 - m_fBottom, from, to) || !Cut(dy, m_fTop - y0, from, to))
			return;

		float ax, ay, bx, by;
		if (!ToScreen(x0 + dx * from, y0 + dy * from, ax, ay) || !ToScreen(x0 + dx * to, y0 + dy * to, bx, by))
			return;

		LineDrawCommand line = new LineDrawCommand();
		line.m_iColor = m_iColour;
		if (m_Stroke)
		{
			line.m_fWidth = m_Workspace.DPIScale(Math.Clamp(m_fPixels * 0.06, 0.9 * m_fReference, 2.2 * m_fReference));
			line.m_fOutlineWidth = m_fOutline;
			line.m_iOutlineColor = m_iBacking;
		}
		else
			line.m_fWidth = m_Workspace.DPIScale(Math.Clamp(m_fPixels * 0.085, 1.2, 3));
		line.m_Vertices = {m_Workspace.DPIScale(ax), m_Workspace.DPIScale(ay), m_Workspace.DPIScale(bx), m_Workspace.DPIScale(by)};
		m_aCommands.Insert(line);
	}

	//! One edge of the window, after Liang and Barsky
	protected bool Cut(float p, float q, inout float from, inout float to)
	{
		if (Math.AbsFloat(p) < 0.00001)
			return q >= 0;
		float t = q / p;
		if (p < 0)
			from = Math.Max(from, t);
		else
			to = Math.Min(to, t);
		return from <= to;
	}

	protected void Box(float x, float y, float halfWidth, float halfHeight)
	{
		Line(x - halfWidth, y - halfHeight, x + halfWidth, y - halfHeight);
		Line(x + halfWidth, y - halfHeight, x + halfWidth, y + halfHeight);
		Line(x + halfWidth, y + halfHeight, x - halfWidth, y + halfHeight);
		Line(x - halfWidth, y + halfHeight, x - halfWidth, y - halfHeight);
	}

	//------------------------------------------------------------------------------------------------
	//! \param side 0 the text begins at the point, 0.5 it is centred on it, 1 it ends there
	protected void Label(float x, float y, string text, float side = 0.5)
	{
		if (x < m_fLeft || x > m_fRight || y < m_fBottom || y > m_fTop)
			return;
		// the whole of the text must be on the glass, not only where it is placed
		if (m_bCombiner)
		{
			float high = LETTERS * m_fCockpitSize;
			float wide = 0.62 * high * text.Length();
			if (x - side * wide < m_fSeenLeft || x + (1 - side) * wide > m_fSeenRight
				|| y - high * 0.5 < m_fSeenBottom || y + high * 0.5 > m_fSeenTop)
				return;
		}
		float sx, sy;
		if (!ToScreen(x, y, sx, sy))
			return;
		float letters = m_fPixels * m_fCockpitSize * LETTERS;
		if (m_bFit)
			letters *= m_fFit;
		if (m_Stroke)
		{
			letters = Math.Clamp(letters, 4 * m_fReference, 44 * m_fReference);
			if (m_Stroke.Draw(m_aCommands, m_Workspace.DPIScale(sx), m_Workspace.DPIScale(sy), text, side,
				m_Workspace.DPIScale(letters), m_iColour, m_fOutline, m_iBacking))
				return;
		}
		TextAt(sx, sy, text, side, Math.Round(Math.Clamp(letters, 10, 44)));
	}

	//! Text at a place on the screen, in its reference pixels
	protected void TextAt(float sx, float sy, string text, float side, int size)
	{
		if (m_iTexts >= m_aTexts.Count())
		{
			int flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
			TextWidget made = TextWidget.Cast(m_Workspace.CreateWidget(WidgetType.TextWidgetTypeID, flags, Color.FromInt(COLOUR), 1, m_wRoot));
			FrameSlot.SetAnchorMin(made, 0, 0);
			FrameSlot.SetAnchorMax(made, 0, 0);
			FrameSlot.SetSizeToContent(made, true);
			made.SetFont(FONT);
			m_aTexts.Insert(made);
		}
		TextWidget widget = m_aTexts[m_iTexts];
		m_iTexts++;
		widget.SetVisible(true);
		widget.SetColorInt(m_iColour);
		widget.SetExactFontSize(size);
		widget.SetText(text);
		FrameSlot.SetAlignment(widget, side, 0.5);
		FrameSlot.SetPos(widget, sx, sy);
	}

	//------------------------------------------------------------------------------------------------
	//! A line on the screen, in its reference pixels
	protected void LineAt(float ax, float ay, float bx, float by, float width)
	{
		LineDrawCommand line = new LineDrawCommand();
		line.m_iColor = m_iColour;
		line.m_fWidth = m_Workspace.DPIScale(width);
		line.m_Vertices = {m_Workspace.DPIScale(ax), m_Workspace.DPIScale(ay), m_Workspace.DPIScale(bx), m_Workspace.DPIScale(by)};
		m_aCommands.Insert(line);
	}

	protected void RingAt(float cx, float cy, float radius, float width)
	{
		for (int i = 0; i < 24; i++)
		{
			float a = i * Math.PI2 / 24;
			float b = (i + 1) * Math.PI2 / 24;
			LineAt(cx + Math.Cos(a) * radius, cy + Math.Sin(a) * radius, cx + Math.Cos(b) * radius, cy + Math.Sin(b) * radius, width);
		}
	}

	protected void BoxAt(float cx, float cy, float halfWidth, float halfHeight, float width)
	{
		LineAt(cx - halfWidth, cy - halfHeight, cx + halfWidth, cy - halfHeight, width);
		LineAt(cx + halfWidth, cy - halfHeight, cx + halfWidth, cy + halfHeight, width);
		LineAt(cx + halfWidth, cy + halfHeight, cx - halfWidth, cy + halfHeight, width);
		LineAt(cx - halfWidth, cy + halfHeight, cx - halfWidth, cy - halfHeight, width);
	}

	//! The helmet mounted cueing system: fixed in the view, wherever the head turns. The aiming cross in the
	//! middle; the calibrated airspeed boxed on the left and the barometric altitude on the right, the Mach and G
	//! under the speed, the heading over the cross; the master arm and the weapon low on the left; the radar's
	//! target in a box, or a line from the cross toward it with how far off it is
	protected void Helmet(ISA_FC_State state, float sea, ISA_FC_FireControl weapons, ISA_FC_Loadout loadout)
	{
		float wide = m_Workspace.DPIUnscale(m_Workspace.GetWidth());
		float high = m_Workspace.DPIUnscale(m_Workspace.GetHeight());
		float cx = wide * 0.5;
		float cy = high * 0.5;
		float u = high * 0.01;
		float pen = Math.Clamp(u * 0.18, 1.2, 2.5);
		int letters = Math.Round(Math.Clamp(u * 2.1, 11, 30));
		m_iColour = ARGB(Math.Round(220 * Math.Clamp(s_fHelmetBright, 0.35, 1)), 0x40, 0xFF, 0x60);

		// the aiming cross
		RingAt(cx, cy, 2.2 * u, pen);
		LineAt(cx - 4.5 * u, cy, cx - 2.2 * u, cy, pen);
		LineAt(cx + 2.2 * u, cy, cx + 4.5 * u, cy, pen);
		LineAt(cx, cy - 4.5 * u, cx, cy - 2.2 * u, pen);
		LineAt(cx, cy + 2.2 * u, cx, cy + 4.5 * u, pen);

		int knots = Math.Round(state.m_fIndicated * KNOTS);
		int feet = Math.Round((state.m_vPosition[1] - sea) * FEET / 10) * 10;
		float ax = cx - 20 * u;
		float bx = cx + 20 * u;
		float ty = cy - 12 * u;
		BoxAt(ax, ty, 4.2 * u, 1.6 * u, pen);
		TextAt(ax, ty, knots.ToString(), 0.5, letters);
		BoxAt(bx, ty, 5 * u, 1.6 * u, pen);
		TextAt(bx, ty, feet.ToString(), 0.5, letters);
		float mach = state.m_fMach;
		TextAt(ax, ty + 3.6 * u, "M " + mach.ToString(-1, 2), 0.5, letters);
		TextAt(ax, ty + 6.4 * u, "G " + state.m_fLoad.ToString(-1, 1), 0.5, letters);
		int heading = Math.Round(ISA_FC_Math.Heading(m_vForward));
		heading = heading % 360;
		if (heading == 0)
			heading = 360;
		TextAt(cx, cy - 16 * u, heading.ToString(3), 0.5, letters);

		if (weapons)
		{
			string arm = "";
			if (weapons.m_bSimulate)
				arm = "SIM";
			else if (weapons.m_bArm)
				arm = "ARM";
			TextAt(ax, cy + 12 * u, arm, 0.5, letters);
			TextAt(ax, cy + 15 * u, ModeText(weapons, loadout), 0.5, letters);

			// the heat seeker's target: a circle on it
			if (weapons.m_Seeker != RplId.Invalid())
			{
				foreach (ISA_FC_Target held : ISA_FC_Contacts.s_aTargets)
				{
					if (held.m_Id != weapons.m_Seeker)
						continue;
					vector seen = m_Workspace.ProjWorldToScreen(held.At(ISA_FC_Sensor.Now()), m_World);
					if (seen[2] > 0)
						RingAt(seen[0], seen[1], 2.5 * u, pen);
				}
			}

			ISA_FC_Track bug = weapons.m_Radar.Bugged();
			if (bug)
			{
				vector at = bug.At(ISA_FC_Sensor.Now());
				vector shown = m_Workspace.ProjWorldToScreen(at, m_World);
				bool seen = shown[2] > 0 && shown[0] > 0 && shown[0] < wide && shown[1] > 0 && shown[1] < high;
				if (seen)
				{
					BoxAt(shown[0], shown[1], 2 * u, 2 * u, pen);
				}
				else
				{
					// the locator line: from the cross toward the target, the way to turn the head
					float dx = shown[0] - cx;
					float dy = shown[1] - cy;
					if (shown[2] <= 0)
					{
						dx = -dx;
						dy = -dy;
					}
					float length = Math.Max(0.001, Math.Sqrt(dx * dx + dy * dy));
					dx /= length;
					dy /= length;
					LineAt(cx + dx * 2.2 * u, cy + dy * 2.2 * u, cx + dx * 12 * u, cy + dy * 12 * u, pen);
					vector way = (at - m_vEye).Normalized();
					vector look = vector.Forward;
					CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
					if (camera)
					{
						vector view[4];
						camera.GetWorldTransform(view);
						look = view[2];
					}
					int off = Math.Round(Math.Acos(Math.Clamp(vector.Dot(way, look), -1, 1)) * Math.RAD2DEG);
					TextAt(cx + dx * 14.5 * u, cy + dy * 14.5 * u, off.ToString(), 0.5, letters);
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void GunCross()
	{
		Line(-0.7, 0, -0.2, 0);
		Line(0.2, 0, 0.7, 0);
		Line(0, -0.7, 0, -0.2);
		Line(0, 0.2, 0, 0.7);
	}

	//------------------------------------------------------------------------------------------------
	//! Horizon and a line every five degrees: whole above, broken below, the ticks toward the horizon
	protected void Ladder(ISA_FC_State state)
	{
		vector track = m_vForward;
		if (state.m_fSpeed > 20)
			track = state.m_vVelocity;
		vector level = Vector(track[0], 0, track[2]);
		if (level.LengthSq() < 0.0001)
			level = Vector(m_vUp[0], 0, m_vUp[2]);
		if (level.LengthSq() < 0.0001)
			return;
		level.Normalize();
		vector aside = Vector(level[2], 0, -level[0]);
		// caged: the bars stay on the boresight, whatever the wind does
		if (m_Avionics.m_bDrift)
		{
			level = Vector(m_vForward[0], 0, m_vForward[2]);
			level.Normalize();
			aside = Vector(level[2], 0, -level[0]);
		}

		if (m_bCombiner)
			Glass();
		else
			Window(-9.4, 9.4, -12.5, 1.6);
		if (m_bLanding)
		{
			float descent = -2.5 * Math.DEG2RAD;
			vector guide = level * Math.Cos(descent) + vector.Up * Math.Sin(descent);
			for (int dash = 0; dash < 3; dash++)
			{
				float offset = 1.1 + dash * 0.55;
				Rung(guide, aside, offset, offset + 0.4);
				Rung(guide, aside, -offset, -offset - 0.4);
			}
		}
		for (int pitch = -90; pitch <= 90; pitch += 5)
		{
			float angle = pitch * Math.DEG2RAD;
			vector middle = level * Math.Cos(angle) + vector.Up * Math.Sin(angle);
			// far from where the nose is, nothing of it can be on the glass
			if (vector.Dot(middle, m_vForward) < 0.8)
				continue;

			if (pitch == 0)
			{
				float savedLeft = m_fLeft;
				float savedRight = m_fRight;
				if (m_Stroke)
				{
					float limit = (TAPE_X - 0.95) * m_fFit;
					m_fLeft = Math.Max(savedLeft, -limit);
					m_fRight = Math.Min(savedRight, limit);
				}
				Rung(middle, aside, 1.4, 9.4);
				Rung(middle, aside, -1.4, -9.4);
				m_fLeft = savedLeft;
				m_fRight = savedRight;
				continue;
			}

			// the ticks point from the line toward the horizon
			float tick = -0.35;
			if (pitch < 0)
				tick = 0.35;
			vector hook = vector.Up * (Math.Tan(tick * m_fSize * Math.DEG2RAD));
			int shown = Math.AbsInt(pitch);
			for (int side = -1; side <= 1; side += 2)
			{
				if (pitch > 0)
				{
					Rung(middle, aside, side * 1.1, side * 2.6);
				}
				else
				{
					for (int dash = 0; dash < 3; dash++)
						Rung(middle, aside, side * (1.1 + dash * 0.55), side * (1.5 + dash * 0.55));
				}

				vector end = Aside(middle, aside, side * 1.1);
				float ax, ay, bx, by;
				if (OnGlass(end, ax, ay) && OnGlass(end + hook, bx, by))
					Line(ax, ay, bx, by);
				if (OnGlass(Aside(middle, aside, side * 2.45) + hook, ax, ay))
					Label(ax, ay, shown.ToString());
			}
		}
	}

	protected vector Aside(vector middle, vector aside, float degrees)
	{
		vector way = middle + aside * Math.Tan(degrees * m_fSize * Math.DEG2RAD);
		way.Normalize();
		return way;
	}

	protected void Rung(vector middle, vector aside, float from, float to)
	{
		float ax, ay, bx, by;
		if (OnGlass(Aside(middle, aside, from), ax, ay) && OnGlass(Aside(middle, aside, to), bx, by))
			Line(ax, ay, bx, by);
	}

	//------------------------------------------------------------------------------------------------
	//! The landing needles about the flight path: fly toward them. Dashed when not received
	protected void Needles(ISA_FC_State state)
	{
		float x = 0;
		float y = -4;
		if (state.m_fSpeed > 20 && m_Avionics.m_bNav)
		{
			float px, py;
			if (OnGlass(state.m_vVelocity.Normalized(), px, py))
			{
				x = Math.Clamp(px, -5, 5);
				y = Math.Clamp(py, -11, 1);
			}
		}
		float localizer, glide;
		bool glideValid;
		bool valid = ISA_FC_Nav.Beams(ISA_FC_Nav.Ils(m_Avionics.m_iIls), m_vOrigin, localizer, glide, glideValid);
		float across = -Math.Clamp(localizer / ISA_FC_Nav.LOCALIZER_FULL, -1, 1) * 2.5;
		float above = -Math.Clamp(glide / ISA_FC_Nav.GLIDE_FULL, -1, 1) * 2.5;
		for (int i = -3; i < 3; i++)
		{
			float from = i * 0.9;
			float to = from + 0.9;
			if (!valid)
				to = from + 0.45;
			Line(x + across, y + from, x + across, y + to);
			if (!glideValid)
				to = from + 0.45;
			else
				to = from + 0.9;
			Line(x + from, y + above, x + to, y + above);
		}
	}

	//! Where the aircraft is really going: the marker, the bank round it, the way to the steerpoint, and with the gear
	//! down the bracket of the approach angle of attack
	protected void FlightPath(ISA_FC_State state)
	{
		vector track = m_vForward;
		if (state.m_fSpeed > 20)
		{
			track = state.m_vVelocity;
			track.Normalize();
		}
		float x = 0;
		float y = 0;
		bool found = OnGlass(track, x, y);
		if (m_Avionics.m_bDrift)
			x = 0;
		float held = Math.Clamp(x, -5, 5);
		float low = Math.Clamp(y, -11, 1);
		bool off = !found || held != x || low != y;
		x = held;
		y = low;

		float radius = 0.28;
		Ring(x, y, radius, 12);
		Line(x - radius - 0.55, y, x - radius, y);
		Line(x + radius, y, x + radius + 0.55, y);
		Line(x, y + radius, x, y + radius + 0.35);
		// held at the edge of the glass, it is crossed out
		if (off)
		{
			Line(x - 0.45, y - 0.45, x + 0.45, y + 0.45);
			Line(x - 0.45, y + 0.45, x + 0.45, y - 0.45);
		}

		// the bank, round the marker
		if (m_Avionics.m_iScales == 2)
		{
			int marks[7] = {-45, -30, -15, 0, 15, 30, 45};
			for (int i = 0; i < 7; i++)
			{
				float a = marks[i] * Math.DEG2RAD;
				float inner = 1.15;
				if (marks[i] == 0 || marks[i] == 30 || marks[i] == -30)
					inner = 0.95;
				Line(x + Math.Sin(a) * inner, y + Math.Cos(a) * inner, x + Math.Sin(a) * 1.4, y + Math.Cos(a) * 1.4);
			}
			float bank = Math.Clamp(Math.Atan2(-m_vRight[1], m_vUp[1]), -0.8, 0.8);
			Line(x + Math.Sin(bank) * 0.7, y + Math.Cos(bank) * 0.7, x + Math.Sin(bank) * 0.95, y + Math.Cos(bank) * 0.95);
		}

		// the steerpoint: a diamond on it, and the cue that leads there
		vector way = m_Avionics.Point() - m_Avionics.Here(m_vOrigin);
		if (way.LengthSq() > 10000 && m_Avionics.Point() != vector.Zero && m_Avionics.m_bNav)
		{
			float px, py;
			if (OnGlass(way.Normalized(), px, py))
			{
				Line(px - 0.3, py, px, py + 0.3);
				Line(px, py + 0.3, px + 0.3, py);
				Line(px + 0.3, py, px, py - 0.3);
				Line(px, py - 0.3, px - 0.3, py);
			}
			float turn = ISA_FC_Math.Heading(way) - ISA_FC_Math.Heading(m_vForward);
			if (turn > 180)
				turn -= 360;
			if (turn < -180)
				turn += 360;
			Ring(x + Math.Clamp(turn * 0.1, -2.5, 2.5), y, 0.18, 8);
		}

		if (!m_bLanding || state.m_bOnGround)
			return;
		// the marker in the middle of the bracket: on speed. Two degrees to either end
		float centre = y + Math.Clamp(state.m_fAlpha * Math.RAD2DEG - m_Data.m_fApproachAoa, -6, 6);
		Line(x - 1.5, centre - 2, x - 1.5, centre + 2);
		Line(x - 1.5, centre - 2, x - 1.1, centre - 2);
		Line(x - 1.5, centre + 2, x - 1.1, centre + 2);
	}

	//------------------------------------------------------------------------------------------------
	//! Airspeed, numbers in tens. \param kind 2 calibrated, 1 true, 0 over the ground
	protected void SpeedTape(ISA_FC_State state, int kind)
	{
		float knots = state.m_fIndicated * KNOTS;
		string letter = "C";
		if (kind == 1)
		{
			knots = state.m_vVelocity.Length() * KNOTS;
			letter = "T";
		}
		else if (kind == 0)
		{
			vector motion = state.m_vVelocity;
			motion[1] = 0;
			knots = motion.Length() * KNOTS;
			letter = "G";
		}
		float scale = 0.0296;
		if (m_bLanding || m_Avionics.m_iScales > 0)
		{
			int first = Math.Ceil((knots - TAPE_HALF / scale) / 10);
			int last = Math.Floor((knots + TAPE_HALF / scale) / 10);
			for (int i = first; i <= last; i++)
			{
				if (i < 0)
					continue;
				float y = TAPE_Y + (i * 10 - knots) * scale;
				float length = 0.35;
				if (i % 5 == 0)
					length = 0.6;
				Line(-TAPE_X - length, y, -TAPE_X, y);
				if (i % 5 == 0 && Math.AbsFloat(y - TAPE_Y) > 0.6)
					Label(-TAPE_X - 0.65, y, i.ToString(), 1);
			}
			Label(-TAPE_X + 0.4, TAPE_Y + 0.6, letter);
		}

		// the window with its point at the scale, the figures in the middle of the scale's height
		float tip = -TAPE_X - 0.65;
		Line(tip, TAPE_Y, tip - 0.3, TAPE_Y + 0.37);
		Line(tip - 0.3, TAPE_Y + 0.37, tip - 1.9, TAPE_Y + 0.37);
		Line(tip - 1.9, TAPE_Y + 0.37, tip - 1.9, TAPE_Y - 0.37);
		Line(tip - 1.9, TAPE_Y - 0.37, tip - 0.3, TAPE_Y - 0.37);
		Line(tip - 0.3, TAPE_Y - 0.37, tip, TAPE_Y);
		int value = Math.Round(knots);
		Label(tip - 0.4, TAPE_Y, value.ToString(), 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Altitude, numbers as thousands and hundreds. \param letter beside the window when it is not the barometric one
	protected void AltitudeTape(float feet, string letter)
	{
		float scale = 0.00292;
		if (m_bLanding || m_Avionics.m_iScales > 0)
		{
			int first = Math.Ceil((feet - TAPE_HALF / scale) / 100);
			int last = Math.Floor((feet + TAPE_HALF / scale) / 100);
			for (int i = first; i <= last; i++)
			{
				float y = TAPE_Y + (i * 100 - feet) * scale;
				float length = 0.35;
				if (i % 5 == 0)
					length = 0.6;
				Line(TAPE_X, y, TAPE_X + length, y);
				if (i % 5 == 0 && i >= 0 && Math.AbsFloat(y - TAPE_Y) > 0.6)
				{
					int thousands = i / 10;
					int hundreds = i % 10;
					Label(TAPE_X + 0.75, y, string.Format("%1,%2", thousands, hundreds), 0);
				}
			}
		}

		float tip = TAPE_X + 0.65;
		Line(tip, TAPE_Y, tip + 0.3, TAPE_Y + 0.37);
		Line(tip + 0.3, TAPE_Y + 0.37, tip + 2.4, TAPE_Y + 0.37);
		Line(tip + 2.4, TAPE_Y + 0.37, tip + 2.4, TAPE_Y - 0.37);
		Line(tip + 2.4, TAPE_Y - 0.37, tip + 0.3, TAPE_Y - 0.37);
		Line(tip + 0.3, TAPE_Y - 0.37, tip, TAPE_Y);
		Label(tip + 2.25, TAPE_Y, Feet(feet), 1);
		if (letter != "")
			Label(TAPE_X - 0.4, TAPE_Y + 0.6, letter);
	}

	//! The caret of the climb beside the altitude: a degree of the glass for 1000 feet a minute
	protected void Climb(ISA_FC_State state)
	{
		float rate = Math.Clamp(state.m_vVelocity[1] * 196.85 / 1000, -2.2, 2.2);
		float x = TAPE_X - 0.55;
		float y = TAPE_Y + rate;
		Line(x, y + 0.22, x + 0.28, y);
		Line(x + 0.28, y, x, y - 0.22);
	}

	//! To the nearest ten, with the comma of the thousands
	protected string Feet(float feet)
	{
		int tens = Math.Round(feet / 10);
		int value = Math.AbsInt(tens) * 10;
		string sign = "";
		if (tens < 0)
			sign = "-";
		if (value < 1000)
			return sign + value.ToString();
		int thousands = value / 1000;
		int rest = value % 1000;
		return sign + thousands.ToString() + "," + rest.ToString(3);
	}

	//------------------------------------------------------------------------------------------------
	//! The heading near the bottom, numbers in tens, with a caret toward the steerpoint
	protected void HeadingTape(float heading, bool track, float scaleY)
	{
		float scale = 0.23;
		float half = 2.8;
		if (m_bLanding || m_Avionics.m_iScales > 0)
		{
			int first = Math.Ceil((heading - half / scale) / 5);
			int last = Math.Floor((heading + half / scale) / 5);
			for (int i = first; i <= last; i++)
			{
				float x = (i * 5 - heading) * scale;
				float length = 0.2;
				if (i % 2 == 0)
					length = 0.4;
				Line(x, scaleY, x, scaleY + length);
				if (i % 2 != 0 || Math.AbsFloat(x) < 1.2)
					continue;
				int tens = (i / 2 + 36) % 36;
				if (tens % 2 == 0)
					Label(x, scaleY - 0.55, tens.ToString(2));
			}
			Line(0, scaleY + 0.4, 0, scaleY + 1.1);

			vector way = m_Avionics.Point() - m_Avionics.Here(m_vOrigin);
			if (way.LengthSq() > 10000 && m_Avionics.Point() != vector.Zero && m_Avionics.m_bNav)
			{
				float off = ISA_FC_Math.Heading(way) - heading;
				if (off > 180)
					off -= 360;
				if (off < -180)
					off += 360;
				float cue = Math.Clamp(off * scale, -half, half);
				Line(cue - 0.2, scaleY + 0.9, cue, scaleY + 0.55);
				Line(cue, scaleY + 0.55, cue + 0.2, scaleY + 0.9);
			}
		}

		Box(0, scaleY - 0.7, 0.65, 0.36);
		int value = Math.Round(heading);
		value = value % 360;
		Label(0, scaleY - 0.7, value.ToString(3));
		// the ground track instead of the heading is marked
		if (track)
		{
			Line(-0.2, scaleY + 1.5, 0.2, scaleY + 1.5);
			Line(-0.2, scaleY + 1.5, 0, scaleY + 1.15);
			Line(0.2, scaleY + 1.5, 0, scaleY + 1.15);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The arc at the bottom with marks at 10, 20, 30 and 45 degrees of bank, the pointer outside it
	protected void RollScale(float bank)
	{
		int marks[9] = {-45, -30, -20, -10, 0, 10, 20, 30, 45};
		for (int i = 0; i < 9; i++)
		{
			float a = marks[i] * Math.DEG2RAD;
			float length = 0.22;
			if (marks[i] == 0 || marks[i] == 30 || marks[i] == -30 || marks[i] == 45 || marks[i] == -45)
				length = 0.45;
			Line((ROLL_RADIUS - length) * Math.Sin(a), ROLL_Y - (ROLL_RADIUS - length) * Math.Cos(a),
				ROLL_RADIUS * Math.Sin(a), ROLL_Y - ROLL_RADIUS * Math.Cos(a));
		}

		float b = Math.Clamp(bank, -45, 45) * Math.DEG2RAD;
		float tipX = (ROLL_RADIUS + 0.05) * Math.Sin(b);
		float tipY = ROLL_Y - (ROLL_RADIUS + 0.05) * Math.Cos(b);
		float baseX = (ROLL_RADIUS + 0.5) * Math.Sin(b);
		float baseY = ROLL_Y - (ROLL_RADIUS + 0.5) * Math.Cos(b);
		float wideX = 0.22 * Math.Cos(b);
		float wideY = 0.22 * Math.Sin(b);
		Line(tipX, tipY, baseX + wideX, baseY + wideY);
		Line(baseX + wideX, baseY + wideY, baseX - wideX, baseY - wideY);
		Line(baseX - wideX, baseY - wideY, tipX, tipY);
	}

	//------------------------------------------------------------------------------------------------
	//! The blocks of figures: G, master arm, Mach, largest G and mode at the left; radar altitude, low altitude
	//! setting, slant range, time to go and distance to the steerpoint at the right
	protected void Readouts(ISA_FC_State state, float radar, string mode, ISA_FC_FireControl weapons)
	{
		Label(-5.8, -3.4, Decimals(state.m_fLoad, 1));
		if (weapons && weapons.m_bSimulate)
			Label(-5.8, -9.1, "SIM", 0);
		else if (weapons && weapons.m_bArm)
			Label(-5.8, -9.1, "ARM", 0);
		Label(-6.0, -9.8, Decimals(state.m_fMach, 2), 0);
		Label(-6.9, -10.4, Decimals(m_Avionics.m_fMostG, 1), 0);
		Label(-7.0, -11.0, mode, 0);

		if (m_Avionics.m_bRadarAlt)
		{
			Label(RIGHT_X, ROW_RADAR, "R", 0);
			Box(RIGHT_X + 1.65, ROW_RADAR, 1.1, 0.35);
			Label(RIGHT_X + 2.6, ROW_RADAR, Feet(Math.Max(0, radar)), 1);
		}
		// the low altitude setting flashes below it
		bool below = !state.m_bOnGround && state.m_fGear < 0.5 && radar < m_Avionics.m_iCaraLow;
		if (!below || Math.Mod(ISA_FC_Sensor.Now(), 0.5) < 0.25)
			Label(RIGHT_X, ROW_ALOW, string.Format("AL %1", m_Avionics.m_iCaraLow), 0);

		if (m_Avionics.Point() == vector.Zero || !m_Avionics.m_bNav)
			return;
		vector way = m_Avionics.Point() - m_Avionics.Here(m_vOrigin);
		float slant = way.Length() / 1852;
		way[1] = 0;
		float miles = way.Length() / 1852;
		if (!m_bRanged)
		{
			Label(RIGHT_X, ROW_RANGE, "B " + Miles(slant), 0);
			vector motion = state.m_vVelocity;
			motion[1] = 0;
			float knots = motion.Length() * KNOTS;
			if (knots > 30)
			{
				int seconds = miles / knots * 3600;
				int minutes = Math.MinInt(seconds / 60, 999);
				int rest = seconds % 60;
				Label(RIGHT_X, ROW_TIME, minutes.ToString(2) + ":" + rest.ToString(2), 0);
			}
		}
		int whole = Math.Round(miles);
		int point = m_Avionics.m_iPoint;
		Label(RIGHT_X, ROW_POINT, whole.ToString(3) + ">" + point.ToString(2), 0);
		// in a TACAN mode the station's distance and bearing on the left (FlightGear F-16, GPL-2.0)
		ISA_FC_Station station = m_Avionics.TunedTacan();
		if (station)
		{
			vector toStation = station.Beacon() - m_vOrigin;
			toStation[1] = 0;
			int bearing = (int)Math.Round(ISA_FC_Math.Heading(toStation)) % 360;
			Label(-7.0, -11.6, Miles(toStation.Length() / 1852) + " TCN" + bearing.ToString(3), 0);
		}
	}

	//! Nautical miles as 018.7
	protected string Miles(float miles)
	{
		int tenths = Math.Round(miles * 10);
		int whole = tenths / 10;
		int rest = tenths % 10;
		return whole.ToString(3) + "." + rest.ToString();
	}

	//! The data entry display or the fault list, repeated at the bottom of the glass
	protected void RepeatLines(ISA_FC_State state, float sea)
	{
		array<string> lines = {};
		if (m_Avionics.m_iRepeat == 2)
			m_Avionics.m_Ded.Lines(state, sea, lines);
		else
		{
			foreach (string fault : m_Avionics.m_aListed)
			{
				string words = fault;
				words.Replace("|", " ");
				lines.Insert(words);
			}
		}
		for (int i = 0; i < lines.Count() && i < 5; i++)
		{
			Label(-3.4, -11.0 - i * 0.65, lines[i], 0);
		}
	}

	//! The mode window, in the order of the FlightGear F-16 (GPL-2.0): parking brake, flaps and wheels, the master
	//! arm's mode, the landing mode, the inertial set
	protected string ModeWindow(ISA_FC_State state, string mode, ISA_FC_FireControl weapons)
	{
		if (m_Avionics.m_bParkingBrake)
			return "BRAKES";
		if (state.m_fFlaps > 0.05 || state.m_fGear > 0.5)
		{
			int degrees = Math.Round(state.m_fFlaps * 20);
			string words = string.Format("F %1", degrees);
			if (state.m_fGear > 0.5)
				words += " G";
			return words;
		}
		if (weapons && weapons.Master() != ISA_FC_EMaster.NAV)
			return mode;
		if (m_Avionics.Landing())
			return "ILS";
		if (m_Avionics.m_bInsReady && !m_Avionics.m_bNav)
			return "ALIGN";
		return mode;
	}

	//! [s] until the ground, falling as now; -1 if not falling
	protected float TimeToGround(ISA_FC_State state, float ground)
	{
		float sink = -state.m_vVelocity[1];
		if (sink < 1 || state.m_bOnGround)
			return -1;
		return Math.Max(0, state.m_vPosition[1] - ground) / sink;
	}

	//! What shouts in the middle of the glass until the warnings are reset. FLYUP when the ground is less than eight
	//! seconds away, steady, before the flashing ones (after the FlightGear F-16, GPL-2.0)
	protected void WarningWords(ISA_FC_State state, float ground)
	{
		float word = -4.5;
		float centre = 0;
		if (m_Stroke && m_bFit)
		{
			centre = -m_fRaise / m_fFit;
			float shown = m_fRaise + word * m_fFit;
			if (shown > -2.2 && shown < 2.6)
			{
				word = (2.6 - m_fRaise) / m_fFit;
				// At a high eye position the upper line can be beyond the glass.
				if (word + LETTERS * 0.5 > m_fTop)
					word = (-2.2 - m_fRaise) / m_fFit;
			}
		}
		float crash = TimeToGround(state, ground);
		if (crash >= 0 && crash < 8 && state.m_fGear < 0.5)
		{
			Label(0, word, "FLYUP");
			Line(-1.2, centre - 1.2, 1.2, centre + 1.2);
			Line(-1.2, centre + 1.2, 1.2, centre - 1.2);
			return;
		}
		if (Math.Mod(ISA_FC_Sensor.Now(), 0.5) > 0.3)
			return;
		bool grave = m_Avionics.m_bFlcsWarn || !state.m_bOnGround && state.m_eEngine != ISA_FC_EEngineState.RUNNING;
		if (grave)
			Label(0, word, "WARN");
		if (m_Avionics.m_bFuelWarn)
			Label(0, word - 0.9, "FUEL");
	}

	//! ALIGN while the inertial set aligns: steady once usable, flashing once fully accurate
	protected void AlignWord()
	{
		if (!m_Avionics.m_bInsReady)
			return;
		if (m_Avionics.m_bInsFull && Math.Mod(ISA_FC_Sensor.Now(), 0.8) > 0.45)
			return;
		Label(0, -3.6, "ALIGN");
	}

	//! The depressible reticle of manual bombing
	protected void Reticle()
	{
		Glass();
		float down = -m_Avionics.m_iDepression * 0.0573 / m_fSize;
		float radius = 1.4 / m_fSize;
		Ring(0, down, radius, 24);
		Ring(0, down, 0.1, 6);
		Line(-radius - 0.5, down, -radius, down);
		Line(radius, down, radius + 0.5, down);
		Line(0, down - radius - 0.5, 0, down - radius);
		Line(0, down + radius, 0, down + radius + 0.5);
		Label(-4.2, -12.2, m_Avionics.m_iDepression.ToString());
	}

	protected string Decimals(float value, int places)
	{
		return value.ToString(-1, places);
	}

	//------------------------------------------------------------------------------------------------
	// Weapons

	//! Master mode status: what is selected and how many of it
	protected string ModeText(ISA_FC_FireControl weapons, ISA_FC_Loadout loadout)
	{
		ISA_FC_EMaster master = weapons.Master();
		if (master == ISA_FC_EMaster.NAV)
			return "NAV";
		if (master == ISA_FC_EMaster.DGFT)
			return "DGFT";
		if (master == ISA_FC_EMaster.AG)
		{
			if (weapons.m_eDelivery == ISA_FC_EDelivery.STRF)
				return "STRF";
			if (weapons.Maverick())
			{
				array<string> seekers = {"PRE", "VIS", "BORE"};
				return seekers[weapons.m_Maverick.m_eMode];
			}
			if (weapons.Harm())
			{
				if (weapons.m_Harm.m_eMode == ISA_FC_EHarm.POS)
					return "POS";
				return "HAS";
			}
			if (weapons.m_eDelivery == ISA_FC_EDelivery.CCRP)
				return "CCRP";
			return "CCIP";
		}
		if (master == ISA_FC_EMaster.AA && weapons.m_bAaGun)
		{
			if (s_iGunSight == 1)
				return "SNAP";
			return "EEGS";
		}
		ISA_FC_WeaponData missile = weapons.MissileData();
		if (!missile)
			return "AAM";
		string kind = "MRM";
		if (missile.m_eKind == ISA_FC_EWeapon.IR_MISSILE)
		{
			kind = "SRM";
			if (missile.m_fSeekerGimbal > 60)
				kind = "HOB";
		}
		return string.Format("%1 %2", loadout.Count(m_Combat, missile.m_sId), kind);
	}

	//! A direction from the aircraft, held at the edge of the glass. \return false if it had to be held
	protected bool Place(vector way, out float x, out float y)
	{
		way.Normalize();
		if (!OnGlass(way, x, y))
		{
			// behind or far aside: only the way toward it
			float aside = vector.Dot(way, m_vRight);
			float above = vector.Dot(way, m_vUp);
			float length = Math.Max(0.001, Math.Sqrt(aside * aside + above * above));
			x = aside / length * 40;
			y = above / length * 40;
		}
		float heldX = Math.Clamp(x, -GlassHalf() + 1, GlassHalf() - 1);
		float heldY = Math.Clamp(y, GlassBottom() + 1, GlassTop() - 0.5);
		bool inside = heldX == x && heldY == y;
		x = heldX;
		y = heldY;
		return inside;
	}

	protected void Ring(float x, float y, float radius, int pieces)
	{
		for (int i = 0; i < pieces; i++)
		{
			float a = i * 2 * Math.PI / pieces;
			float b = (i + 1) * 2 * Math.PI / pieces;
			Line(x + radius * Math.Cos(a), y + radius * Math.Sin(a), x + radius * Math.Cos(b), y + radius * Math.Sin(b));
		}
	}

	protected void Weapons(ISA_FC_State state, ISA_FC_FireControl weapons, ISA_FC_Loadout loadout)
	{
		Glass();
		float now = ISA_FC_Sensor.Now();
		ISA_FC_EMaster master = weapons.Master();
		if (master != ISA_FC_EMaster.NAV && weapons.Gun())
		{
			int rounds = loadout.m_iRounds / 10;
			Label(-6.9, -12.9, string.Format("%1 GUN", rounds), 0);
		}

		// the radar's target: a box on it, or a line from the gun cross toward it
		ISA_FC_Track bug = weapons.m_Radar.Bugged();
		float x, y;
		if (bug)
		{
			vector way = bug.At(now) - state.m_vPosition;
			float range = way.Length();
			if (Place(way, x, y))
			{
				Box(x, y, 0.8, 0.8);
			}
			else
			{
				float length = Math.Max(0.001, Math.Sqrt(x * x + y * y));
				Line(x / length, y / length, x / length * 4, y / length * 4);
				int off = Math.Round(Math.Acos(Math.Clamp(vector.Dot(way.Normalized(), m_vForward), -1, 1)) * Math.RAD2DEG);
				Label(x / length * 5, y / length * 5, off.ToString());
			}
			vector sight = way.Normalized();
			int closing = Math.Round(vector.Dot(state.m_vVelocity - bug.m_vVelocity, sight) * KNOTS);
			m_bRanged = true;
			Label(RIGHT_X, ROW_RANGE, "F " + Distance(range), 0);
			Label(RIGHT_X, ROW_TIME, closing.ToString(), 0);
		}
		else if (!state.m_bOnGround && weapons.m_Radar.IsCombatMode())
		{
			// air combat modes: where they look
			if (weapons.m_Radar.m_eMode == ISA_FC_ERadar.ACM60)
				Line(0, -1, 0, GlassBottom());
			else if (weapons.m_Radar.m_eMode == ISA_FC_ERadar.BORE)
				Ring(0, -3, 1.5, 16);
		}

		if (weapons.Missiles())
			MissileSight(state, weapons, loadout, bug);
		Timers(weapons);
		if (weapons.Gun())
			GunSight(weapons, master);
		// the bombing solutions need the inertial set's velocity
		if (weapons.Bombs() && m_Avionics.m_bNav)
			BombSight(state, weapons);
		if (weapons.Maverick())
			MaverickSight(weapons);
		if (weapons.Harm())
			HarmSight(weapons);
		// L: laser armed. It flashes while it fires
		if (weapons.m_bLaserArm && (!weapons.m_bLasing || Math.Mod(ISA_FC_Sensor.Now(), 0.4) < 0.25))
			Label(-6.9, ROW_MORE, "L", 0);
	}

	//! Nautical miles from far, hundreds of feet close in
	protected string Distance(float metres)
	{
		if (metres > 1852)
		{
			float miles = metres / 1852;
			return "F " + miles.ToString(-1, 1);
		}
		int feet = Math.Round(metres * FEET / 100);
		return "F " + feet.ToString() + "00";
	}

	protected void MissileSight(ISA_FC_State state, ISA_FC_FireControl weapons, ISA_FC_Loadout loadout, ISA_FC_Track bug)
	{
		ISA_FC_WeaponData missile = weapons.MissileData();
		if (!missile || loadout.Count(m_Combat, missile.m_sId) == 0)
			return;
		float now = ISA_FC_Sensor.Now();
		float x = 0;
		float y = -3;
		if (missile.m_eKind == ISA_FC_EWeapon.IR_MISSILE)
		{
			// the diamond: on what the seeker tracks, else where it looks
			ISA_FC_Target locked = ISA_FC_Contacts.Find(weapons.m_Seeker);
			float size = 0.6;
			if (locked)
			{
				Place(locked.At(now) - state.m_vPosition, x, y);
				size = 1;
			}
			Line(x - size, y, x, y + size);
			Line(x, y + size, x + size, y);
			Line(x + size, y, x, y - size);
			Line(x, y - size, x - size, y);
		}
		else
		{
			// the allowable steering error circle
			Ring(0, -6, 4, 32);
		}

		if (!bug || weapons.m_fRangeMax <= 0)
			return;
		float range = vector.Distance(bug.At(now), state.m_vPosition);
		vector sight = (bug.At(now) - state.m_vPosition).Normalized();
		int closing = Math.Round(vector.Dot(state.m_vVelocity - bug.m_vVelocity, sight) * KNOTS);
		// the allowable steering error circle shrinks from the no escape range in to the least (FlightGear F-16)
		float loft = Loft(state, weapons, range, sight);
		if (missile.m_eKind != ISA_FC_EWeapon.IR_MISSILE)
			SteeringCircle(state, weapons, range, sight, loft);
		LaunchZone(weapons, range, closing, loft);
		bool launch = weapons.m_bArm && range < weapons.m_fRangeMax && range > weapons.m_fRangeMin;
		// in range: the circle is marked
		if (launch && (range < weapons.m_fRangeEscape || Math.Mod(now, 0.5) < 0.25))
			Label(0, -10.7, "SHOOT");
	}

	//! [deg] how far above the line of sight to fly for the most range, beyond the no escape range; 0 inside it
	protected float Loft(ISA_FC_State state, ISA_FC_FireControl weapons, float range, vector sight)
	{
		if (range <= weapons.m_fRangeEscape || weapons.m_fRangeMax <= weapons.m_fRangeEscape)
			return 0;
		float share = Math.Clamp((range - weapons.m_fRangeEscape) / (weapons.m_fRangeMax - weapons.m_fRangeEscape), 0, 1.5);
		// up to some thirty degrees, less the higher the aircraft already flies
		float high = Math.Clamp(state.m_vPosition[1] / 12000, 0, 1);
		return share * 25 * (1 - high * 0.5);
	}

	//! The circle and the steering dot, after the FlightGear F-16 (GPL-2.0): the dot is the ideal launch direction,
	//! the line of sight raised by the loft angle; the circle is full size beyond the no escape range
	protected void SteeringCircle(ISA_FC_State state, ISA_FC_FireControl weapons, float range, vector sight, float loft)
	{
		float size = 1;
		if (weapons.m_fRangeEscape > weapons.m_fRangeMin && range < weapons.m_fRangeEscape)
			size = Math.Clamp((range - weapons.m_fRangeMin) / (weapons.m_fRangeEscape - weapons.m_fRangeMin), 0.25, 1);
		float radius = 4 * size;
		float cx = 0;
		float cy = -6 + 4 - radius;
		Ring(cx, cy, radius, 32);
		// the dot
		vector raised = sight + vector.Up * Math.Tan(loft * Math.DEG2RAD);
		raised.Normalize();
		float x, y;
		if (!OnGlass(raised, x, y))
			return;
		// as much off the nose, scaled into the circle
		float dx = x / 6 * radius;
		float dy = y / 6 * radius;
		float length = Math.Sqrt(dx * dx + dy * dy);
		if (length > radius)
		{
			dx *= radius / length;
			dy *= radius / length;
		}
		Ring(cx + dx, cy + dy, 0.25, 8);
		Ring(cx + dx, cy + dy, 0.1, 6);
	}

	//! The dynamic launch zone at the right, drawn as FlightGear's: a tick at nought, a line up to the least range,
	//! the no escape box from there to the escape range, the line on to the most range with its tick, and the top of
	//! the scale as a small arrow. The caret is the target's range with the closure beside it. Above the scale the
	//! radar's range when the target is far beyond it, else the loft angle
	protected void LaunchZone(ISA_FC_FireControl weapons, float range, int closing, float loft)
	{
		float top = TAPE_Y + 3;
		float bottom = TAPE_Y - 3;
		float scale = weapons.m_fRangeMax * 1.2;
		float side = TAPE_X - 2.2;
		float width = 0.7;
		float yMin = bottom + (top - bottom) * weapons.m_fRangeMin / scale;
		float yEscape = bottom + (top - bottom) * weapons.m_fRangeEscape / scale;
		float yMax = bottom + (top - bottom) * weapons.m_fRangeMax / scale;
		Line(side, bottom, side + width, bottom);
		Line(side, bottom, side, yMin);
		Line(side, yMin, side + width, yMin);
		Line(side + width, yMin, side + width, yEscape);
		Line(side + width, yEscape, side, yEscape);
		Line(side, yMin, side, yMax);
		Line(side, yMax, side + width, yMax);
		Line(side, top, side + width, top + 0.2);
		Line(side + width, top + 0.2, side + width, top - 0.2);
		Line(side + width, top - 0.2, side, top);
		float at = bottom + (top - bottom) * Math.Clamp(range / scale, 0, 1);
		Line(side - 0.8, at + 0.35, side - 0.1, at);
		Line(side - 0.8, at - 0.35, side - 0.1, at);
		string sign = "+";
		if (closing < 0)
			sign = "";
		Label(side - 0.9, at, sign + closing.ToString(), 1);
		if (range > scale * 1.25)
		{
			int miles = weapons.m_Radar.ScaleMiles();
			Label(side + width * 0.5, top + 0.8, miles.ToString());
		}
		else if (loft >= 1)
		{
			int degrees = Math.Round(loft);
			Label(side + width * 0.5, top + 0.8, degrees.ToString() + "°");
		}
	}

	//! Below the launch zone: seconds until the seeker is on (A), then until it meets the target (T), and how far
	//! the target is by then (M, F). In flight for the missile of interest, before launch for the one selected
	protected void Timers(ISA_FC_FireControl weapons)
	{
		float active, impact, pole;
		ISA_FC_Flyout flyout = weapons.MissileOfInterest();
		if (flyout)
		{
			if (m_Stroke && flyout.m_bActive)
			{
				bool fitted = m_bFit;
				Fit(true);
				Label(0, -9.8, "PITBULL");
				Fit(fitted);
			}
			active = flyout.m_fToActive;
			impact = flyout.m_fToImpact;
			pole = flyout.m_fPole;
		}
		else
		{
			if (!weapons.Missiles() || weapons.m_fRangeMax <= 0)
				return;
			active = weapons.m_fPreActive;
			impact = weapons.m_fPreImpact;
			pole = weapons.m_fPrePole;
		}
		string time;
		string distance;
		float miles = pole / 1852;
		if (active > 0)
		{
			int seconds = Math.Round(active);
			time = string.Format("A%1", seconds);
			distance = "M " + miles.ToString(-1, 1);
		}
		else if (impact >= 0)
		{
			int left = Math.Round(impact);
			time = string.Format("T%1", left);
			distance = "F " + miles.ToString(-1, 1);
		}
		else
		{
			return;
		}
		Label(RIGHT_X, ROW_MORE, time + "  " + distance, 0);
	}

	protected void GunSight(ISA_FC_FireControl weapons, ISA_FC_EMaster master)
	{
		float x, y;
		if (master == ISA_FC_EMaster.AG)
		{
			if (!weapons.m_bImpact || !Place(weapons.m_vImpact - m_vOrigin, x, y))
				return;
			Ring(x, y, 2, 24);
			Ring(x, y, 0.15, 6);
			float slant = vector.Distance(weapons.m_vImpact, m_vOrigin);
			// the arc winds down with the range, a quarter turn for 3000 feet
			float share = Math.Clamp(slant * FEET / 12000, 0, 1);
			int pieces = Math.Ceil(share * 24);
			for (int i = 0; i < pieces; i++)
			{
				float a = Math.PI_HALF - i * Math.PI2 / 24;
				float b = Math.PI_HALF - (i + 1) * Math.PI2 / 24;
				Line(x + 1.7 * Math.Cos(a), y + 1.7 * Math.Sin(a), x + 1.7 * Math.Cos(b), y + 1.7 * Math.Sin(b));
			}
			m_bRanged = true;
			Label(RIGHT_X, ROW_RANGE, Distance(slant), 0);
			return;
		}

		// EEGS: the funnel, as wide as a wing of eleven metres at that distance. SNAP: the stream of rounds as a line
		// with a tick at each mark (after the FlightGear F-16, GPL-2.0)
		float lastX, lastY, lastHalf;
		bool had = false;
		int count = 0;
		foreach (vector point : weapons.m_aFunnel)
		{
			vector way = point - m_vOrigin;
			float distance = way.Length();
			if (!OnGlass(way.Normalized(), x, y))
				break;
			float half = Math.Atan2(5.5, distance) * Math.RAD2DEG;
			if (had)
			{
				if (s_iGunSight == 0)
				{
					Line(lastX - lastHalf, lastY, x - half, y);
					Line(lastX + lastHalf, lastY, x + half, y);
				}
				else
					Line(lastX, lastY, x, y);
			}
			if (s_iGunSight == 1 && count % 2 == 1)
				Line(x - 0.3, y, x + 0.3, y);
			lastX = x;
			lastY = y;
			lastHalf = half;
			had = true;
			count++;
		}
		if (!weapons.m_bPipper || !Place(weapons.m_vPipper - m_vOrigin, x, y))
			return;
		Ring(x, y, 0.8, 16);
		Ring(x, y, 0.12, 6);
		// the analogue range bar round the pipper: a full turn is 12000 feet, with a mark at the gun's reach
		ISA_FC_Track bug = weapons.m_Radar.Bugged();
		if (!bug)
			return;
		float range = vector.Distance(bug.At(ISA_FC_Sensor.Now()), m_vOrigin) * FEET;
		float share = Math.Clamp(range / 12000, 0, 1);
		int pieces = Math.Ceil(share * 24);
		for (int i = 0; i < pieces; i++)
		{
			float a = Math.PI_HALF - i * Math.PI2 / 24;
			float b = Math.PI_HALF - (i + 1) * Math.PI2 / 24;
			Line(x + 1.0 * Math.Cos(a), y + 1.0 * Math.Sin(a), x + 1.0 * Math.Cos(b), y + 1.0 * Math.Sin(b));
		}
		float reach = Math.PI_HALF - 3000 / 12000.0 * Math.PI2;
		Line(x + 1.0 * Math.Cos(reach), y + 1.0 * Math.Sin(reach), x + 1.4 * Math.Cos(reach), y + 1.4 * Math.Sin(reach));
	}

	//! Where the seeker looks: a cross, framed when it holds
	protected void MaverickSight(ISA_FC_FireControl weapons)
	{
		ISA_FC_MaverickSight seeker = weapons.m_Maverick;
		if (!seeker.m_bOn)
			return;
		float x, y;
		Place(seeker.m_vPoint - m_vOrigin, x, y);
		Line(x - 0.9, y, x - 0.3, y);
		Line(x + 0.3, y, x + 0.9, y);
		Line(x, y - 0.9, x, y - 0.3);
		Line(x, y + 0.3, x, y + 0.9);
		if (seeker.m_bLocked)
			Box(x, y, 0.9, 0.9);
		m_bRanged = true;
		Label(RIGHT_X, ROW_RANGE, Distance(seeker.m_fRange), 0);
		if (seeker.Ready() && seeker.m_bInRange)
			Label(0, -10.7, "IN RNG");

		// the launch zone: a scale at the right, a bracket from nearest to farthest, the point's range beside it
		if (seeker.m_fRangeMax <= 0)
			return;
		float top = TAPE_Y + 3;
		float bottom = TAPE_Y - 3;
		float most = Math.Max(seeker.m_fRange, seeker.m_fRangeMax) * 1.1;
		float side = TAPE_X - 1.4;
		Line(side, bottom, side, top);
		float yMax = bottom + (top - bottom) * seeker.m_fRangeMax / most;
		float yMin = bottom + (top - bottom) * ISA_FC_MaverickSight.RANGE_MIN / most;
		Line(side - 0.7, yMax, side, yMax);
		Line(side - 0.7, yMin, side, yMin);
		Line(side - 0.7, yMin, side - 0.7, yMax);
		float at = bottom + (top - bottom) * Math.Clamp(seeker.m_fRange / most, 0, 1);
		Line(side - 1.6, at + 0.4, side - 0.9, at);
		Line(side - 1.6, at - 0.4, side - 0.9, at);
	}

	protected void HarmSight(ISA_FC_FireControl weapons)
	{
		ISA_FC_HarmSight harm = weapons.m_Harm;
		vector at;
		ISA_FC_Target chosen = harm.Chosen();
		if (harm.m_eMode == ISA_FC_EHarm.HAS && chosen)
			at = chosen.At(ISA_FC_Sensor.Now());
		else if (harm.m_eMode == ISA_FC_EHarm.POS && weapons.m_bDesignated)
			at = weapons.m_vTarget;
		else
			return;
		float x, y;
		Place(at - m_vOrigin, x, y);
		Box(x, y, 0.8, 0.8);
		m_bRanged = true;
		Label(RIGHT_X, ROW_RANGE, Distance(harm.m_fRange), 0);
		if (harm.m_bInRange)
			Label(0, -10.7, "IN RNG");
	}

	protected void BombSight(ISA_FC_State state, ISA_FC_FireControl weapons)
	{
		vector track = state.m_vVelocity;
		track.Normalize();
		float fx, fy;
		if (!OnGlass(track, fx, fy))
			return;
		fx = Math.Clamp(fx, -6, 6);
		fy = Math.Clamp(fy, -11, 1);

		float x, y;
		if (weapons.m_eDelivery == ISA_FC_EDelivery.CCIP)
		{
			if (!weapons.m_bImpact)
				return;
			bool inside = Place(weapons.m_vImpact - m_vOrigin, x, y);
			// the bomb fall line, the pipper at its end
			Line(fx, fy - 0.4, x, y);
			Ring(x, y, 0.5, 12);
			Ring(x, y, 0.08, 6);
			// below the glass: a cross bar on the line
			if (!inside)
				Line(x - 1, y + 1.2, x + 1, y + 1.2);
			m_bRanged = true;
			Label(RIGHT_X, ROW_RANGE, Distance(vector.Distance(weapons.m_vImpact, m_vOrigin)), 0);
			return;
		}

		if (!weapons.m_bDesignated)
			return;
		if (Place(weapons.m_vTarget - m_vOrigin, x, y))
		{
			Box(x, y, 0.7, 0.7);
			Ring(x, y, 0.1, 6);
		}
		// the steering line: beside the flight path marker by as much as the track must turn
		float line = Math.Clamp(fx + weapons.m_fSteer, -9, 9);
		Line(line, GlassBottom() + 2, line, GlassTop() - 0.5);
		if (weapons.m_bInZone)
			Label(0, -10.7, "IN RNG");
		if (weapons.m_fToRelease < 0)
			return;
		// the solution cue comes down the line in the last ten seconds
		float cue = fy + Math.Clamp(weapons.m_fToRelease, 0, 10) * 0.6;
		Line(line - 1.2, cue, line + 1.2, cue);
		int seconds = Math.Round(weapons.m_fToRelease);
		Label(RIGHT_X, ROW_MORE, string.Format("TREL %1", seconds), 0);
	}
}

//! The multi function displays. In a cockpit with screens (ISA_FC_Cockpit) they are drawn into its render target;
//! otherwise, or seen from outside, on the player's screen:
//! engine and systems in the lower left, attitude and navigation in the lower right. The middle stays clear for the
//! head up display. Everything is in the reference resolution of the screen.
class ISA_FC_Mfd
{
	static const int PAGE_AUTO = 0;
	static const int PAGE_FCR = 1;
	static const int PAGE_SMS = 2;
	static const int PAGE_TGP = 3;
	static const int PAGE_WPN = 4;
	static const int PAGE_HSD = 5;
	static const int PAGE_ENG = 6;
	static const int PAGE_SYS = 7;           // the TEST format
	static const int PAGE_BLANK = 8;
	static const int PAGE_HAD = 9;           // the HARM targeting system
	// after the FlightGear F-16's display system (GPL-2.0)
	static const int PAGE_TFR = 10;          // terrain following radar, an E-scope
	static const int PAGE_DTE = 11;          // the data transfer cartridge
	static const int PAGE_TCN = 12;          // the TACAN format
	// in the cockpit a page keeps inside the band that holds the words of the buttons
	protected static const float PAGE_IN = 28;
	protected static const float PAGE_SIDE = 456;
	protected static const float BUTTON_AT = 77;     // the buttons along an edge, in a display's 512
	protected static const float BUTTON_STEP = 89.5;
	protected static const ResourceName FONT = "{D3E75BCBECEB273E}UI/Fonts/NotoSans/NotoSans-Enhanced-Regular-JP-KOR-SC-LAT.fnt";
	protected static const float SIZE = 280;
	protected static const float SHARP = 2;      // dots of the cockpit's render target to one of its layout
	protected static const float MARGIN = 16;
	protected static const float GAP = 10;
	protected static const float SCOPE_SIZE = 220;
	protected static const ref array<float> OPACITIES = {1, 0.55, 0.3, 0.8};
	protected static int s_iOpacity = 1;
	protected bool m_bPainted;
	protected bool m_bCockpitTarget;
	protected bool m_bGreenGlass;
	protected bool m_bOverlay;
	protected static const float RADAR_SIZE = 400;
	protected float m_fFeedLog;
	protected int m_iFeedLook;
	protected static const int SEEKER_CAMERA = 13;      // an index apart from those of the game's own views
	protected static const int INSET_CAMERA = 14;
	protected static const ResourceName PICTURE_WHOT = "{6C2F1A7E9B4DC001}Assets/Displays/ISA_FC_FLIR_WHOT.emat";
	protected static const ResourceName PICTURE_BHOT = "{6C2F1A7E9B4DC002}Assets/Displays/ISA_FC_FLIR_BHOT.emat";
	protected static const ResourceName PICTURE_MONO = "{6C2F1A7E9B4DC003}Assets/Displays/ISA_FC_Mono.emat";
	protected static const ResourceName PICTURE_HDR = "{6C2F1A7E9B4DC004}Assets/Displays/ISA_FC_FeedHDR.emat";
	protected static const int CYAN = 0xFF40E0FF;
	protected static const int LOOK_WHOT = 0;
	protected static const int LOOK_BHOT = 1;
	protected static const int LOOK_MONO = 2;
	protected static const int YELLOW = 0xFFFFE040;

	protected static const int BACK = 0xFF000000;      // a display is black where it draws nothing
	protected static const int SEE_THROUGH = 0x70041A08;   // the same ground outside the cockpit: green, seen through
	protected static const int FRAME = 0xFF3A4640;
	// the caution panel, row by row; | breaks a name over two lines
	// FlightGear's caution panel (its *_unlit lamps), where each lamp is on the panel's cell (gen_f16_cockpit "caution"):
	// the fault each stands for, "" for those no fault lights; centres in the cell's 256 x 128
	protected static const ref array<string> CAUTIONS = {"", "", "", "ADC", "AFT|FUEL LOW", "ATF NOT|ENGAGED", "ANTI|SKID",
		"AVIONICS|FAULT", "BUC", "CADC", "CABIN|PRESS", "ECM", "EEC", "ELEC SYS", "ENGINE|FAULT", "EQUIP|HOT", "FLCS|FAULT",
		"FUEL/OIL|HOT", "FWD|FUEL LOW", "HOOK", "IFF", "INLET|ICING", "LE FLAPS", "NUCLEAR", "NWS|FAIL", "OVERHEAT", "OBOGS",
		"PROBE HEAT", "RADAR|ALT", "SEAT NOT|ARMED", "SEC", "STORES|CONFIG"};
	protected static const ref array<float> CAUTION_X = {97.4, 153.6, 209.7, 43.2, 99.6, 155.8, 212.3, 156.2, 98.5, 42.5,
		211.2, 154.3, 98.9, 42.1, 41.4, 155.1, 43.6, 98.1, 100.0, 211.9, 154.7, 41.7, 42.9, 210.4, 211.5, 99.2, 210.8, 210.1,
		155.4, 97.8, 41.0, 153.9};
	protected static const ref array<float> CAUTION_Y = {22.0, 21.3, 20.6, 94.0, 93.3, 92.6, 103.6, 104.4, 57.4, 70.0, 67.9,
		45.2, 69.3, 58.1, 34.7, 68.6, 105.8, 45.9, 105.1, 91.9, 56.7, 46.6, 82.1, 44.5, 79.9, 81.4, 56.0, 32.6, 80.6, 34.0,
		22.7, 33.3};
	// the render target has no see-through (its alpha is not used): every lamp is drawn whole, its lens and legend,
	// over FlightGear's painted one
	// the screens' colours come out lighter than drawn (darks especially): an unlit lens is drawn black
	protected static const int LAMP_OFF = 0xFF000000;      // an unlit lens
	protected static const int LEGEND_OFF = 0xFF141412;    // its legend, just readable
	protected static const int AMBER = 0xFFFFB020;
	protected static const int GREEN = 0xFF4AD468;
	protected static const int DED_COLOUR = 0xFFB8F040;    // the DED and PFL's yellow green
	protected static const int CMDS_COLOUR = 0xFF8CD23C;   // the CMDS panel's green
	protected static const int DIM = 0xFF1E6B30;
	protected static const int WHITE = 0xFFC8D2CA;
	protected static const int RED = 0xFFFF4040;
	protected static const int SKY = 0xFF1C4E86;
	protected static const int EARTH = 0xFF6A4A22;

	protected static const float KNOTS = 1.94384;
	protected static const float FEET = 3.28084;
	protected static const float MILE = 1852;

	protected WorkspaceWidget m_Workspace;
	protected Widget m_wRoot;
	protected Widget m_wCanvas;
	protected RenderTargetWidget m_wVideo;      // picture of the pod or of the Maverick's seeker, under the symbols
	protected bool m_bVideo;
	protected RenderTargetWidget m_wInset;      // the pod's daylight camera in the middle of its heat picture
	protected bool m_bInset;
	protected bool m_bShowVideo;                // wanted this frame
	protected bool m_bShowInset;
	protected ref ISA_VC_Labels m_Labels = new ISA_VC_Labels();
	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};
	protected vector m_vHome;      // where the pilot got in: the one point of navigation so far
	protected ISA_FC_CombatData m_Combat;
	protected float m_fOriginX;    // where what is drawn begins, and how large it is
	protected float m_fOriginY;
	protected float m_fZoom = 1;
	protected float m_fBaseX;      // where the cells lie, and their measure: the render target, or the player's screen
	protected float m_fBaseY;
	protected float m_fBaseK = SHARP;
	protected ISA_FC_Mfd m_Twin;   // on the player's screen: the cockpit's displays, whose pages and settings it shows
	protected float m_fFuelSeen = -1;
	protected float m_fFuelTime;
	protected float m_fFlow;       // [kg/h]
	ref array<float> m_aGauges = {};   // what FlightGear's instruments show, by ISA_FC_EGauge
	protected ISA_FC_Avionics m_Avionics;
	protected ref ISA_FC_DisplayStation m_Station;
	protected ref ISA_FC_InstrumentData m_PercentFace;
	protected float m_fDisplayInk = 1;

	void ConfigureDisplays(ISA_FC_CockpitData layout, bool observer)
	{
		if (!layout.m_aInstruments)
			return;
		int count;
		foreach (ISA_FC_InstrumentData face : layout.m_aInstruments)
		{
			if (!face)
				continue;
			if (observer) count = Math.MaxInt(count, face.m_iObserverDisplay);
			else count = Math.MaxInt(count, face.m_iDisplay);
		}
		// A fixed panel can also have local instruments without any selectable display.
		if (count > 0 || (layout.m_aObserverSwitches && !layout.m_aObserverSwitches.IsEmpty()))
		{
			m_Station = new ISA_FC_DisplayStation(count, observer);
			m_Station.m_Keypad.m_Nav.m_aPoints[1] = m_vHome;
			m_PercentFace = new ISA_FC_InstrumentData();
			m_PercentFace.m_fHigh = 100;
			m_PercentFace.m_fScale = 1;
			m_PercentFace.m_iDivisions = 5;
		}
	}

	ISA_FC_DisplayStation Station()
	{
		return m_Station;
	}
	protected bool m_bOutside;                       // drawing the third person panels
	protected ref array<int> m_aSlots = {};          // three formats for each display, in each master mode
	protected ref array<int> m_aSlot = {};           // which of the three shows
	protected ref array<bool> m_aMenu = {false, false};      // the master menu is up
	protected ref array<bool> m_aClean = {false, false};     // declutter
	protected ref array<float> m_aBright = {1, 1};
	protected ref array<int> m_aTyping = {0, 0};             // 0 no, 9 the spacing, 10 the pulses

	protected ref array<string> m_aTyped = {"", ""};
	protected ref array<bool> m_aCntl = {false, false};     // the CNTL page of the FCR or the HSD is up
	protected int m_iTfrMode = 3;              // 1 NORM, 2 LPI, 3 STBY, 4 WX, 0 OFF
	protected int m_iTfrClear = 1000;          // [ft] set clearance; 100 is VLC
	protected bool m_bHsdRings = true;         // the HSD CNTL choices
	protected bool m_bHsdRoute = true;
	protected bool m_bHsdBull = true;
	protected bool m_bHsdFcr = true;
	protected static ref array<vector> s_aCartridge;   // what SAVE put on the DTC, LOAD brings back
	protected string m_sDte = "";
	protected ISA_FC_FireControl m_Fc;          // for the words beside the buttons
	protected bool m_bHsdCentred;              // HSD: own aircraft in the middle (CEN), else low (DEP)
	protected int m_iHsdMiles = 40;            // CEN scale. DEP adds one more ring at the same spacing.
	protected bool m_bHsdControlPage2;
	protected bool m_bDtePage2;
	protected static const int HSD_RING = 0xFFDC47DE;
	protected static const ref array<string> HSI_NOTES = {"PLS/NAV", "NAV", "TACAN", "PLS/TACAN"};
	protected bool m_bHsdCoupled;              // CPL: the HSD's range follows the FCR's
	protected bool m_bGunShown;                // the air to air gun is the weapon: SMS shows its sight's button
	protected int m_iHsiSeen = -1;             // the EHSI's mode last drawn, and when it changed: its name shows a second
	protected float m_fHsiChanged;

	//------------------------------------------------------------------------------------------------
	void ISA_FC_Mfd(Widget parent, vector home)
	{
		m_vHome = home;
		// NAV starts with HSD on the right and DTE in the left display's third slot.
		for (int mode = 0; mode < 5; mode++)
		{
			array<int> first = {PAGE_FCR, PAGE_SYS, PAGE_BLANK, PAGE_AUTO, PAGE_HSD, PAGE_TGP};
			foreach (int format : first)
			{
				m_aSlots.Insert(format);
			}
			m_aSlot.Insert(0);
			m_aSlot.Insert(0);
		}
		m_aSlots[2] = PAGE_DTE;
		m_aSlot[1] = 1;
		m_Workspace = GetGame().GetWorkspace();
		int flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wRoot = m_Workspace.CreateWidget(WidgetType.FrameWidgetTypeID, flags, Color.FromInt(0xFFFFFFFF), 0, parent);
		Fill(m_wRoot);
		// made before the canvas, so that the symbols lie over the picture
		m_wVideo = Screen();
		m_wInset = Screen();
		m_wCanvas = m_Workspace.CreateWidget(WidgetType.CanvasWidgetTypeID, flags, Color.FromInt(0xFFFFFFFF), 0, m_wRoot);
		Fill(m_wCanvas);
	}

	protected RenderTargetWidget Screen()
	{
		int flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		RenderTargetWidget screen = RenderTargetWidget.Cast(m_Workspace.CreateWidget(WidgetType.RenderTargetWidgetTypeID, flags,
			Color.FromInt(0xFFFFFFFF), 0, m_wRoot));
		if (screen)
		{
			FrameSlot.SetAnchorMin(screen, 0, 0);
			FrameSlot.SetAnchorMax(screen, 0, 0);
			screen.SetVisible(false);
			screen.SetFormat(RenderTargetWidgetFormat.INHERIT);
		}
		return screen;
	}

	protected void Fill(Widget widget)
	{
		FrameSlot.SetAnchorMin(widget, 0, 0);
		FrameSlot.SetAnchorMax(widget, 1, 1);
		FrameSlot.SetOffsets(widget, 0, 0, 0, 0);
	}

	//! The cockpit's displays, followed by these on the player's screen
	static void NextOpacity()
	{
		s_iOpacity = (s_iOpacity + 1) % OPACITIES.Count();
	}

	protected void BeginDisplays(ISA_FC_AircraftData data, bool overlay)
	{
		bool enabled = data.m_Cockpit && data.m_Cockpit.m_bStrokeDisplays;
		m_bOverlay = overlay;
		m_bPainted = enabled;
	}

	void SetTwin(ISA_FC_Mfd twin)
	{
		m_Twin = twin;
	}

	//! The pages, menus and settings of the cockpit's displays
	protected void Take(ISA_FC_Mfd from)
	{
		m_aSlots = from.m_aSlots;
		m_aSlot = from.m_aSlot;
		m_aMenu = from.m_aMenu;
		m_aClean = from.m_aClean;
		m_aBright = from.m_aBright;
		m_aTyping = from.m_aTyping;
		m_aTyped = from.m_aTyped;
		m_aCntl = from.m_aCntl;
		m_iTfrMode = from.m_iTfrMode;
		m_iTfrClear = from.m_iTfrClear;
		m_bHsdRings = from.m_bHsdRings;
		m_bHsdRoute = from.m_bHsdRoute;
		m_bHsdBull = from.m_bHsdBull;
		m_bHsdFcr = from.m_bHsdFcr;
		m_sDte = from.m_sDte;
		m_bDtePage2 = from.m_bDtePage2;
		m_bHsdControlPage2 = from.m_bHsdControlPage2;
		m_bHsdCentred = from.m_bHsdCentred;
		m_iHsdMiles = from.m_iHsdMiles;
		m_bHsdCoupled = from.m_bHsdCoupled;
	}

	void SetVisible(bool visible)
	{
		if (m_wRoot)
			m_wRoot.SetVisible(visible);
	}

	void SetAvionics(ISA_FC_Avionics avionics)
	{
		m_Avionics = avionics;
		if (m_Station && !m_Station.m_bRear && avionics)
			m_Station.m_Keypad.m_Nav = avionics;
	}

	//! The BRT rocker of a display
	void Dim(int side, int way)
	{
		m_aBright[side] = Math.Clamp(m_aBright[side] + way * 0.1, 0.1, 1);
	}

	//------------------------------------------------------------------------------------------------
	void Draw(ISA_FC_State state, ISA_FC_Inputs inputs, ISA_FC_AircraftData data, vector origin, float sea,
		ISA_FC_FireControl weapons, ISA_FC_Loadout loadout)
	{
		if (!m_wRoot)
			return;
		m_bOutside = true;
		m_aCommands.Clear();
		m_Labels.Begin();
		m_Combat = data.m_Combat;

		float wide = m_Workspace.DPIUnscale(m_Workspace.GetWidth());
		float high = m_Workspace.DPIUnscale(m_Workspace.GetHeight());
		// the two displays as they are in the cockpit, pages, legends and all, the cockpit's own state
		if (m_Twin)
			Take(m_Twin);
		m_bShowVideo = false;
		m_bShowInset = false;
		int master = Master(weapons);
		m_bGunShown = weapons && weapons.Gun() && weapons.Master() != ISA_FC_EMaster.AG;
		m_Fc = weapons;
		BeginDisplays(data, true);
		bool statusCells = m_bPainted;
		float viewScale = 1;
		float side = Math.Min(high * 0.42, 460);
		if (statusCells)
		{
			if (high <= 0 || wide <= 0)
				return;
			viewScale = high / 1080.0;
			wide /= viewScale;
			high = 1080;
			side = Math.Min(high * 0.36, Math.Max(1, (wide - 2 * MARGIN - GAP) * 0.5));
		}
		float top = high - MARGIN - side;
		m_bOutside = false;
		bool showPages = !m_Avionics || m_Avionics.m_bMfdPower;
		for (int i = 0; i < 2 && showPages; i++)
		{
			m_fBaseX = MARGIN;
			if (i == 1)
				m_fBaseX = wide - MARGIN - side;
			m_fBaseX *= viewScale;
			m_fBaseY = top * viewScale;
			m_fBaseK = side * viewScale / 512;
			DrawSide(i, 0, state, inputs, data, origin, sea, weapons, loadout, master);
			Cell(0, 0, 1);
			bool soi = weapons && (!m_Avionics || m_Avionics.m_bMfdPower) && (i == 1 && (weapons.PodSoi() || weapons.WeaponSoi() || weapons.HadSoi())
				|| i == 0 && !weapons.PodSoi() && !weapons.WeaponSoi() && !weapons.HadSoi() && (weapons.m_Pod.m_bAboard || weapons.Maverick() || weapons.Harm()));
			if (soi)
				Frame(3, 3, 506, 506, WHITE);
			int veil = (1 - m_aBright[i]) * 235;
			if (veil > 0)
				Rect(0, 0, 512, 512, ARGB(veil, 0, 0, 0));
		}
		m_fBaseX = 0;
		m_fBaseY = 0;
		m_fBaseK = viewScale;
		m_fDisplayInk = 1;
		Cell(0, 0, 1);
		m_bOutside = true;
		m_bPainted = false;
		if (statusCells)
		{
			// Status cells fit above the two displays even on narrow or portrait screens.
			float available = Math.Min((wide * 0.5 - MARGIN - GAP) / (SIZE * 2 + GAP), (top - GAP - MARGIN) / SIZE);
			float k = Math.Min(available, Math.Max(side / (SIZE * 2 + GAP), 0.90));
			if (ISA_FC_Threats.s_bOn && k > 0)
				Scope(state, MARGIN, top - GAP - SCOPE_SIZE, SCOPE_SIZE);
			if (k > 0)
			{
				float statusX = wide - MARGIN - (SIZE * 2 + GAP) * k;
				float statusY = top - GAP - SIZE * k;
				Cell(statusX, statusY, k);
				Engine(0, 0, state, inputs, data);
				Cell(statusX + (SIZE + GAP) * k, statusY, k);
				Systems(0, 0, state, inputs);
				Cell(0, 0, 1);
			}
		}
		else if (ISA_FC_Threats.s_bOn)
			Scope(state, (wide - SIZE) * 0.5, high - MARGIN - SIZE, SIZE);
		m_bOverlay = false;
		FinishCockpit();
	}

	//------------------------------------------------------------------------------------------------
	//! The same pages into the cells of the cockpit's render target, 1024 square, and the instruments between the
	//! displays. The cells are those of tools/f16_layout.py
	void DrawCockpit(ISA_FC_State state, ISA_FC_Inputs inputs, ISA_FC_AircraftData data, vector origin, float sea,
		ISA_FC_FireControl weapons, ISA_FC_Loadout loadout)
	{
		if (!m_wRoot)
			return;
		m_bOutside = false;
		m_bCockpitTarget = true;
		m_fBaseX = 0;
		m_fBaseY = 0;
		m_fBaseK = SHARP;
		m_aCommands.Clear();
		m_Labels.Begin();
		m_Combat = data.m_Combat;
		m_bShowVideo = false;
		m_bShowInset = false;

		if (DrawAircraftPanel(state, inputs, data, (origin[1] - sea) * FEET))
		{
			FinishCockpit();
			return;
		}

		int master = Master(weapons);
		m_bGunShown = weapons && weapons.Gun() && weapons.Master() != ISA_FC_EMaster.AG;
		m_Fc = weapons;
		BeginDisplays(data, false);
		for (int side = 0; side < 2; side++)
			DrawSide(side, side * 512, state, inputs, data, origin, sea, weapons, loadout, master);
		m_bPainted = false;
		m_fDisplayInk = 1;
		// the box round the display the keys speak to
		if (weapons && (!m_Avionics || m_Avionics.m_bMfdPower))
		{
			if (weapons.PodSoi() || weapons.WeaponSoi() || weapons.HadSoi())
			{
				Cell(512, 0, 1);
				Frame(3, 3, 506, 506, WHITE);
			}
			else if (weapons.m_Pod.m_bAboard || weapons.Maverick() || weapons.Harm())
			{
				Cell(0, 0, 1);
				Frame(3, 3, 506, 506, WHITE);
			}
		}

		// turned down, a veil over the display
		for (int dim = 0; dim < 2; dim++)
		{
			int veil = (1 - m_aBright[dim]) * 235;
			if (veil <= 0)
				continue;
			Cell(dim * 512, 0, 1);
			Rect(0, 0, 512, 512, ARGB(veil, 0, 0, 0));
		}

		float altitude = (origin[1] - sea) * FEET;
		float knots = state.m_fIndicated * KNOTS;
		// the airspeed indicator, altimeter, attitude ball and engine dials are FlightGear's own, turned by
		// ISA_FC_Gauges
		Cell(576, 512, 1);
		Situation(state);
		if (m_Avionics && m_Avionics.m_bMain)
		{
			if (m_Avionics.AdjustingHsiBrightness())
				Label(96, 75, "BRT", WHITE, 13);
			if (m_Avionics.m_fHsiBrightness < 1)
				Rect(0, 0, 192, 192, ARGB((1 - m_Avionics.m_fHsiBrightness) * 255, 0, 0, 0));
		}

		Cell(768, 512, 1);
		DataEntry(state, sea);
		if (m_Avionics && m_Avionics.m_fDedBright < 1)
			Rect(0, 0, 256, 128, ARGB((1 - m_Avionics.m_fDedBright) * 235, 0, 0, 0));
		Cell(768, 640, 1);
		Faults();

		// engine: nozzle, speed, turbine inlet temperature and fuel flow, then what is left
		float nozzle = ISA_FC_Engine.Nozzle(state, data.m_Engine.m_fIdleRpm);
		float heat = 0;
		if (state.m_fRpm > 0.05)
			heat = 200 + 650 * state.m_fRpm + 120 * state.m_fAfterburner;
		FuelFlow(state);
		if (m_Avionics)
			m_Avionics.m_fFlow = m_fFlow * 2.2046;
		Gauges(state, knots, nozzle, heat, altitude);
		Cell(640, 704, 1);
		Scope(state, 0, 0, 192);
		Lamps(state, loadout, altitude, knots);
		Cell(0, 0, 1);

		FinishCockpit();
	}

	protected int PanelPressure()
	{
		if (m_Station && m_Station.m_bRear)
			return m_Station.m_Keypad.m_Nav.m_iBaro;
		if (m_Avionics)
			return m_Avionics.m_iBaro;
		return 2992;
	}

	// Aircraft addons can take over the render target after it has been cleared.
	protected bool DrawAircraftPanel(ISA_FC_State state, ISA_FC_Inputs inputs, ISA_FC_AircraftData data, float feet)
	{
		ISA_FC_CockpitData cockpit = data.m_Cockpit;
		if (!cockpit || !cockpit.m_aInstruments || cockpit.m_aInstruments.IsEmpty())
			return false;

		// Apply the seat's setting once to all barometric readouts, including the repeater.
		feet = ISA_FC_Math.IndicatedAltitude(feet, PanelPressure());
		bool hasSwitches = cockpit.m_aSwitches && !cockpit.m_aSwitches.IsEmpty();
		bool on = !state.m_bPanelOff && (!hasSwitches || state.m_fRpm > 0.55);
		if (state.m_Twin) on = !state.m_bPanelOff && state.m_Twin.MainPower();
		if (m_Avionics)
			on = m_Avionics.m_bMfdPower;
		if (m_Station)
			m_Station.UpdatePower(on, state, m_Avionics);
		foreach (ISA_FC_InstrumentData face : cockpit.m_aInstruments)
		{
			if (!face || face.m_vCell[2] <= 0)
				continue;
			vector cell = face.m_vCell;
			if (m_Station)
			{
				int number = face.m_iDisplay;
				if (m_Station.m_bRear)
					number = face.m_iObserverDisplay;
				ISA_FC_Display display = m_Station.Screen(number);
				if (display)
				{
					DrawDisplay(display, face, state, data, feet);
					continue;
				}
			}
			Cell(cell[0], cell[1], cell[2] / 256.0);
			string page = face.m_sPage;
			if (m_Station && m_Station.m_bRear && !face.m_sObserverPage.IsEmpty())
				page = face.m_sObserverPage;
			int shade = 0;
			if (m_Station) shade = m_Station.FaceShade(page);
			if (shade > 0) m_fDisplayInk = 1 - shade / 255.0;
			switch (page)
			{
				case "KEYPAD":
					Rect(0, 0, 256, 256, BACK);
					if (m_Station && m_Station.m_Keypad.Active() && m_Station.m_Keypad.m_iBrightness > 0)
					{
						Cell(cell[0], cell[1], cell[2] / 512.0);
						FlightKeypad(state, m_Station.m_Keypad);
					}
					break;
				case "AIRSPEED":
					InstrumentAirspeed(face, state.m_fIndicated * KNOTS);
					int mach100 = Math.Round(state.m_fMach * 100);
					string fraction = string.Format("%1", mach100 % 100);
					if (mach100 % 100 < 10)
						fraction = "0" + fraction;
					Label(128, 81, string.Format("M %1.%2", mach100 / 100, fraction), CYAN, 18);
					break;
				case "ALTIMETER": InstrumentAltitude(feet); break;
				case "AOA_TAPE": InstrumentTape(face, state.m_fAlpha * Math.RAD2DEG); break;
				case "TURN_SLIP": InstrumentTurn(state, face.m_fHigh); break;
				case "STANDBY":
					bool gyro = !hasSwitches || state.m_fRpm > 0.55;
					if (state.m_Twin)
						gyro = state.m_Twin.MainPower();
					if (m_Avionics)
						gyro = m_Avionics.m_bMain;
					InstrumentStandby(state, gyro);
					break;
				case "SWEEP": InstrumentSweep(face, state, data.m_Aero); break;
				case "CLOCK": InstrumentClock(); break;
				case "TWIN_RPM":
					InstrumentTwinRpm(face, state);
					break;
				case "TWIN_ENGINE":
					Rect(0, 0, 256, 256, BACK);
					if (on && state.m_Twin)
						InstrumentEngines(state, data.m_Engine.m_fIdleRpm);
					break;
				case "HYDRAULIC_GROUP":
					// Three separate windows share this atlas cell.
					Rect(0, 0, 256, 256, 0xFF080D10);
					if (state.m_Twin)
					{
						Label(128, 44, "HYD", WHITE, 30);
						Label(128, 82, "PSI", WHITE, 28);
						InstrumentPressure("L", 208, state.m_Twin.Pressure(false), 64);
						InstrumentPressure("R", 208, state.m_Twin.Pressure(true), 192);
					}
					break;
				case "HYDRAULICS":
					Rect(0, 0, 256, 256, 0xFF080D10);
					if (state.m_Twin)
					{
						Label(128, 59, "HYD PSI", WHITE, 29);
						InstrumentPressure("L", 112, state.m_Twin.Pressure(false));
						InstrumentPressure("R", 165, state.m_Twin.Pressure(true));
					}
					break;
				case "CABIN_ALTITUDE":
					if (state.m_Twin)
						InstrumentDial(face, state.m_Twin.m_fCabinFeet, "CAB FT");
					break;
				case "FUEL_FLOW":
					if (state.m_Twin)
						m_fFlow = state.m_fFuelRate * 3600;
					else
						FuelFlow(state);
					InstrumentDial(face, m_fFlow, "KG/H");
					break;
				case "AOA": InstrumentDial(face, state.m_fAlpha * Math.RAD2DEG, "AOA DEG", true); break;
				case "VSI": InstrumentClimb(state.m_vVelocity[1] * FEET * 60, face.m_fHigh); break;
				case "RPM": InstrumentDial(face, state.m_fRpm * 100, "RPM %"); break;
				case "FUEL":
					InstrumentDial(face, 100 * state.m_fFuel / Math.Max(1, data.m_Mass.m_fFuelCapacity), "FUEL %");
					if (m_Station)
					{
						Label(128, 81, m_Station.FuelReading(state), CYAN, 16);
						if (m_Station.m_iFuelIndication >= 0)
							Label(128, 101, m_Station.FuelSelector(), CYAN, 12);
					}
					else
						Label(128, 81, string.Format("%1 KG", Math.Round(state.m_fFuel)), CYAN, 16);
					break;
				case "LOAD": InstrumentDial(face, state.m_fLoad, "G", true); break;
				case "HEADING":
				case "NAVIGATION":
					Cell(cell[0], cell[1], cell[2] / 384.0);
					if (on || face.m_sPage == "HEADING")
						InstrumentCompass(state, face, data.m_Aero.m_bVariableSweep);
					else
						Rect(0, 0, 384, 384, BACK);
					break;
				case "FLIGHT":
					Cell(cell[0], cell[1], cell[2] / 512.0);
					if (on)
					{
						InstrumentFlight(state, feet);
					}
					else
						Rect(0, 0, 512, 512, BACK);
					break;
			}
			if (shade > 0)
			{
				Cell(cell[0], cell[1], cell[2] / 256.0);
				Rect(0, 0, 256, 256, ARGB(shade, 0, 0, 0));
				m_fDisplayInk = 1;
			}
		}
		if (hasSwitches)
		{
			foreach (ISA_FC_SwitchData key : cockpit.m_aSwitches)
			{
				if (key && key.m_vKeyCell[2] > 0 && !key.m_sKeyLabel.IsEmpty())
					InstrumentKey(key, state, inputs);
			}
		}
		Cell(0, 0, 1);
		return true;
	}

	//! The inner area is inset so the edge legends never cover the page's own markings.
	protected float ScopeX(float az)
	{
		return 256 + Math.Clamp(az, -60, 60) * (410.0 / 120);
	}

	protected void DrawScope(ISA_FC_State state, ISA_FC_Radar radar)
	{
		float miles = radar.ScaleMiles();
		string mode = "RWS";
		if (radar.m_eMode == ISA_FC_ERadar.TWS) mode = "TWS";
		if (radar.m_bSingle) mode = "STT";
		Label(96, 25, mode, GREEN, 25);
		Label(256, 25, Math.Round(miles).ToString() + " NM", GREEN, 25);
		Label(416, 25, "EL " + Math.Round(radar.m_fElevation).ToString(), GREEN, 25);
		Frame(51, 51, 410, 410, GREEN);
		for (int i = 1; i < 4; i++)
		{
			float p = 51 + 102.5 * i;
			Line(51, p, 461, p, DIM, 1);
			Line(p, 51, p, 461, DIM, 1);
		}
		float centre = radar.ScanCentre();
		float half = radar.Azimuth();
		Line(ScopeX(centre - half), 51, ScopeX(centre + half), 51, GREEN, 4);
		float sweep = ScopeX(radar.m_fAntennaAzimuth);
		Line(sweep, 51, sweep, 63, GREEN, 4);
		float now = ISA_FC_Sensor.Now();
		foreach (ISA_FC_Track track : radar.m_aTracks)
		{
			vector delta = track.At(now) - state.m_vPosition;
			float az, el;
			ISA_FC_Radar.Angles(state, delta, false, az, el);
			float fraction = delta.Length() / (miles * MILE);
			if (Math.AbsFloat(az) > 60 || fraction > 1) continue;
			float x = ScopeX(az);
			float y = 461 - fraction * 410;
			Rect(x - 5, y - 4, 10, 8, GREEN);
			if (track.m_Id == radar.m_Bug) Frame(x - 11, y - 10, 22, 20, WHITE);
		}
		float cx = ScopeX(radar.m_fCursorAzimuth);
		float cy = 461 - radar.m_fCursorRange * 410;
		Line(cx - 9, cy - 10, cx - 9, cy + 10, WHITE, 3);
		Line(cx + 9, cy - 10, cx + 9, cy + 10, WHITE, 3);
		Label(256, 486, string.Format("AZ %1   BAR %2   %3 NM", radar.Azimuth(), radar.Bars(), Math.Round(radar.m_fCursorRange * miles * 10) * 0.1), GREEN, 24);
	}

	protected void DrawDisplay(ISA_FC_Display display, ISA_FC_InstrumentData face, ISA_FC_State state, ISA_FC_AircraftData data, float feet)
	{
		vector cell = face.m_vCell;
		float scale = cell[2] / 512.0;
		Cell(cell[0], cell[1], scale);
		float level = m_Station.Brightness(display);
		if (level <= 0)
		{
			Rect(0, 0, 512, 512, BACK);
			return;
		}
		Rect(0, 0, 512, 512, BACK);
		int seat = 1;
		if (m_Station.m_bRear) seat = 2;
		m_bGreenGlass = (face.m_iMonoSeats & seat) != 0;
		float contrast = m_Station.Contrast(display);
		m_fDisplayInk = level * Math.Clamp(0.5 + contrast, 0, 1);
		float now = ISA_FC_Sensor.Now();
		if (m_Station.m_Scope && display == m_Station.Screen(2))
			DrawScope(state, m_Station.m_Scope);
		else if (now < display.m_fTestUntil || now < m_Station.m_fTestUntil)
		{
			for (int stripe = 0; stripe < 8; stripe++)
			{
				int intensity = 255 - stripe * 32;
				Rect(stripe * 64, 0, 64, 512, ARGB(255, intensity, intensity, intensity));
			}
			Rect(100, 207, 312, 98, BACK);
			Label(256, 256, "DISPLAY TEST", GREEN, 32);
		}
		else if (face.m_bFixedFormat)
		{
			string page = face.m_sPage;
			if (m_Station.m_bRear && !face.m_sObserverPage.IsEmpty()) page = face.m_sObserverPage;
			if (page == "FLIGHT")
				InstrumentFlight(state, feet, false, m_Station.m_bMetric);
			else if (page == "NAVIGATION")
			{
				Cell(cell[0], cell[1], cell[2] / 384.0);
				if (m_Station.m_bFlightData) FlightReadouts(state, feet);
				else InstrumentCompass(state, face, data.m_Aero.m_bVariableSweep);
				Cell(cell[0], cell[1], scale);
			}
		}
		else
		{
			float x = cell[0] + 60 * scale;
			float y = cell[1] + 60 * scale;
			float inner = 392 * scale;
			Cell(x, y, inner / 256.0);
			switch (display.m_sPage)
			{
				case "ADI":
					Cell(x, y, inner / 512.0);
					InstrumentFlight(state, feet, true);
					break;
				case "HSI":
					Cell(x, y, inner / 384.0);
					DisplayHeading(display, state);
					break;
				case "HUD":
					Cell(x, y, inner / 512.0);
					FlightRepeater(state, feet);
					break;
				case "ENG":
					if (state.m_Twin) InstrumentEngines(state, data.m_Engine.m_fIdleRpm);
					else Label(128, 128, string.Format("RPM %1", Math.Round(state.m_fRpm * 100)), WHITE, 24);
					break;
				case "ALT": InstrumentAltitude(feet); break;
				case "CLOCK": InstrumentClock(); break;
				case "STBY": InstrumentStandby(state, true); break;
				case "VSI": InstrumentClimb(state.m_vVelocity[1] * FEET * 60, 6000); break;
				case "RPM": InstrumentTwinRpm(m_PercentFace, state); break;
				case "FUEL": InstrumentDial(m_PercentFace, state.m_fFuel * 100 / Math.Max(1, data.m_Mass.m_fFuelCapacity), "FUEL %"); break;
				default:
					Label(128, 80, display.m_sPage, WHITE, 21);
					Label(128, 110, "DISPLAY SEQUENCE", GREEN, 12);
					for (int slot = 0; slot < 3; slot++)
					{
						float cx = 46 + 82 * slot;
						Frame(cx - 37, 128, 74, 30, GREEN);
						Label(cx, 143, display.m_aSequence[slot], WHITE, 13);
					}
					if (display.m_bProgram)
						Label(128, 187, "PROGRAM", AMBER, 16);
					break;
			}
			Cell(cell[0], cell[1], scale);
			for (int key = 1; key <= 20; key++)
				DisplayLegend(display, key);
		}
		m_fDisplayInk = 1;
		m_bGreenGlass = false;
		if (contrast < 0.5)
			Rect(0, 0, 512, 512, ARGB((0.5 - contrast) * 175, 85, 112, 94));
		else if (contrast > 0.5)
			Rect(0, 0, 512, 512, ARGB((contrast - 0.5) * 175, 0, 0, 0));
		if (level < 1)
			Rect(0, 0, 512, 512, ARGB((1 - level) * 255, 0, 0, 0));
	}

	protected void DisplayLegend(ISA_FC_Display d, int key)
	{
		string text = d.Legend(key, m_Station.m_iSteering);
		if (text.IsEmpty())
			return;
		float x = 30;
		float y = 76 + Math.Repeat(key - 1, 5) * 90;
		if (key > 15)
		{
			x = 512 - y;
			y = 24;
		}
		else if (key > 10)
		{
			x = 482;
			y = 512 - y;
		}
		else if (key > 5)
		{
			x = y;
			y = 488;
		}
		if (d.m_sPage == "HSI" && (key == m_Station.m_iSteering || (key == 18 && m_Station.m_bAutoSequence)))
			Frame(x - 29, y - 15, 58, 30, GREEN);
		if (d.Menu() && d.m_bProgram && (key == 6 || d.m_aSequence.Find(text) >= 0))
			Frame(x - 29, y - 15, 58, 30, AMBER);
		Label(x, y, text, GREEN, 16);
	}

	protected void CompassScale(float heading)
	{
		Rect(0, 0, 384, 384, 0xFF050607);
		for (int i = 0; i < 36; i++)
		{
			float a = (i * 10 - heading) * Math.DEG2RAD;
			float x = Math.Sin(a);
			float y = -Math.Cos(a);
			Line(192 + x * 158, 192 + y * 158, 192 + x * 171, 192 + y * 171, GREEN, 3);
			if (i % 3 == 0)
				Label(192 + x * 137, 192 + y * 137, string.Format("%1", i * 10), WHITE, 19);
		}
		Line(192, 15, 192, 42, AMBER, 5);
	}

	protected void DisplayHeading(ISA_FC_Display d, ISA_FC_State state)
	{
		ISA_FC_Avionics nav = m_Station.m_Keypad.m_Nav;
		float heading = ISA_FC_Math.Heading(state.m_vForward);
		CompassScale(heading);
		float angle = (nav.m_iHeadingBug - heading) * Math.DEG2RAD;
		Line(192 + Math.Sin(angle) * 151, 192 - Math.Cos(angle) * 151, 192 + Math.Sin(angle) * 174, 192 - Math.Cos(angle) * 174, CYAN, 7);
		float course = (nav.m_iCourse - heading) * Math.DEG2RAD;
		float x = Math.Sin(course);
		float y = -Math.Cos(course);
		Line(192 - 96 * x, 192 - 96 * y, 192 + 96 * x, 192 + 96 * y, CYAN, 2);
		Line(192 + 96 * x, 192 + 96 * y, 192 + 80 * x + 8 * y, 192 + 80 * y - 8 * x, CYAN, 3);
		Line(192 + 96 * x, 192 + 96 * y, 192 + 80 * x - 8 * y, 192 + 80 * y + 8 * x, CYAN, 3);
		Line(172, 192, 212, 192, WHITE, 4);
		Line(192, 174, 192, 213, WHITE, 4);
		Line(184, 205, 200, 205, WHITE, 3);
		float bearing = m_Station.Reference(state);
		if (bearing >= 0)
		{
			float cue = (bearing - heading) * Math.DEG2RAD;
			float sx = Math.Sin(cue);
			float sy = -Math.Cos(cue);
			Line(192 + 118 * sx, 192 + 118 * sy, 192 + 105 * sx - 7 * sy, 192 + 105 * sy + 7 * sx, GREEN, 4);
			Line(192 + 118 * sx, 192 + 118 * sy, 192 + 105 * sx + 7 * sy, 192 + 105 * sy - 7 * sx, GREEN, 4);
		}
		if (m_Station.m_iSteering == 8)
		{
			vector ground = state.m_vVelocity;
			ground[1] = 0;
			if (ground.LengthSq() > 1)
			{
				float track = (ISA_FC_Math.Heading(ground) - heading) * Math.DEG2RAD;
				Frame(186 + Math.Sin(track) * 150, 186 - Math.Cos(track) * 150, 12, 12, WHITE);
			}
		}
		if (m_Station.HasPoint())
		{
			vector mark = d.Waypoint(nav.m_aPoints[nav.m_iPoint] - state.m_vPosition, heading);
			int colour = GREEN;
			if (mark[2] > d.RangeNm()) colour = AMBER;
			Frame(185 + mark[0], 185 + mark[1], 14, 14, colour);
			Label(47, 357, string.Format("WP %1", nav.m_iPoint), colour, 16);
			Label(47, 376, string.Format("%1 NM", Math.Round(mark[2])), colour, 15);
		}
		Label(337, 365, string.Format("%1 NM", d.RangeNm()), GREEN, 16);
		Label(48, 18, "HDG " + nav.m_iHeadingBug.ToString(3), CYAN, 16);
		Label(336, 18, "CRS " + nav.m_iCourse.ToString(3), CYAN, 16);
	}

	protected void FlightKeypad(ISA_FC_State state, ISA_FC_FlightKeypad pad)
	{
		m_fDisplayInk = pad.m_iBrightness * 0.1;
		int elapsed = Math.Floor(m_Station.Timer(ISA_FC_Sensor.Now()));
		if (pad.m_bSummary)
		{
			ISA_FC_Avionics nav = pad.m_Nav;
			vector delta = nav.m_aPoints[nav.m_iPoint] - state.m_vPosition;
			delta[1] = 0;
			float ground = Math.Sqrt(state.m_vVelocity[0] * state.m_vVelocity[0] + state.m_vVelocity[2] * state.m_vVelocity[2]);
			Label(256, 54, string.Format("WPT %1   %2 NM", nav.m_iPoint, Math.Round(delta.Length() / 1852)), WHITE, 31);
			int eta = Math.Round(delta.Length() / Math.Max(ground, 0.1));
			string timeName = "ETE";
			if (pad.m_bArrival)
			{
				timeName = "ETA";
				eta = (eta + ISA_FC_Math.TimeOfDay()) % 86400;
			}
			string timeText = "--";
			if (ground > 0.5 && nav.m_aPoints[nav.m_iPoint] != vector.Zero)
			{
				int hours = eta / 3600;
				int minutes = (eta / 60) % 60;
				timeText = string.Format("%1:%2", hours.ToString(2), minutes.ToString(2));
			}
			Label(256, 152, timeName + "   " + timeText, GREEN, 30);
			Label(256, 248, string.Format("GS %1 KT", Math.Round(ground * KNOTS)), GREEN, 28);
			if (pad.m_iSpeed == 1)
				Label(256, 348, string.Format("IAS %1 KT", Math.Round(state.m_fIndicated * KNOTS)), WHITE, 27);
			if (pad.m_iSpeed == 2)
				Label(256, 348, string.Format("TAS %1 KT", Math.Round(state.m_fSpeed * KNOTS)), WHITE, 27);
			Label(256, 452, pad.Value(9, elapsed), AMBER, 25);
		}
		else
		{
			array<string> names = {"HDG", "CRS", "BARO", "FUEL", "WPT", "COM1", "COM2", "ILS", "TMR", "ENT"};
			for (int i = 0; i < 10; i++)
			{
				float x = 0;
				if (i > 4) x = 256;
				float y = 53 + Math.Repeat(i, 5) * 101;
				if (i == pad.m_iField) Frame(x + 5, y - 39, 246, 78, GREEN);
				Label(x + 13, y, names[i], GREEN, 22, 0);
				int ink = WHITE;
				if (i == 9 && pad.m_bError) ink = AMBER;
				Label(x + 241, y, pad.Value(i, elapsed), ink, 26, 1);
			}
		}
		if (m_fDisplayInk < 1) Rect(0, 0, 512, 512, ARGB((1 - m_fDisplayInk) * 255, 0, 0, 0));
		m_fDisplayInk = 1;
	}

	protected void FlightRepeater(ISA_FC_State state, float feet)
	{
		float bank = Math.Atan2(-state.m_vRight[1], state.m_vUp[1]);
		float dy = Math.Clamp(Math.Asin(Math.Clamp(state.m_vForward[1], -1, 1)) * Math.RAD2DEG * 4, -150, 150);
		float a = Math.Cos(bank);
		float b = Math.Sin(bank);
		Line(256 - 159 * a + dy * b, 256 + 159 * b + dy * a, 256 + 159 * a + dy * b, 256 - 159 * b + dy * a, GREEN, 3);
		Line(202, 256, 240, 256, GREEN, 5);
		Line(272, 256, 310, 256, GREEN, 5);
		Label(256, 43, string.Format("HDG %1", Math.Repeat(Math.Round(ISA_FC_Math.Heading(state.m_vForward)), 360)), GREEN, 26);
		Label(78, 151, string.Format("%1 KT", Math.Round(state.m_fIndicated * KNOTS)), GREEN, 24);
		Label(425, 151, string.Format("%1 FT", Math.Round(feet)), GREEN, 24);
		Label(256, 462, string.Format("V/S %1 FPM", Math.Round(state.m_vVelocity[1] * FEET * 60)), GREEN, 22);
	}

	protected void InstrumentPressure(string side, float y, float pressure, float x = 128)
	{
		int ink = AMBER;
		if (pressure > 1200)
			ink = GREEN;
		if (x == 128)
			Label(x, y, string.Format("%1  %2", side, Math.Round(pressure)), ink, 34);
		else
		{
			Label(x, y - 38, side, WHITE, 28);
			Label(x, y, string.Format("%1", Math.Round(pressure)), ink, 32);
		}
	}

	protected void EngineColumn(ISA_FC_State side, float x, float idle)
	{
		string mode = "OFF";
		if (side.m_eEngine == ISA_FC_EEngineState.STARTING)
			mode = "START";
		else if (side.m_eEngine == ISA_FC_EEngineState.RUNNING)
			mode = "RUN";
		Label(x, 16, mode, WHITE, 16);
		Label(x, 48, string.Format("%1", Math.Round(100 * side.m_fRpm)), WHITE, 19);
		Label(x, 82, string.Format("%1", Math.Round(15 + 760 * side.m_fRpm * side.m_fRpm + 90 * side.m_fAfterburner)), WHITE, 19);
		Label(x, 116, string.Format("%1", Math.Round(100 * ISA_FC_Engine.Nozzle(side, idle))), WHITE, 19);
		Label(x, 150, string.Format("%1", Math.Round(3600 * side.m_fFuelRate)), WHITE, 18);
		Label(x, 184, string.Format("%1", Math.Round(65 * ISA_FC_Math.Share(side.m_fRpm, 0.05, 1))), WHITE, 19);
	}

	protected void InstrumentEngines(ISA_FC_State state, float idle)
	{
		EngineColumn(state.m_Twin.m_Left, 41, idle);
		EngineColumn(state.m_Twin.m_Right, 215, idle);
		Label(128, 16, "L    R", GREEN, 16);
		Label(128, 48, "RPM", GREEN, 17);
		Label(128, 82, "TEMP", GREEN, 17);
		Label(128, 116, "NOZ", GREEN, 17);
		Label(128, 150, "KG/H", GREEN, 17);
		Label(128, 184, "OIL", GREEN, 17);
		Line(15, 205, 241, 205, GREEN, 1);
		Label(128, 230, string.Format("FUEL %1 KG", Math.Round(state.m_fFuel)), WHITE, 18);
	}

	protected void InstrumentFlight(ISA_FC_State state, float feet, bool roundDial = false, bool metric = false)
	{
		float bank = Math.Atan2(-state.m_vRight[1], state.m_vUp[1]);
		float pitch = Math.Asin(Math.Clamp(state.m_vForward[1], -1, 1)) * Math.RAD2DEG;
		float c = Math.Cos(bank);
		float s = Math.Sin(bank);
		float horizon = pitch * 6;
		if (roundDial)
		{
			// The moving globe uses the same centre and bank as the pitch ladder.
			int skyInk = 0xFF292A83;
			int earthInk = 0xFFF6AE51;
			if (m_bGreenGlass)
			{
				skyInk = 0xFF0B5120;
				earthInk = 0xFF42D458;
			}
			for (int row = -23; row <= 23; row++)
			{
				float offset = row * 6.5;
				float half = Math.Sqrt(155 * 155 - offset * offset);
				float cx = 256 + s * offset;
				float cy = 256 + c * offset;
				int ink = skyInk;
				if (offset >= horizon) ink = earthInk;
				Line(cx - c * half, cy + s * half, cx + c * half, cy - s * half, ink, 7);
			}
		}
		else
		{
			Rect(0, 0, 512, 512, 0xFF031A08);
			Sky(0, 0, 512, 256 + s * horizon, 256 + c * horizon, -s, -c, 0xFF08601B);
		}
		for (int mark = -90; mark <= 90; mark += 5)
		{
			float dy = (pitch - mark) * 6;
			if (Math.AbsFloat(dy) > 142)
				continue;
			float x = 256 + s * dy;
			float y = 256 + c * dy;
			float span = 36;
			if (mark % 10 == 0)
				span = 73;
			if (mark == 0)
				span = 154;
			Line(x - c * span, y + s * span, x + c * span, y - s * span, GREEN, 4);
			if (mark % 10 == 0 && mark != 0)
				Label(x + c * 98, y - s * 98, string.Format("%1", mark), GREEN, 22);
		}
		Line(183, 256, 235, 256, WHITE, 6);
		Line(277, 256, 329, 256, WHITE, 6);
		Line(256, 247, 256, 265, WHITE, 6);
		if (metric)
		{
			Label(79, 36, string.Format("%1 KM/H", Math.Round(state.m_fIndicated * 3.6)), WHITE, 21);
			Label(428, 36, string.Format("%1 M", Math.Round(feet / FEET)), WHITE, 23);
		}
		else
		{
			Label(79, 36, string.Format("%1 KT", Math.Round(state.m_fIndicated * KNOTS)), WHITE, 23);
			Label(428, 36, string.Format("%1 FT", Math.Round(feet)), WHITE, 23);
		}
		Label(256, 36, string.Format("HDG %1", Math.Repeat(Math.Round(ISA_FC_Math.Heading(state.m_vForward)), 360)), GREEN, 32);
		Label(256, 461, string.Format("GEAR %1   FLAP %2", Math.Round(state.m_fGear * 100), Math.Round(state.m_fFlaps * 100)), GREEN, 26);
	}

	// One revolution per range. The inner scale is uncovered only after crossover.
	protected void InstrumentAirspeed(ISA_FC_InstrumentData face, float knots)
	{
		float limit = face.m_fCrossover;
		if (limit <= 0 || limit >= face.m_fHigh)
		{
			InstrumentDial(face, knots, "KIAS");
			return;
		}
		Rect(0, 0, 256, 256, 0xFF080D10);
		bool inner = knots >= limit;
		int divisions = Math.ClampInt(face.m_iDivisions, 2, 16);
		for (int i = 0; i < divisions * 4; i++)
		{
			string mark = "";
			if (i % 4 == 0 && !inner)
				mark = string.Format("%1", Math.Round(limit * i / (divisions * 4.0)));
			InstrumentTick(360.0 * i / (divisions * 4), i % 4 == 0, mark);
		}
		float share = knots / limit;
		if (inner)
		{
			share = (knots - limit) / (face.m_fHigh - limit);
			int count = Math.ClampInt(Math.Round((face.m_fHigh - limit) / 50), 2, 16);
			for (int j = 0; j < count; j++)
			{
				float fraction = j / (1.0 * count);
				float angle = Math.PI2 * fraction;
				float dx = Math.Sin(angle);
				float dy = -Math.Cos(angle);
				Line(128 + dx * 87, 128 + dy * 87, 128 + dx * 96, 128 + dy * 96, CYAN, 3);
				Label(128 + dx * 72, 128 + dy * 72, string.Format("%1", Math.Round(Math.Lerp(limit, face.m_fHigh, fraction))), CYAN, 14);
			}
		}
		InstrumentPointer(360 * Math.Clamp(share, 0, 1));
		Label(128, 154, string.Format("%1", Math.Round(knots)), GREEN, 25);
		Label(128, 176, "KIAS", WHITE, 14);
	}

	protected void InstrumentTape(ISA_FC_InstrumentData face, float degrees)
	{
		Rect(0, 0, 256, 256, 0xFF080D10);
		float limit = Math.Clamp(face.m_fScale, 1, 100);
		float units = ISA_FC_Math.Share(degrees, face.m_fLow, face.m_fHigh) * limit;
		Rect(78, 38, 72, 180, 0xFF27302A);
		for (int tick = Math.MaxInt(0, Math.Floor(units) - 5); tick <= Math.Min(limit, units + 5); tick++)
		{
			float y = 128 + (units - tick) * 16;
			if (tick % 5 == 0)
			{
				Line(116, y, 148, y, WHITE, 3);
				Label(99, y, string.Format("%1", tick), WHITE, 19);
			}
			else
				Line(130, y, 148, y, WHITE, 2);
		}
		for (int i = 0; i < 3; i++)
		{
			float mark = face.m_vMarks[i];
			float at = 128 + (units - mark) * 16;
			if (mark > 0 && at >= 44 && at <= 212)
				Line(151, at, 165, at, CYAN, 4);
		}
		float index = 128 + (units - face.m_fReference) * 16;
		if (face.m_fReference > 0 && index >= 44 && index <= 212)
			Line(121, index, 165, index, GREEN, 5);
		Line(180, 117, 153, 128, AMBER, 5);
		Line(180, 139, 153, 128, AMBER, 5);
		Label(128, 23, face.m_sCaption, WHITE, 18);
		Label(128, 232, string.Format("%1", Math.Round(units * 10) * 0.1), GREEN, 19);
	}

	protected void InstrumentSweep(ISA_FC_InstrumentData face, ISA_FC_State state, ISA_FC_AeroData aero)
	{
		Rect(0, 0, 256, 256, 0xFF080D10);
		if (!aero.m_bVariableSweep)
			return;
		float demand = state.SweepDemand(aero);
		float angle = Math.Lerp(face.m_fLow, face.m_fHigh, state.m_fSweep);
		string mode = "SWEEP AUTO";
		if (state.ManualSweep()) mode = "SWEEP MAN";
		Label(128, 36, mode, WHITE, 17);
		Label(128, 208, string.Format("%1 DEG", Math.Round(angle)), GREEN, 22);
		float range = face.m_fHigh - face.m_fLow;
		if (range <= 0)
			return;
		float interval = Math.Max(face.m_fScale, range / 10);
		int count = Math.Ceil(range / interval);
		for (int i = 0; i <= count; i++)
		{
			float k = Math.Min(1, i * interval / range);
			float y = 179 - 114 * k;
			Line(107, y, 149, y, WHITE, 2);
			Label(83, y, string.Format("%1", Math.Round(Math.Lerp(face.m_fLow, face.m_fHigh, k))), WHITE, 16);
		}
		Rect(114, 179 - demand * 114, 10, 3 + demand * 114, CYAN);
		Rect(134, 179 - state.m_fSweep * 114, 10, 3 + state.m_fSweep * 114, GREEN);
		Label(178, 86, "CMD", CYAN, 15);
		Label(178, 153, "ACT", GREEN, 15);
	}

	// The measured lateral acceleration includes gravity in the aircraft frame.
	protected float m_fBallSample = -1;
	protected vector m_vBallVelocity;
	protected float m_fBall;
	protected void InstrumentTurn(ISA_FC_State state, float degreesPerMark)
	{
		Rect(0, 0, 256, 256, 0xFF080D10);
		float right = state.m_vRight[1];
		float up = state.m_vUp[1];
		float rate = (state.m_fYawRate * up - state.m_fPitchRate * right) / Math.Max(0.01, up * up + right * right);
		float turn = Math.Clamp(rate * Math.RAD2DEG / Math.Max(0.1, degreesPerMark), -2, 2);
		for (int i = -2; i <= 2; i++)
		{
			float mark = i * 0.43;
			Line(128 + Math.Sin(mark) * 80, 138 - Math.Cos(mark) * 80, 128 + Math.Sin(mark) * 96, 138 - Math.Cos(mark) * 96, WHITE, 5);
		}
		Label(51, 111, "L", WHITE, 24);
		Label(205, 111, "R", WHITE, 24);
		Line(128, 138, 128 + Math.Sin(turn * 0.43) * 90, 138 - Math.Cos(turn * 0.43) * 90, AMBER, 6);
		float now = GetGame().GetWorld().GetWorldTime() * 0.001;
		float dt = now - m_fBallSample;
		if (m_fBallSample < 0 || dt > 0.5 || dt < 0)
		{
			m_fBall = 0;
			m_vBallVelocity = state.m_vVelocity;
			m_fBallSample = now;
		}
		else if (dt >= 0.05)
		{
			float lateral = vector.Dot((state.m_vVelocity - m_vBallVelocity) / dt, state.m_vRight) / ISA_FC_Math.GRAVITY;
			m_fBall = ISA_FC_Math.Lag(m_fBall, Math.Clamp((-right - lateral) * 4, -1, 1), 0.24, dt);
			m_vBallVelocity = state.m_vVelocity;
			m_fBallSample = now;
		}
		Rect(54, 154, 148, 32, WHITE);
		Line(111, 154, 111, 186, BACK, 3);
		Line(145, 154, 145, 186, BACK, 3);
		float x = 128 + m_fBall * 59;
		Line(x - 9, 170, x + 9, 170, BACK, 22);
		Line(x - 12, 170, x + 12, 170, BACK, 14);
		Label(128, 209, string.Format("%1 MIN", Math.Round(6 / Math.Max(0.1, degreesPerMark))), WHITE, 17);
	}

	protected void InstrumentStandby(ISA_FC_State state, bool powered)
	{
		Rect(0, 0, 256, 256, 0xFF080D10);
		float pitch = Math.Asin(Math.Clamp(state.m_vForward[1], -1, 1)) * Math.RAD2DEG;
		float bank = Math.Atan2(-state.m_vRight[1], state.m_vUp[1]);
		ISA_FC_Avionics localNav = m_Avionics;
		if (!localNav && m_Station)
			localNav = m_Station.m_Keypad.m_Nav;
		if (localNav)
		{
			pitch += localNav.m_iStandbyTrim * 0.5;
			if (localNav.m_bStandbyCaged)
				powered = false;
		}
		if (!powered)
		{
			pitch = 0;
			bank = 0;
		}
		float c = Math.Cos(bank);
		float s = Math.Sin(bank);
		// Rotate the horizon within a circular aperture, including at inverted attitudes.
		for (int row = -96; row <= 96; row += 6)
		{
			float half = Math.Sqrt(10000 - row * row);
			int colour = 0xFF285577;
			if (row > pitch * 3)
				colour = 0xFF814A2E;
			float x = 128 + s * row;
			float y = 128 + c * row;
			Line(x - c * half, y + s * half, x + c * half, y - s * half, colour, 7);
		}
		for (int mark = -90; mark <= 90; mark += 10)
		{
			float dy = (pitch - mark) * 3;
			if (Math.AbsFloat(dy) >= 92)
				continue;
			float span = 22;
			if (mark == 0)
				span = Math.Sqrt(10000 - dy * dy);
			float cx = 128 + s * dy;
			float cy = 128 + c * dy;
			Line(cx - c * span, cy + s * span, cx + c * span, cy - s * span, WHITE, 3);
		}
		for (int i = -3; i <= 3; i++)
		{
			float roll = i * 30 * Math.DEG2RAD;
			Line(128 + Math.Sin(roll) * 104, 128 - Math.Cos(roll) * 104, 128 + Math.Sin(roll) * 119, 128 - Math.Cos(roll) * 119, WHITE, 4);
		}
		Line(128 - s * 87, 128 - c * 87, 128 - s * 105, 128 - c * 105, AMBER, 7);
		Line(61, 128, 110, 128, AMBER, 6);
		Line(146, 128, 195, 128, AMBER, 6);
		Rect(124, 124, 8, 8, AMBER);
		if (!powered)
		{
			Rect(42, 69, 61, 27, BACK);
			Label(72, 82, "OFF", AMBER, 21);
		}
	}

	protected void InstrumentClock()
	{
		Rect(0, 0, 256, 256, 0xFF080D10);
		int seconds = ISA_FC_Math.TimeOfDay();
		for (int i = 1; i <= 12; i++)
			InstrumentTick(i * 30, true, string.Format("%1", i));
		ClockHand(seconds / 43200.0, 55, 9, WHITE);
		ClockHand(seconds / 3600.0, 91, 6, WHITE);
		ClockHand(seconds / 60.0, 108, 3, AMBER);
		if (m_Station && m_Station.m_iTimer != 0)
		{
			int timer = Math.Floor(m_Station.Timer(ISA_FC_Sensor.Now()));
			Rect(65, 148, 126, 34, BACK);
			int minutes = timer / 60;
			int secondsHeld = timer % 60;
			Label(128, 165, string.Format("%1:%2", minutes.ToString(2), secondsHeld.ToString(2)), CYAN, 24);
		}
	}

	protected void ClockHand(float turns, float length, float width, int colour)
	{
		float angle = turns * Math.PI2;
		Line(128, 128, 128 + Math.Sin(angle) * length, 128 - Math.Cos(angle) * length, colour, width);
	}

	// All angles on the instrument faces increase clockwise from twelve o'clock.
	protected void InstrumentTick(float angle, bool major, string caption = "")
	{
		float dx = Math.Sin(angle * Math.DEG2RAD);
		float dy = -Math.Cos(angle * Math.DEG2RAD);
		float inner = 110;
		if (major)
			inner = 99;
		Line(128 + dx * inner, 128 + dy * inner, 128 + dx * 117, 128 + dy * 117, WHITE, 3);
		if (caption != "")
			Label(128 + dx * 82, 128 + dy * 82, caption, WHITE, 18);
	}

	protected void InstrumentPointer(float angle)
	{
		float dx = Math.Sin(angle * Math.DEG2RAD);
		float dy = -Math.Cos(angle * Math.DEG2RAD);
		Line(128 - dx * 13, 128 - dy * 13, 128 + dx * 68, 128 + dy * 68, AMBER, 7);
		Line(128 + dx * 68, 128 + dy * 68, 128 + dx * 101, 128 + dy * 101, AMBER, 3);
		Rect(122, 122, 12, 12, WHITE);
		Rect(125, 125, 6, 6, FRAME);
	}

	protected void InstrumentDial(ISA_FC_InstrumentData face, float value, string units, bool tenths = false)
	{
		Rect(0, 0, 256, 256, 0xFF080D10);
		float low = face.m_fLow;
		float high = face.m_fHigh;
		float scale = Math.Max(0.001, face.m_fScale);
		int divisions = Math.ClampInt(face.m_iDivisions, 1, 16);
		if (high <= low)
			return;
		for (int tick = 0; tick <= divisions * 4; tick++)
		{
			float share = tick / (divisions * 4.0);
			string mark = "";
			if (tick % 4 == 0)
				mark = string.Format("%1", Math.Round(Math.Lerp(low, high, share) / scale));
			InstrumentTick(-135 + 270 * share, tick % 4 == 0, mark);
		}
		if (face.m_sPage == "LOAD" && m_Station && m_Station.m_bLoadSample)
		{
			for (int markIndex = 0; markIndex < 2; markIndex++)
			{
				float peak = m_Station.m_fLowG;
				if (markIndex == 1) peak = m_Station.m_fHighG;
				float angle = (-135 + 270 * Math.Clamp((peak - low) / (high - low), 0, 1)) * Math.DEG2RAD;
				Line(128 + Math.Sin(angle) * 95, 128 - Math.Cos(angle) * 95,
					128 + Math.Sin(angle) * 109, 128 - Math.Cos(angle) * 109, AMBER, 4);
			}
		}
		InstrumentPointer(-135 + 270 * Math.Clamp((value - low) / (high - low), 0, 1));
		float reading = Math.Round(value);
		if (tenths)
			reading = Math.Round(value * 10) * 0.1;
		Label(128, 174, string.Format("%1", reading), GREEN, 29);
		if (!face.m_sCaption.IsEmpty())
			units = face.m_sCaption;
		Label(128, 218, units, WHITE, 18);
	}

	protected void InstrumentTwinRpm(ISA_FC_InstrumentData face, ISA_FC_State state)
	{
		if (!state.m_Twin)
		{
			InstrumentDial(face, state.m_fRpm * 100, "RPM %");
			return;
		}
		Rect(0, 0, 256, 256, 0xFF080D10);
		Label(128, 34, "RPM %", WHITE, 22);
		for (int i = 0; i <= 5; i++)
		{
			float y = 174 - 24 * i;
			Line(89, y, 100, y, WHITE, 2);
			Line(156, y, 167, y, WHITE, 2);
			Label(128, y, (20 * i).ToString(), WHITE, 15);
		}
		RpmColumn(68, "L", state.m_Twin.m_Left.m_fRpm);
		RpmColumn(188, "R", state.m_Twin.m_Right.m_fRpm);
	}

	protected void RpmColumn(float x, string side, float rpm)
	{
		float length = 120 * Math.Clamp(rpm, 0, 1);
		Frame(x - 15, 53, 30, 122, WHITE);
		if (length > 0)
			Rect(x - 13, 174 - length, 26, length, GREEN);
		Label(x, 197, string.Format("%1 %2", side, Math.Round(rpm * 100)), CYAN, 20);
	}

	protected void InstrumentAltitude(float feet)
	{
		Rect(0, 0, 256, 256, 0xFF080D10);
		for (int tick = 0; tick < 50; tick++)
		{
			string mark = "";
			if (tick % 5 == 0)
				mark = string.Format("%1", tick / 5);
			InstrumentTick(tick * 7.2, tick % 5 == 0, mark);
		}
		int pressure = PanelPressure();
		// Continuous through both zero and each 1,000 ft rollover, including negative elevations.
		float remainder = feet - Math.Floor(feet / 1000) * 1000;
		InstrumentPointer(remainder * 0.36);
		Label(128, 72, "FT x100", WHITE, 15);
		string decimals = string.Format("%1", pressure % 100);
		if (pressure % 100 < 10)
			decimals = "0" + decimals;
		Label(128, 95, string.Format("%1.%2", pressure / 100, decimals), CYAN, 18);
		int rounded = Math.Round(feet);
		string digits = string.Format("%1", Math.AbsInt(rounded));
		while (digits.Length() < 5)
			digits = "0" + digits;
		if (rounded < 0)
			digits = "-" + digits;
		Rect(76, 153, 104, 31, 0xFF010305);
		Label(128, 168, digits, GREEN, 26);
	}

	protected void InstrumentClimb(float fpm, float limit)
	{
		Rect(0, 0, 256, 256, 0xFF080D10);
		int steps = Math.ClampInt(Math.Round(limit / 1000), 1, 10);
		for (int tick = -2 * steps; tick <= 2 * steps; tick++)
		{
			string mark = "";
			if (tick % 2 == 0)
				mark = string.Format("%1", Math.AbsInt(tick / 2));
			InstrumentTick(-90 + tick * 67.5 / steps, tick % 2 == 0, mark);
		}
		InstrumentPointer(-90 + 135 * Math.Clamp(fpm / (steps * 1000.0), -1, 1));
		Label(131, 81, "UP", WHITE, 18);
		Label(131, 174, "DN", WHITE, 18);
		Label(188, 108, "x1000", CYAN, 15);
		Label(188, 133, string.Format("%1", Math.Round(fpm)), GREEN, 21);
		Label(188, 155, "FT/MIN", WHITE, 14);
	}

	protected string FlightSpeed(ISA_FC_State state)
	{
		float speed = Math.Sqrt(state.m_vVelocity[0] * state.m_vVelocity[0] + state.m_vVelocity[2] * state.m_vVelocity[2]);
		string source = "GS";
		if (m_Station.m_bIndicated)
		{
			speed = state.m_fIndicated;
			source = "IAS";
		}
		if (m_Station.m_bMetric) return string.Format("%1 %2 KM/H", source, Math.Round(speed * 3.6));
		return string.Format("%1 %2 KT", source, Math.Round(speed * KNOTS));
	}

	protected void FlightReadouts(ISA_FC_State state, float feet)
	{
		Rect(0, 0, 384, 384, 0xFF031A08);
		Label(192, 48, "FLIGHT DATA", GREEN, 21);
		Line(90, 69, 294, 69, GREEN, 2);
		Label(192, 91, FlightSpeed(state), WHITE, 19);
		float mass = 2.20462;
		string unit = "LB";
		if (m_Station.m_bMetric)
		{
			mass = 1;
			unit = "KG";
			Label(192, 118, string.Format("ALT %1 M", Math.Round(feet / FEET)), WHITE, 19);
			Label(192, 145, string.Format("V/S %1 M/S", Math.Round(state.m_vVelocity[1] * 10) * 0.1), GREEN, 18);
		}
		else
		{
			Label(192, 118, string.Format("ALT %1 FT", Math.Round(feet)), WHITE, 19);
			Label(192, 145, string.Format("V/S %1 FT/MIN", Math.Round(state.m_vVelocity[1] * FEET * 60)), GREEN, 18);
		}
		Label(192, 172, string.Format("AOA %1 DEG", Math.Round(state.m_fAlpha * Math.RAD2DEG * 10) * 0.1), GREEN, 18);
		if (m_Station.m_bCompact) return;
		Label(192, 199, string.Format("G %1  LO %2  HI %3", Math.Round(state.m_fLoad * 10) * 0.1,
			Math.Round(m_Station.m_fLowG * 10) * 0.1, Math.Round(m_Station.m_fHighG * 10) * 0.1), GREEN, 16);
		Line(59, 216, 325, 216, GREEN, 2);
		Label(192, 235, string.Format("FUEL %1 %2", Math.Round(state.m_fFuel * mass), unit), WHITE, 18);
		Label(192, 260, string.Format("FLOW %1 %2/H", Math.Round(state.m_fFuelRate * mass * 3600), unit), GREEN, 17);
		if (state.m_Twin)
			Label(192, 283, string.Format("L %1  R %2", Math.Round(state.m_Twin.m_Left.m_fFuelRate * mass * 3600),
				Math.Round(state.m_Twin.m_Right.m_fFuelRate * mass * 3600)), GREEN, 17);
		string endurance = "ENDUR ---";
		if (state.m_fFuelRate > 0.001) endurance = string.Format("ENDUR %1 MIN", Math.Round(state.m_fFuel / state.m_fFuelRate / 60));
		Label(192, 309, endurance, GREEN, 16);
	}

	protected void InstrumentCompass(ISA_FC_State state, ISA_FC_InstrumentData face, bool variableSweep)
	{
		float heading = ISA_FC_Math.Heading(state.m_vForward);
		CompassScale(heading);
		if (face.m_sPage == "HEADING")
		{
			Label(192, 192, string.Format("%1", Math.Repeat(Math.Round(heading), 360)), WHITE, 52);
			return;
		}
		Label(192, 128, string.Format("HDG %1", Math.Repeat(Math.Round(heading), 360)), GREEN, 27);
		if (face.m_bFixedFormat && m_Station)
		{
			float bug = (m_Station.m_iRefHeading - heading) * Math.DEG2RAD;
			float course = (m_Station.m_iRefCourse - heading) * Math.DEG2RAD;
			Line(192 + Math.Sin(bug) * 151, 192 - Math.Cos(bug) * 151, 192 + Math.Sin(bug) * 174, 192 - Math.Cos(bug) * 174, CYAN, 7);
			Line(192 + Math.Sin(course) * 112, 192 - Math.Cos(course) * 112, 192 + Math.Sin(course) * 145, 192 - Math.Cos(course) * 145, WHITE, 4);
			Label(192, 101, string.Format("REF %1   CRS %2", m_Station.m_iRefHeading.ToString(3), m_Station.m_iRefCourse.ToString(3)), CYAN, 16);
			Label(192, 166, FlightSpeed(state), GREEN, 21);
			if (m_Station.m_bCompact) return;
			if (m_Station.m_bMetric) Label(192, 201, string.Format("FUEL %1 KG", Math.Round(state.m_fFuel)), WHITE, 20);
			else Label(192, 201, string.Format("FUEL %1 LB", Math.Round(state.m_fFuel * 2.20462)), WHITE, 20);
		}
		else
		{
			float ground = Math.Sqrt(state.m_vVelocity[0] * state.m_vVelocity[0] + state.m_vVelocity[2] * state.m_vVelocity[2]);
			Label(192, 166, string.Format("GS %1 KT", Math.Round(ground * KNOTS)), GREEN, 21);
			Label(192, 201, string.Format("FUEL %1 KG", Math.Round(state.m_fFuel)), WHITE, 20);
		}
		if (state.m_Twin)
			Label(192, 235, string.Format("RPM L%1 R%2", Math.Round(state.m_Twin.m_Left.m_fRpm * 100), Math.Round(state.m_Twin.m_Right.m_fRpm * 100)), WHITE, 19);
		else
			Label(192, 235, string.Format("RPM %1", Math.Round(state.m_fRpm * 100)), WHITE, 20);
		if (variableSweep)
		{
			float angle = Math.Lerp(face.m_fLow, face.m_fHigh, state.m_fSweep);
			string units = face.m_sCaption;
			if (units.IsEmpty())
				units = "%";
			Label(192, 267, string.Format("SWEEP %1 %2", Math.Round(angle), units), WHITE, 17);
		}
	}

	protected void InstrumentKnob(string caption, float degrees)
	{
		for (int i = 0; i < 12; i++)
		{
			float angle = i * Math.PI2 / 12;
			float x = Math.Sin(angle);
			float y = Math.Cos(angle);
			Line(32 + x * 25, 32 + y * 25, 32 + x * 30, 32 + y * 30, WHITE, 2);
		}
		float dx = Math.Sin(degrees * Math.DEG2RAD);
		float dy = -Math.Cos(degrees * Math.DEG2RAD);
		Line(32 + dx * 18, 32 + dy * 18, 32 + dx * 29, 32 + dy * 29, AMBER, 5);
		Label(32, 32, caption, WHITE, 11);
	}

	protected void InstrumentKey(ISA_FC_SwitchData key, ISA_FC_State state, ISA_FC_Inputs inputs)
	{
		vector cell = key.m_vKeyCell;
		Cell(cell[0], cell[1], cell[2] / 64.0);
		Rect(0, 0, 64, 64, 0xFF090C0F);
		bool active;
		int lights = inputs.m_iLights;
		switch (key.m_sId)
		{
			case "FC_BARO":
				float baroAngle = 0;
				if (m_Avionics)
					baroAngle = (m_Avionics.m_iBaro - 2992) * 12;
				InstrumentKnob(key.m_sKeyLabel, baroAngle);
				return;
			case "FC_STBY_TRIM":
				float trimAngle = 0;
				if (m_Avionics)
					trimAngle = m_Avionics.m_iStandbyTrim * 7;
				InstrumentKnob(key.m_sKeyLabel, trimAngle);
				return;
			case "FC_STBY_CAGE": active = m_Avionics && m_Avionics.m_bStandbyCaged; break;
			case "GEAR": active = state.m_fGear >= 0.99; break;
			case "HOOK": active = inputs.m_bHook; break;
			case "PARKING": active = inputs.m_bParkingBrake; break;
			case "FC_FLAPS": active = inputs.m_iFlaps > 0; break;
			case "SPD_BRK": active = inputs.m_bAirbrake; break;
			case "FC_CANOPY": active = inputs.m_bCanopy; break;
			case "FC_ENGINE": active = state.m_eEngine != ISA_FC_EEngineState.OFF; break;
			case "FC_ENGINE_L": active = state.m_Twin && state.m_Twin.m_Left.m_eEngine != ISA_FC_EEngineState.OFF; break;
			case "FC_ENGINE_R": active = state.m_Twin && state.m_Twin.m_Right.m_eEngine != ISA_FC_EEngineState.OFF; break;
			case "MAIN_PWR": active = m_Avionics && m_Avionics.m_bBattery; break;
			case "AP_OFF": active = m_Avionics && m_Avionics.PitchAp(null) == 1; break;
			case "AP_ATT": active = m_Avionics && m_Avionics.PitchAp(null) == 0; break;
			case "AP_ALT": active = m_Avionics && m_Avionics.PitchAp(null) == 2; break;
			case "LIGHTS": active = (lights & (ISA_FC_Lights.LANDING | ISA_FC_Lights.TAXI)) != 0; break;
			case "ANTI_COLL": active = (lights & ISA_FC_Lights.BEACON) != 0; break;
			case "FORM": active = (lights & ISA_FC_Lights.FORMATION) != 0; break;
			case "FLASH": active = (lights & ISA_FC_Lights.FLASH) != 0; break;
			case "MFD": active = m_Avionics && m_Avionics.m_bMfdPower; break;
		}
		int ink = WHITE;
		if (active)
			ink = GREEN;
		Frame(2, 2, 60, 60, ink);
		int split = key.m_sKeyLabel.IndexOf("|");
		if (split > 0)
		{
			Label(32, 21, key.m_sKeyLabel.Substring(0, split), ink, 14);
			Label(32, 41, key.m_sKeyLabel.Substring(split + 1, key.m_sKeyLabel.Length() - split - 1), ink, 14);
		}
		else
			Label(32, 30, key.m_sKeyLabel, ink, 14);
		if (active)
			Line(17, 51, 47, 51, ink, 4);
	}

	protected void FinishCockpit()
	{
		m_bCockpitTarget = false;
		if (m_wVideo && m_bVideo && !m_bShowVideo)
		{
			m_wVideo.SetVisible(false);
			m_bVideo = false;
		}
		if (m_wInset && m_bInset && !m_bShowInset)
		{
			m_wInset.SetVisible(false);
			m_bInset = false;
		}
		m_Labels.Finish();
		CanvasWidget.Cast(m_wCanvas).SetDrawCommands(m_aCommands);
	}

	protected int Master(ISA_FC_FireControl weapons)
	{
		if (!weapons)
			return 0;
		return Math.ClampInt(weapons.Master(), 0, 4);
	}

	protected int Slot(int side, int master, int number)
	{
		return master * 6 + side * 3 + number;
	}

	//! What a display shows: the format of its selected button, as far as the aircraft has it
	protected int Shown(int side, ISA_FC_FireControl weapons)
	{
		int master = Master(weapons);
		int page = m_aSlots[Slot(side, master, m_aSlot[master * 2 + side])];
		if (!weapons)
		{
			if (page == PAGE_HSD || page == PAGE_ENG || page == PAGE_SYS || page == PAGE_BLANK || page == PAGE_DTE || page == PAGE_TCN)
				return page;
			if (side == 0)
				return PAGE_ENG;
			return PAGE_SYS;
		}
		bool seeker = weapons.Maverick() || weapons.Harm();
		if (page == PAGE_AUTO)
		{
			if (weapons.HadSoi())
				return PAGE_HAD;
			if (weapons.m_Pod.m_bAboard && (weapons.PodSoi() || weapons.m_bPodPage))
				return PAGE_TGP;
			if (seeker)
				return PAGE_WPN;
			return PAGE_SMS;
		}
		if (page == PAGE_HAD && !weapons.m_Hts.m_bAboard)
			return PAGE_SMS;
		if (page == PAGE_TGP && !weapons.m_Pod.m_bAboard)
			return PAGE_SMS;
		if (page == PAGE_WPN && !seeker)
			return PAGE_SMS;
		return page;
	}

	protected string FormatName(int page)
	{
		switch (page)
		{
			case PAGE_FCR: return "FCR";
			case PAGE_SMS: return "SMS";
			case PAGE_AUTO: return "SMS";
			case PAGE_TGP: return "TGP";
			case PAGE_WPN: return "WPN";
			case PAGE_HSD: return "HSD";
			case PAGE_HAD: return "HAD";
			case PAGE_SYS: return "TEST";
			case PAGE_TFR: return "TFR";
			case PAGE_DTE: return "DTE";
			case PAGE_TCN: return "TCN";
		}
		return "";
	}

	// Shared by the master menu and the bezel input handler.
	protected int MenuFormat(int number)
	{
		switch (number)
		{
			case 1: return PAGE_BLANK;
			case 2: return PAGE_HAD;
			case 6: return PAGE_SMS;
			case 7: return PAGE_HSD;
			case 8: return PAGE_DTE;
			case 9: return PAGE_SYS;
			case 17: return PAGE_TFR;
			case 18: return PAGE_WPN;
			case 19: return PAGE_TGP;
			case 20: return PAGE_FCR;
		}
		return -1;
	}

	protected int FormatKey(int page)
	{
		if (page == PAGE_AUTO)
			return PAGE_SMS;
		return page;
	}

	protected void Menu(int side, int master)
	{
		int current = FormatKey(m_aSlots[Slot(side, master, m_aSlot[master * 2 + side])]);
		for (int n = 1; n <= 20; n++)
		{
			int format = MenuFormat(n);
			if (format < 0)
				continue;
			string name = FormatName(format);
			if (format == PAGE_BLANK)
				name = "BLANK";
			Osb(n, name, format == current, WHITE);
		}
		Osb(4, "RCCE", false, WHITE);
		Osb(5, "RESET\nMENU", false, WHITE);
		Osb(10, "FLCS", false, WHITE);
		Osb(16, "FLIR", false, WHITE);
		BottomRow(side, master);
	}

	protected void Off(string words)
	{
		Rect(0, 0, RADAR_SIZE, RADAR_SIZE, BACK);
		Label(RADAR_SIZE * 0.5, RADAR_SIZE * 0.5, words, DIM, 20);
	}

	//! The words beside the buttons round a display
	protected void Legends(int side, int master, int page)
	{
		if (m_aClean[side])
			return;
		BottomRow(side, master);
		array<string> top = {};
		array<string> aside = {};
		if (CntlUp(side, page))
		{
			CntlLegends(page);
			return;
		}
		if (page == PAGE_FCR && m_Fc)
		{
			FcrLegends(m_Fc.m_Radar);
			return;
		}
		else if (page == PAGE_HSD)
		{
			HsdLegends();
			return;
		}
		else if (page == PAGE_TFR)
		{
			TfrLegends();
			return;
		}
		else if (page == PAGE_DTE)
		{
			DteLegends();
			return;
		}
		else if (page == PAGE_TCN)
		{
			TcnLegends();
			return;
		}
		else if (page == PAGE_SMS || page == PAGE_WPN)
		{
			top = {"", "SUB"};
			Label(500, BUTTON_AT, "STEP", WHITE, 16, 1);
			if (m_bGunShown)
			{
				string sight = "EEGS";
				if (ISA_FC_Hud.s_iGunSight == 1)
					sight = "SNAP";
				top.Insert(sight);
			}
		}
		else if (page == PAGE_HAD && m_Fc)
		{
			HadLegends(m_Fc);
			return;
		}
		else if (page == PAGE_TGP && m_Fc)
		{
			TgpLegends(m_Fc);
			return;
		}
		for (int t = 0; t < top.Count(); t++)
		{
			Label(BUTTON_AT + t * BUTTON_STEP, 13, top[t], WHITE, 16);
		}
		for (int k = 0; k < aside.Count(); k++)
		{
			Label(12, BUTTON_AT + k * BUTTON_STEP, aside[k], WHITE, 16, 0);
		}
	}

	//! SWAP, the three format buttons with the selected one lit, and DCLT
	protected void BottomRow(int side, int master)
	{
		Label(BUTTON_AT, 495, "SWAP", WHITE, 18);
		for (int i = 0; i < 3; i++)
		{
			// OSB 14, 13, 12 from the left
			float x = BUTTON_AT + (i + 1) * BUTTON_STEP;
			int colour = WHITE;
			if (m_aSlot[master * 2 + side] == i)
			{
				Rect(x - 30, 484, 60, 22, WHITE);
				colour = 0xFF000000;
			}
			Label(x, 495, FormatName(m_aSlots[Slot(side, master, i)]), colour, 18);
		}
		string last = "DCLT";
		if (!m_aMenu[side] && FormatName(m_aSlots[Slot(side, master, m_aSlot[master * 2 + side])]) == "SMS")
			last = "S-J";
		Label(BUTTON_AT + 4 * BUTTON_STEP, 495, last, WHITE, 18);
	}

	//------------------------------------------------------------------------------------------------
	protected void AssignFormat(int side, int master, int chosen)
	{
		m_aMenu[side] = false;
		int target = Slot(side, master, m_aSlot[master * 2 + side]);
		if (FormatKey(m_aSlots[target]) == chosen)
			return;
		// A non-blank format can only occur once across the six buttons of this mode.
		for (int i = master * 6; chosen != PAGE_BLANK && i < master * 6 + 6; i++)
		{
			if (FormatKey(m_aSlots[i]) != chosen)
				continue;
			m_aSlots[i] = PAGE_BLANK;
			int display = i / 3;
			if (m_aSlot[display] == i % 3)
				m_aCntl[display % 2] = false;
		}
		m_aSlots[target] = chosen;
		m_aCntl[side] = false;
	}

	//! One of the twenty buttons of a display, numbered clockwise from the top left. \param side 0 left, 1 right
	void Button(int side, int number, ISA_FC_FireControl weapons)
	{
		if (m_Avionics && !m_Avionics.m_bMfdPower)
			return;
		int master = Master(weapons);
		if (number == 15)
		{
			for (int i = 0; i < 3; i++)
			{
				int other = m_aSlots[Slot(0, master, i)];
				m_aSlots[Slot(0, master, i)] = m_aSlots[Slot(1, master, i)];
				m_aSlots[Slot(1, master, i)] = other;
			}
			int selected = m_aSlot[master * 2];
			m_aSlot[master * 2] = m_aSlot[master * 2 + 1];
			m_aSlot[master * 2 + 1] = selected;
			bool control = m_aCntl[0];
			m_aCntl[0] = m_aCntl[1];
			m_aCntl[1] = control;
			bool clean = m_aClean[0];
			m_aClean[0] = m_aClean[1];
			m_aClean[1] = clean;
			m_aMenu[0] = false;
			m_aMenu[1] = false;
			return;
		}
		if (number >= 12 && number <= 14)
		{
			// the selected one pressed again opens the master menu
			int slot = 14 - number;
			if (m_aMenu[side])
				m_aMenu[side] = false;
			else if (m_aSlot[master * 2 + side] == slot)
				m_aMenu[side] = true;
			else
			{
				m_aSlot[master * 2 + side] = slot;
				m_aCntl[side] = false;
			}
			return;
		}
		if (number == 11)
		{
			// on the stores page: selective jettison
			if (weapons && !m_aMenu[side] && Shown(side, weapons) == PAGE_SMS)
			{
				weapons.ToggleJettisonPage();
				m_aTyping[side] = 0;
			}
			else
				m_aClean[side] = !m_aClean[side];
			return;
		}
		if (m_aMenu[side])
		{
			int chosen = MenuFormat(number);
			if (chosen >= 0)
				AssignFormat(side, master, chosen);
			return;
		}
		int page = Shown(side, weapons);
		if (page == PAGE_DTE && m_bDtePage2 && number == 5)
		{
			AssignFormat(side, master, PAGE_TCN);
			return;
		}
		if (MoreButton(side, page, number))
			return;
		if (!weapons)
			return;
		if (page == PAGE_SMS && m_aTyping[side] != 0)
		{
			Keypad(side, number, weapons);
			return;
		}
		if (page == PAGE_SMS && StoresButton(side, number, weapons))
			return;
		if (page == PAGE_WPN && number == 20 && weapons.Maverick())
		{
			weapons.Boresight();
			return;
		}
		if (page == PAGE_WPN && number == 7 && weapons.Maverick())
		{
			weapons.StepStation();
			return;
		}
		if (page == PAGE_WPN && number == 19 && weapons.Maverick())
		{
			weapons.m_Maverick.m_bAuto = !weapons.m_Maverick.m_bAuto;
			return;
		}
		if (page == PAGE_FCR)
		{
			switch (number)
			{
				case 1: weapons.CycleRadarMode(); break;
				case 20: weapons.m_Radar.StepScale(1); break;
				case 19: weapons.m_Radar.StepScale(-1); break;
				case 18: weapons.m_Radar.CycleAzimuth(); break;
				case 17: weapons.m_Radar.CycleBars(); break;
			}
		}
		else if (page == PAGE_SMS || page == PAGE_WPN)
		{
			// OSB 2 the sub mode, OSB 6 the weapon, OSB 3 the air to air gun's sight (EEGS / SNAP)
			if (number == 3 && weapons.Gun() && weapons.Master() != ISA_FC_EMaster.AG)
				ISA_FC_Hud.s_iGunSight = (ISA_FC_Hud.s_iGunSight + 1) % 2;
			else if (number == 2)
				weapons.CycleSubMode();
			else if (number == 6)
				weapons.StepWeapon();
		}
		else if (page == PAGE_HAD)
		{
			switch (number)
			{
				case 1: weapons.CycleSoi(); break;
				case 3: weapons.m_Hts.StepScale(1); break;
				case 7: weapons.HandOver(); break;
				case 20: weapons.m_Hts.StepScale(1); break;
				case 19: weapons.m_Hts.StepScale(-1); break;
			}
		}
		else if (page == PAGE_TGP)
		{
			switch (number)
			{
				case 1: weapons.TogglePodStandby(); break;
				case 2: weapons.CycleSoi(); break;
				case 3: weapons.m_Pod.CycleFov(1); break;
				case 4: weapons.m_Pod.CycleSensor(); break;
				case 20: weapons.ToggleLaser(); break;
				case 18: weapons.ToggleSnowplow(); break;
				case 17: weapons.m_Pod.ToggleSpotTracker(); break;
			}
		}
	}

	//! The digits down both sides, then enter, recall and return along the top
	protected void Keypad(int side, int number, ISA_FC_FireControl weapons)
	{
		int digit = -1;
		if (number >= 16 && number <= 20)
			digit = 21 - number;
		else if (number >= 6 && number <= 9)
			digit = number;
		else if (number == 10)
			digit = 0;
		int type = m_aTyping[side];
		if (digit >= 0 && m_aTyped[side].Length() < 3)
			m_aTyped[side] = m_aTyped[side] + digit.ToString();
		else if (number == 2)
		{
			int value = m_aTyped[side].ToInt();
			if (type == 9 && value >= 10)
				weapons.m_iSpacing = value;
			else if (type == 10 && value >= 1)
				weapons.m_iPulses = Math.MinInt(value, 24);
			m_aTyping[side] = 0;
		}
		else if (number == 3)
			m_aTyped[side] = "";
		else if (number == 4)
			m_aTyping[side] = 0;
	}

	protected void EntryPage(int side, string title)
	{
		Rect(0, 0, 512, 470, BACK);
		Label(256, 180, title, WHITE, 22);
		Label(256, 230, m_aTyped[side] + "_", GREEN, 36);
		Label(BUTTON_AT + BUTTON_STEP, 13, "ENTR", WHITE, 16);
		Label(BUTTON_AT + 2 * BUTTON_STEP, 13, "RCL", WHITE, 16);
		Label(BUTTON_AT + 3 * BUTTON_STEP, 13, "RTN", WHITE, 16);
		for (int i = 0; i < 5; i++)
		{
			int left = i + 1;
			int right = (6 + i) % 10;
			Label(14, BUTTON_AT + i * BUTTON_STEP, left.ToString(), WHITE, 20, 0);
			Label(498, BUTTON_AT + i * BUTTON_STEP, right.ToString(), WHITE, 20, 1);
		}
	}

	protected void MaverickSettings(int side, ISA_FC_FireControl weapons)
	{
		Label(500, BUTTON_AT + BUTTON_STEP, string.Format("STA %1", weapons.MaverickStation()), WHITE, 16, 1);
		if (m_aClean[side])
			return;
		if (weapons.GroundData().m_eSeeker == ISA_FC_ESeeker.HEAT_IMAGE)
		{
			string handoff = "MAN";
			if (weapons.m_Maverick.m_bAuto)
				handoff = "AUTO";
			Label(12, BUTTON_AT + BUTTON_STEP, handoff, WHITE, 16, 0);
		}
		int colour = WHITE;
		if (ISA_FC_Sensor.Now() - weapons.m_fBoresighted < 2)
		{
			Rect(8, BUTTON_AT - 12, 62, 24, 0xFFE0E8E0);
			colour = 0xFF000000;
		}
		Label(12, BUTTON_AT, "BSGT", colour, 16, 0);
	}

	//! The buttons of the stores page. \return whether it was one of its own
	protected bool StoresButton(int side, int number, ISA_FC_FireControl weapons)
	{
		if (weapons.m_bJettisonPage)
		{
			switch (number)
			{
				case 3: weapons.ChooseJettison(5); break;
				case 19: weapons.ChooseJettison(4); break;
				case 18: weapons.ChooseJettison(3); break;
				case 7: weapons.ChooseJettison(6); break;
				case 8: weapons.ChooseJettison(7); break;
			}
			return true;
		}
		if (number == 7 && (weapons.Maverick() || weapons.Harm()))
		{
			weapons.TogglePower();
			return true;
		}
		if (!weapons.Bombs())
			return false;
		if (number == 8)
			weapons.m_bPair = !weapons.m_bPair;
		else if (number == 9 || number == 10)
		{
			m_aTyping[side] = number;
			m_aTyped[side] = "";
		}
		else if (number == 18)
			weapons.m_iFuze = (weapons.m_iFuze + 1) % 3;
		else
			return false;
		return true;
	}

	//! The release settings beside their buttons, the entry page, or the stations that can be thrown off
	protected void StoresSettings(int side, ISA_FC_FireControl weapons, ISA_FC_Loadout loadout, ISA_FC_CombatData combat)
	{
		if (weapons.m_bJettisonPage)
		{
			Rect(0, 0, 512, 470, BACK);
			Label(256, 150, "S-J", AMBER, 30);
			Choice(BUTTON_AT + 2 * BUTTON_STEP, 40, 5, 0, weapons, loadout, combat);
			Choice(70, BUTTON_AT + BUTTON_STEP, 4, 0, weapons, loadout, combat);
			Choice(70, BUTTON_AT + 2 * BUTTON_STEP, 3, 0, weapons, loadout, combat);
			Choice(442, BUTTON_AT + BUTTON_STEP, 6, 1, weapons, loadout, combat);
			Choice(442, BUTTON_AT + 2 * BUTTON_STEP, 7, 1, weapons, loadout, combat);
			return;
		}
		if (m_aTyping[side] != 0)
		{
			string title = "REL PULSES";
			if (m_aTyping[side] == 9)
				title = "IMPACT SPACING FT";
			EntryPage(side, title);
			return;
		}
		if (weapons.Maverick() || weapons.Harm())
		{
			bool on = weapons.m_bMavPower;
			if (weapons.Harm())
				on = weapons.m_bHarmPower;
			string power = "PWR OFF";
			if (on)
				power = "PWR ON";
			Label(500, BUTTON_AT + BUTTON_STEP, power, WHITE, 16, 1);
		}
		if (!weapons.Bombs())
			return;
		string pair = "SGL";
		if (weapons.m_bPair)
			pair = "PAIR";
		array<string> fuzes = {"NSTL", "NOSE", "TAIL"};
		Label(500, BUTTON_AT + 2 * BUTTON_STEP, pair, WHITE, 16, 1);
		Label(500, BUTTON_AT + 3 * BUTTON_STEP, string.Format("%1FT", weapons.m_iSpacing), WHITE, 16, 1);
		Label(500, BUTTON_AT + 4 * BUTTON_STEP, string.Format("RP %1", weapons.m_iPulses), WHITE, 16, 1);
		Label(12, BUTTON_AT + 2 * BUTTON_STEP, fuzes[weapons.m_iFuze], WHITE, 16, 0);
	}

	//! One station of the jettison page, boxed when chosen
	protected void Choice(float x, float y, int number, int side, ISA_FC_FireControl weapons, ISA_FC_Loadout loadout,
		ISA_FC_CombatData combat)
	{
		for (int i = 0; i < combat.m_aStations.Count(); i++)
		{
			if (combat.m_aStations[i].m_iNumber != number || !weapons.Jettisonable(i))
				continue;
			ISA_FC_StoreData store = combat.m_Arsenal.Store(loadout.m_aStores[i]);
			int colour = GREEN;
			if (weapons.m_iJettison & (1 << i))
			{
				Rect(x - 50, y - 24, 100, 48, 0xFFE0E8E0);
				colour = 0xFF000000;
			}
			Label(x, y - 11, string.Format("STA %1", number), colour, 16);
			Label(x, y + 11, store.m_sCode, colour, 16);
		}
	}

	//! One display's page, its legends and settings, in the cell at left of the render target's measure
	protected void DrawSide(int side, float left, ISA_FC_State state, ISA_FC_Inputs inputs, ISA_FC_AircraftData data,
		vector origin, float sea, ISA_FC_FireControl weapons, ISA_FC_Loadout loadout, int master)
	{
		m_fDisplayInk = 1 - (1 - m_aBright[side]) * 235 / 255.0;
		Cell(left, 0, 1);
		if (m_Avionics && !m_Avionics.m_bMfdPower)
		{
			Rect(0, 0, 512, 512, 0xFF000000);
			return;
		}
		int page = Shown(side, weapons);
		if (m_aMenu[side])
		{
			Rect(0, 0, 512, 512, BACK);
			Menu(side, master);
			return;
		}
		bool large = page == PAGE_FCR || page == PAGE_TGP || page == PAGE_WPN || page == PAGE_HAD;
		if (large)
			Cell(left + PAGE_IN, PAGE_IN, PAGE_SIDE / RADAR_SIZE);
		else
			Cell(left + PAGE_IN, PAGE_IN, PAGE_SIDE / SIZE);
		switch (page)
		{
			case PAGE_FCR:
				if (m_aCntl[side])
					FcrControl(weapons);
				else
					Radar(0, 0, state, weapons, loadout, sea);
				break;
			case PAGE_TFR: TfrPage(state, origin, sea); break;
			case PAGE_DTE: DtePage(); break;
			case PAGE_TCN: TcnPage(state); break;
			case PAGE_TGP:
				if (weapons.m_bPodPower)
					PodPage(0, 0, state, weapons, sea);
				else
					Off("TGP OFF");
				break;
			case PAGE_WPN:
				if (weapons.Maverick() && !weapons.m_bMavPower)
					Off("MAV OFF");
				else if (weapons.Maverick() && !weapons.m_Maverick.m_bOn)
					Off("NOT TIMED OUT");
				else if (weapons.Maverick())
					MaverickPage(0, 0, state, weapons, loadout);
				else if (!weapons.m_bHarmPower)
					Off("HARM OFF");
				else
					HarmPage(0, 0, state, weapons, loadout);
				break;
			case PAGE_SMS: Stores(0, 0, weapons, loadout, data.m_Combat); break;
			case PAGE_HSD: Navigation(0, 0, state, origin); break;
			case PAGE_ENG: Engine(0, 0, state, inputs, data); break;
			case PAGE_SYS: Systems(0, 0, state, inputs); break;
			case PAGE_BLANK: Rect(0, 0, SIZE, SIZE, BACK); break;
			case PAGE_HAD: HadPage(0, 0, state, weapons); break;
		}
		Cell(left, 0, 1);
		Rect(0, 0, 512, PAGE_IN, BACK);
		Rect(0, PAGE_IN + PAGE_SIDE, 512, 512 - PAGE_IN - PAGE_SIDE, BACK);
		Rect(0, PAGE_IN, PAGE_IN, PAGE_SIDE, BACK);
		Rect(PAGE_IN + PAGE_SIDE, PAGE_IN, 512 - PAGE_IN - PAGE_SIDE, PAGE_SIDE, BACK);
		if (page == PAGE_HSD || page == PAGE_DTE)
			NavReference(state, origin);
		Legends(side, master, page);
		if (page == PAGE_SMS)
			StoresSettings(side, weapons, loadout, data.m_Combat);
		else if (page == PAGE_WPN && weapons.Maverick())
			MaverickSettings(side, weapons);
	}

	//! Only the cockpit's screens are drawn in cells
	protected void Cell(float x, float y, float zoom)
	{
		m_fOriginX = m_fBaseX + x * m_fBaseK;
		m_fOriginY = m_fBaseY + y * m_fBaseK;
		m_fZoom = zoom * m_fBaseK;
	}

	//! A round instrument filling a cell: three quarters of a turn, its value in figures below the middle
	protected void Gauge(float side, float share, string figures, string name, int marks)
	{
		float c = side * 0.5;
		float radius = side * 0.46;
		int small = Math.Round(side * 0.1);
		int large = Math.Round(side * 0.15);
		Rect(0, 0, side, side, 0xFF050607);
		for (int i = 0; i <= marks; i++)
		{
			float a = (135 + i * 270.0 / marks) * Math.DEG2RAD;
			Line(c + Math.Cos(a) * radius * 0.8, c + Math.Sin(a) * radius * 0.8, c + Math.Cos(a) * radius,
				c + Math.Sin(a) * radius, WHITE, side * 0.018);
		}
		float needle = (135 + Math.Clamp(share, 0, 1) * 270) * Math.DEG2RAD;
		Line(c, c, c + Math.Cos(needle) * radius * 0.75, c + Math.Sin(needle) * radius * 0.75, WHITE, side * 0.03);
		// the needles move by air; the figures are electric
		if (!m_Avionics || m_Avionics.m_bBattery)
			Label(c, c + side * 0.2, figures, GREEN, large);
		Label(c, c + side * 0.36, name, WHITE, small);
	}

	//! Fuel flow in figures [lb/h]; the face of the counter shows the middle half of this cell
	protected void FlowCounter(int pounds)
	{
		string figures = pounds.ToString();
		while (figures.Length() < 5)
			figures = "0" + figures;
		Rect(0, 0, 128, 128, 0xFF050607);
		if (!m_Avionics || m_Avionics.m_bBattery)
			Label(64, 64, figures, WHITE, 34);
	}

	//! The warning lights under the glareshield, the wheel lights, the caution panel and the dispenser's window
	protected void Lamps(ISA_FC_State state, ISA_FC_Loadout loadout, float altitude, float knots)
	{
		bool battery = !m_Avionics || m_Avionics.m_bBattery;
		bool test = battery && m_Avionics && m_Avionics.m_bLampTest;
		bool fire = battery && m_Avionics && m_Avionics.m_bFireTest;
		bool engine = battery && state.m_fRpm < 0.6;
		bool hydraulic = battery && state.m_fRpm < 0.2;
		bool controls = battery && m_Avionics && m_Avionics.m_bFlcsWarn;
		// take off and landing configuration: low, slow and going down or on the ground, without the gear
		bool sinking = state.m_bOnGround || state.m_vVelocity[1] * 196.85 < -250;
		bool config = battery && altitude < 10000 && knots < 190 && sinking && state.m_fGear < 0.99;
		bool master = battery && m_Avionics && m_Avionics.m_bMaster;

		Cell(256, 896, 1);
		Lamp("MASTER", "CAUTION", master || test, master || test, 0xFFFFC820);
		Cell(352, 896, 1);
		Lamp("ENG FIRE", "ENGINE", fire || test, engine || test, 0xFFFF5020);
		Cell(448, 896, 1);
		Lamp("HYD/OIL", "PRESS", hydraulic || test, hydraulic || test, 0xFFFF5020);
		Cell(544, 896, 1);
		Lamp("FLCS", "DBU ON", controls || test, test, 0xFFFF5020);
		Cell(640, 896, 1);
		Lamp("TO/LDG", "CONFIG", config || test, config || test, 0xFFFF5020);
		Cell(736, 896, 1);
		bool oxygen = battery && m_Avionics && m_Avionics.m_F16 && m_Avionics.m_F16.m_bOxygenLow;
		Lamp("CANOPY", "OXY LOW", test || battery && state.m_fCanopy > 0.01, test || oxygen, 0xFFFF5020);

		RwrKeys(battery, test);

		Cell(832, 896, 1);
		LampHalf(0, 0, 64, 64, "", battery && (state.m_fGear > 0.99 || test), 0xFF40E060, 13);

		// the AoA indexer left of the HUD, with the gear down: slow on top (a green chevron down, high AoA),
		// on speed (an amber ring, 11 to 15 degrees) and fast below (a red chevron up)
		Cell(896, 896, 1);
		float alpha = state.m_fAlpha * Math.RAD2DEG;
		bool indexer = battery && state.m_fGear > 0.99 && !state.m_bOnGround;
		Indexer(0, alpha > 14 && indexer || test, 0xFF40E060);
		Indexer(1, alpha > 11 && alpha < 15 && indexer || test, 0xFFFFB020);
		Indexer(2, alpha < 12 && indexer || test, 0xFFFF4040);
		// AR status and NWS right of it: RDY with the refuelling door open, AR/NWS with the nose wheel steered on
		// the ground or the boom latched, DISC when it lets go
		Cell(960, 896, 1);
		bool door = m_Avionics && m_Avionics.m_bRefuelDoor;
		bool steer = state.m_bOnGround && state.m_fGear > 0.99 && knots < 70 && !door;
		LampHalf(4, 2, 56, 40, "RDY", battery && (door || test), 0xFF40A0FF, 13);
		LampHalf(4, 44, 56, 40, "AR/NWS", battery && (steer || test), 0xFF40E060, 11);
		LampHalf(4, 86, 56, 40, "DISC", battery && test, AMBER, 13);

		Cell(0, 896, 1);
		Rect(0, 0, 256, 128, 0xFF000000);
		for (int i = 0; i < CAUTIONS.Count(); i++)
		{
			bool lit = test;
			if (battery && m_Avionics && CAUTIONS[i] != "" && m_Avionics.m_aFaults.Contains(CAUTIONS[i]))
				lit = true;
			string legend = CAUTIONS[i];
			legend.Replace("|", " ");
			// the panel's cell is laid turned over (FlightGear's texture is mirrored there): the places too
			LampHalf(256 - CAUTION_X[i] - 27, CAUTION_Y[i] - 6.5, 54, 13, legend, lit, AMBER, 6);
		}

		// the CMDS panel's windows: NO GO, GO, DISPENSE RDY above; the counts of O1, O2, CH and FL below
		Cell(832, 704, 1);
		Rect(0, 0, 192, 64, 0xFF000000);
		if (!loadout || !battery || !m_Avionics || m_Avionics.m_iCmds == ISA_FC_Avionics.CMDS_OFF)
			return;
		bool empty = loadout.m_iChaff + loadout.m_iFlares == 0;
		if (empty)
			Label(22, 10, "NO GO", CMDS_COLOUR, 13);
		else
			Label(58, 10, "GO", CMDS_COLOUR, 13);
		if (m_Avionics.m_bDispenseReady)
			Label(127, 10, "DISPENSE  RDY", CMDS_COLOUR, 13);
		if (m_Avionics.m_bShowChaff)
			Label(120, 33, CmdsCount(loadout.m_iChaff, m_Avionics.m_iBingoChaff), CMDS_COLOUR, 14);
		if (m_Avionics.m_bShowFlare)
			Label(168, 33, CmdsCount(loadout.m_iFlares, m_Avionics.m_iBingoFlare), CMDS_COLOUR, 14);
	}

	//! A count in its window: Lo before it at or below the bingo
	protected string CmdsCount(int count, int bingo)
	{
		if (count <= bingo)
			return "Lo" + count.ToString();
		return count.ToString();
	}

	// Dim lit lenses without changing warning logic, off legends or the screen's opacity.
	static int IndicatorInk(int colour, int level)
	{
		if (level >= 2) return colour;
		int percent = 45;
		if (level == 1) percent = 70;
		return ARGB(255, ((colour >> 16) & 255) * percent / 100, ((colour >> 8) & 255) * percent / 100, (colour & 255) * percent / 100);
	}

	//! One symbol of the AoA indexer, in a third of its 64 x 128 cell: 0 the chevron down, 1 the ring, 2 the chevron up
	protected void Indexer(int which, bool lit, int colour)
	{
		if (lit && m_Avionics) colour = IndicatorInk(colour, m_Avionics.m_iIndexerBright);
		float top = which * 42.6;
		Rect(0, top, 64, 42.6, 0xFF000000);
		int ink = 0xFF080808;
		if (lit)
			ink = colour;
		float cx = 32;
		float cy = top + 21.3;
		if (which == 1)
		{
			Arc(cx, cy, 12, 0, 360, ink);
			Arc(cx, cy, 9, 0, 360, ink);
			return;
		}
		float tip = 14;
		if (which == 2)
			tip = -14;
		Line(cx - 18, cy - tip * 0.6, cx, cy + tip * 0.6, ink, 5);
		Line(cx + 18, cy - tip * 0.6, cx, cy + tip * 0.6, ink, 5);
	}

	//! A lamp of two halves, a word in each
	//! On FlightGear's lens, painted lit: the half that is off is shaded over. The words are the lens's own
	protected void Lamp(string upper, string lower, bool upperLit, bool lowerLit, int colour)
	{
		LampHalf(0, 0, 96, 32, upper, upperLit, colour, 15);
		LampHalf(0, 32, 96, 32, lower, lowerLit, colour, 15);
	}

	//! A lens and its legend: lit in its colour, or dark with the legend just showing
	protected void LampHalf(float x, float y, float w, float h, string legend, bool lit, int colour, int size)
	{
		int back = LAMP_OFF;
		int ink = LEGEND_OFF;
		if (lit)
		{
			if (m_Avionics) colour = IndicatorInk(colour, m_Avionics.m_iLampBright);
			back = ARGB(255, ((colour >> 16) & 0xFF) / 6, ((colour >> 8) & 0xFF) / 6, (colour & 0xFF) / 6);
			ink = colour;
		}
		Rect(x, y, w, h, back);
		Frame(x, y, w, h, 0xFF000000);
		if (legend != "")
			Label(x + w * 0.5, y + h * 0.5 + size * 0.35, legend, ink, size);
	}

	//! The attitude ball
	protected void Ball(ISA_FC_State state)
	{
		float side = 192;
		float c = side * 0.5;
		float pitch = Math.Asin(Math.Clamp(state.m_vForward[1], -1, 1)) * Math.RAD2DEG;
		float bank = Math.Atan2(-state.m_vRight[1], state.m_vUp[1]);
		float upX = -Math.Sin(bank);
		float upY = -Math.Cos(bank);
		float horizonX = c - upX * pitch * 3;
		float horizonY = c - upY * pitch * 3;
		Rect(0, 0, side, side, EARTH);
		Sky(0, 0, side, horizonX, horizonY, upX, upY);
		float alongX = Math.Cos(bank);
		float alongY = -Math.Sin(bank);
		for (int rung = -90; rung <= 90; rung += 10)
		{
			float px = horizonX + upX * rung * 3;
			float py = horizonY + upY * rung * 3;
			float reach = 22;
			if (rung == 0)
				reach = 90;
			if (Math.AbsFloat(px - c) > 70 || Math.AbsFloat(py - c) > 70)
				continue;
			Line(px - alongX * reach, py - alongY * reach, px + alongX * reach, py + alongY * reach, WHITE, 3);
		}
		Line(c - 52, c, c - 18, c, AMBER, 5);
		Line(c + 18, c, c + 52, c, AMBER, 5);
		Line(c - 18, c, c, c + 11, AMBER, 5);
		Line(c, c + 11, c + 18, c, AMBER, 5);
	}

	//! The data entry display: the page the upfront controls have chosen
	protected void DataEntry(ISA_FC_State state, float sea)
	{
		Rect(0, 0, 256, 120, 0xFF000000);
		if (!m_Avionics || !m_Avionics.m_bDedPower)
			return;
		array<string> lines = {};
		m_Avionics.m_Ded.Lines(state, sea, lines);
		// 24 characters by 5 lines, each in its own place, as on the F-16's gas plasma display. A field being
		// entered is between asterisks and shown reversed
		for (int i = 0; i < lines.Count() && i < 5; i++)
		{
			Mono(6, 14 + i * 23, lines[i], DED_COLOUR, 10.2, 17);
		}
	}

	//! One line of the fixed pitch displays: each character in its own cell, those between asterisks reversed
	protected void Mono(float x, float y, string text, int colour, float cell, int size)
	{
		bool reversed = false;
		int column = 0;
		for (int i = 0; i < text.Length(); i++)
		{
			string ch = text.Get(i);
			if (ch == "*")
			{
				reversed = !reversed;
				// the asterisk keeps its place, as the DED shows it
				Label(x + (column + 0.5) * cell, y, ch, colour, size);
				column++;
				continue;
			}
			float cx = x + (column + 0.5) * cell;
			if (ch == "^")
			{
				// the up and down arrow of the steerpoint: the rocker steps it
				float h = size * 0.42;
				Line(cx, y - h, cx, y + h, colour, 1.5);
				Line(cx - 3, y - h + 3, cx, y - h, colour, 1.5);
				Line(cx + 3, y - h + 3, cx, y - h, colour, 1.5);
				Line(cx - 3, y + h - 3, cx, y + h, colour, 1.5);
				Line(cx + 3, y + h - 3, cx, y + h, colour, 1.5);
				column++;
				continue;
			}
			if (reversed)
			{
				Rect(cx - cell * 0.5, y - size * 0.62, cell, size * 1.24, colour);
				if (ch != " ")
					Label(cx, y, ch, 0xFF000000, size);
			}
			else if (ch != " ")
			{
				Label(cx, y, ch, colour, size);
			}
			column++;
		}
	}

	//! A fault as the PFL writes it: the system, then what is wrong, in three columns
	protected string PflLine(string fault)
	{
		string words = fault;
		words.Replace("|", " ");
		array<string> parts = {};
		words.Split(" ", parts, true);
		if (parts.Count() < 2)
			return words + " FAIL";
		string first = parts[0];
		string rest = "";
		for (int i = 1; i < parts.Count(); i++)
		{
			if (i > 1)
				rest += " ";
			rest += parts[i];
		}
		while (first.Length() < 6)
			first += " ";
		return first + rest;
	}

	//! The horizontal situation indicator: compass, heading bug, course and its deviation, the way to the steerpoint
	protected void Situation(ISA_FC_State state)
	{
		float side = 192;
		float c = side * 0.5;
		Rect(0, 0, side, side, 0xFF050607);
		if (!m_Avionics || !m_Avionics.m_bMain)
			return;
		float heading = ISA_FC_Math.Heading(state.m_vForward);
		float radius = 74;
		array<string> points = {"N", "3", "6", "E", "12", "15", "S", "21", "24", "W", "30", "33"};
		for (int i = 0; i < 36; i++)
		{
			float a = (i * 10 - heading) * Math.DEG2RAD;
			float inner = radius - 5;
			if (i % 3 == 0)
				inner = radius - 8;
			Line(c + Math.Sin(a) * inner, c - Math.Cos(a) * inner, c + Math.Sin(a) * radius, c - Math.Cos(a) * radius, WHITE, 2);
			if (i % 3 == 0)
				Label(c + Math.Sin(a) * (radius - 17), c - Math.Cos(a) * (radius - 17), points[i / 3], WHITE, 11);
		}
		Line(c, c - 10, c, c + 9, WHITE, 3);
		Line(c - 9, c, c + 9, c, WHITE, 3);

		// the heading bug of the HDG knob
		float bug = (m_Avionics.m_iHeadingBug - heading) * Math.DEG2RAD;
		Line(c + Math.Sin(bug - 0.07) * (radius + 8), c - Math.Cos(bug - 0.07) * (radius + 8),
			c + Math.Sin(bug + 0.07) * (radius + 8), c - Math.Cos(bug + 0.07) * (radius + 8), AMBER, 6);

		// what is pointed at: the steerpoint, or in the TACAN modes the station tuned
		bool received = m_Avionics.m_bNav;
		vector at = m_Avionics.Point();
		if (m_Avionics.m_iHsi >= 2)
		{
			ISA_FC_Station station = m_Avionics.TunedTacan();
			received = station != null;
			if (station)
				at = station.Beacon();
		}
		vector way = at - state.m_vPosition;
		if (m_Avionics.m_iHsi < 2)
			way = at - m_Avionics.Here(state.m_vPosition);
		way[1] = 0;
		float miles = way.Length() / MILE;
		float bearing = 0;
		if (way.LengthSq() > 1)
			bearing = ISA_FC_Math.Heading(way);
		// with nothing received the pointer stays at the wing and the distance is covered
		if (!received)
			bearing = heading + 90;
		float toward = (bearing - heading) * Math.DEG2RAD;
		// the bearing pointer, head and tail, as in the FlightGear F-16 (GPL-2.0); none with nothing received
		if (received)
		{
			Line(c + Math.Sin(toward) * (radius + 2), c - Math.Cos(toward) * (radius + 2),
				c + Math.Sin(toward) * (radius + 14), c - Math.Cos(toward) * (radius + 14), GREEN, 5);
			Line(c - Math.Sin(toward) * (radius + 2), c + Math.Cos(toward) * (radius + 2),
				c - Math.Sin(toward) * (radius + 10), c + Math.Cos(toward) * (radius + 10), GREEN, 2);
		}

		// the course of the CRS knob, and how far off it the aircraft is: five degrees a dot
		float course = (m_Avionics.m_iCourse - heading) * Math.DEG2RAD;
		float dx = Math.Sin(course);
		float dy = -Math.Cos(course);
		Line(c + dx * 28, c + dy * 28, c + dx * 52, c + dy * 52, WHITE, 3);
		Line(c - dx * 28, c - dy * 28, c - dx * 52, c - dy * 52, WHITE, 3);
		float off = bearing - m_Avionics.m_iCourse;
		if (off > 180)
			off -= 360;
		if (off < -180)
			off += 360;
		if (off > 90)
			off = 180 - off;
		if (off < -90)
			off = -180 - off;
		for (int dot = -2; dot <= 2; dot++)
		{
			if (dot != 0)
				Rect(c - dy * dot * 12 - 1.5, c + dx * dot * 12 - 1.5, 3, 3, WHITE);
		}
		// TO or FROM the station on the selected course: from when the radial flown is within 90 of it
		float radial = bearing + 180;
		float fromCourse = radial - m_Avionics.m_iCourse;
		while (fromCourse > 180)
			fromCourse -= 360;
		while (fromCourse < -180)
			fromCourse += 360;
		bool landing = m_Avionics.Landing();
		if (received && !landing && m_Avionics.m_iHsi >= 2)
		{
			// a small triangle on the course line, pointing ahead for TO, back for FROM
			float flag = 18;
			if (Math.AbsFloat(fromCourse) <= 90)
				flag = -18;
			float tx = c + dx * flag + dy * 14;
			float ty = c + dy * flag - dx * 14;
			float tip = 6;
			if (flag < 0)
				tip = -6;
			Line(tx - dy * 5, ty + dx * 5, tx + dx * tip, ty + dy * tip, WHITE, 2);
			Line(tx + dx * tip, ty + dy * tip, tx + dy * 5, ty - dx * 5, WHITE, 2);
			Line(tx + dy * 5, ty - dx * 5, tx - dy * 5, ty + dx * 5, WHITE, 2);
		}
		if (!received)
			off = 0;
		float shift = Math.Clamp(off / 5, -2.2, 2.2) * 12;
		// in the landing modes the bar is the localizer, and a needle across it the glide path
		if (m_Avionics.Landing())
		{
			float localizer, glide;
			bool glideValid;
			ISA_FC_Nav.Beams(ISA_FC_Nav.Ils(m_Avionics.m_iIls), state.m_vPosition, localizer, glide, glideValid);
			shift = -Math.Clamp(localizer / ISA_FC_Nav.LOCALIZER_FULL, -1, 1) * 24;
			if (glideValid)
			{
				float height = c + Math.Clamp(glide / ISA_FC_Nav.GLIDE_FULL, -1, 1) * 24;
				Line(c - 26, height, c + 26, height, AMBER, 2);
			}
		}
		if (received)
			Line(c - dy * shift + dx * 26, c + dx * shift + dy * 26, c - dy * shift - dx * 26, c + dx * shift - dy * 26, AMBER, 3);
		else
		{
			// no signal: the deviation bar broken into pieces, and the red CDI flag
			for (int piece = -2; piece < 2; piece++)
			{
				float p0 = piece * 13 + 2;
				float p1 = piece * 13 + 10;
				Line(c + dx * p0, c + dy * p0, c + dx * p1, c + dy * p1, AMBER, 3);
			}
			Rect(c + 30, c - 34, 22, 10, RED);
			Label(c + 41, c - 29, "CDI", 0xFF000000, 9);
		}

		// the distance in whole and tenth miles; covered with nothing received
		int whole = miles;
		int tenth = (miles - whole) * 10;
		if (received && whole < 1000)
		{
			Label(4, 10, whole.ToString(3), WHITE, 14, 0);
			Label(31, 12, tenth.ToString(), WHITE, 10, 0);
		}
		else
			Rect(3, 3, 34, 15, 0xFFB01818);
		Label(side - 4, 10, "CRS " + m_Avionics.m_iCourse.ToString(3), WHITE, 13, 1);
		// PLS on the left in the landing modes, the navigation source on the right
		bool pls = m_Avionics.m_iHsi == 0 || m_Avionics.m_iHsi == 3;
		string source = "NAV";
		if (m_Avionics.m_iHsi >= 2)
			source = "TCN";
		if (pls)
			Label(4, side - 9, "PLS", GREEN, 13, 0);
		Label(side - 4, side - 9, source, GREEN, 13, 1);
		float now = ISA_FC_Sensor.Now();
		if (m_iHsiSeen != m_Avionics.m_iHsi)
		{
			m_iHsiSeen = m_Avionics.m_iHsi;
			m_fHsiChanged = now;
		}
		if (now - m_fHsiChanged < 1)
		{
			Rect(c - 40, c + 18, 80, 18, 0xFF050607);
			Label(c, c + 27, HSI_NOTES[Math.ClampInt(m_Avionics.m_iHsi, 0, HSI_NOTES.Count() - 1)], WHITE, 14);
		}
	}

	//! The fuel quantity indicator: the AL and FR needles, hundreds of pounds, and the totalizer
	//! What FlightGear's needles, dials and drums show, by ISA_FC_EGauge
	protected void Gauges(ISA_FC_State state, float knots, float nozzle, float heat, float feet)
	{
		if (m_aGauges.Count() != ISA_FC_EGauge.COUNT)
			m_aGauges.Resize(ISA_FC_EGauge.COUNT);
		m_aGauges[ISA_FC_EGauge.KIAS] = knots;
		m_aGauges[ISA_FC_EGauge.MACH] = state.m_fMach;
		m_aGauges[ISA_FC_EGauge.RPM] = state.m_fRpm * 100;
		m_aGauges[ISA_FC_EGauge.FTIT] = heat;
		m_aGauges[ISA_FC_EGauge.NOZZLE] = nozzle;
		float total, forward, aft;
		if (m_Avionics && m_Avionics.m_bBattery)
		{
			total = m_Avionics.m_fTotal;
			forward = m_Avionics.m_fForwardRight;
			aft = m_Avionics.m_fAftLeft;
		}
		m_aGauges[ISA_FC_EGauge.FUEL_FR] = forward;
		m_aGauges[ISA_FC_EGauge.FUEL_AL] = aft;
		float scale = 10;
		for (int i = ISA_FC_EGauge.FUEL_10; i <= ISA_FC_EGauge.FUEL_100000; i++)
		{
			m_aGauges[i] = total - Math.Floor(total / scale) * scale;
			scale *= 10;
		}
		float pph = Math.Max(0, m_fFlow * 2.2046);
		scale = 100;
		for (int j = ISA_FC_EGauge.FLOW_100; j <= ISA_FC_EGauge.FLOW_10000; j++)
		{
			m_aGauges[j] = pph / scale - Math.Floor(pph / scale / 10) * 10;
			scale *= 10;
		}
		m_aGauges[ISA_FC_EGauge.ROLL] = Math.Atan2(-state.m_vRight[1], state.m_vUp[1]) * Math.RAD2DEG;
		m_aGauges[ISA_FC_EGauge.PITCH] = Math.Asin(Math.Clamp(state.m_vForward[1], -1, 1)) * Math.RAD2DEG;
		bool caged = m_Avionics && m_Avionics.m_bStandbyCaged;
		m_aGauges[ISA_FC_EGauge.STANDBY_ROLL] = 0;
		m_aGauges[ISA_FC_EGauge.STANDBY_PITCH] = 0;
		if (!caged)
		{
			m_aGauges[ISA_FC_EGauge.STANDBY_ROLL] = m_aGauges[ISA_FC_EGauge.ROLL];
			m_aGauges[ISA_FC_EGauge.STANDBY_PITCH] = m_aGauges[ISA_FC_EGauge.PITCH];
		}
		float north = Math.Atan2(state.m_vForward[0], state.m_vForward[2]) * Math.RAD2DEG;
		if (north < 0)
			north += 360;
		m_aGauges[ISA_FC_EGauge.HEADING] = north;

		int pressure = 2992;
		if (m_Avionics)
			pressure = m_Avionics.m_iBaro;
		ISA_FC_Math.PressureDrums(m_aGauges, pressure);
		feet = ISA_FC_Math.IndicatedAltitude(feet, pressure);
		// The altitude indication needs electrical power. The mechanical pressure window does not.
		bool power = m_Avionics && m_Avionics.m_bBattery;
		m_aGauges[ISA_FC_EGauge.ALT] = 0;
		for (int d = ISA_FC_EGauge.ALT_100; d <= ISA_FC_EGauge.ALT_10000; d++)
			m_aGauges[d] = 1;
		m_aGauges[ISA_FC_EGauge.ALT_NEG] = 0;
		m_aGauges[ISA_FC_EGauge.ALT_BELOW_1000] = 0;
		m_aGauges[ISA_FC_EGauge.ALT_BELOW_10000] = 0;
		if (!power)
			return;
		m_aGauges[ISA_FC_EGauge.ALT] = feet - Math.Floor(feet / 1000) * 1000;
		m_aGauges[ISA_FC_EGauge.ALT_100] = Digit(Rolled(feet, 100, 10) / 100);
		m_aGauges[ISA_FC_EGauge.ALT_1000] = Digit(Rolled(feet, 1000, 25) / 1000);
		m_aGauges[ISA_FC_EGauge.ALT_10000] = Digit(Rolled(feet, 10000, 25) / 10000);
		if (feet < 0)
			m_aGauges[ISA_FC_EGauge.ALT_NEG] = 1;
		if (feet < 1000)
			m_aGauges[ISA_FC_EGauge.ALT_BELOW_1000] = 1;
		if (feet < 10000)
			m_aGauges[ISA_FC_EGauge.ALT_BELOW_10000] = 1;
	}

	//! SimGear's step and scroll: still at each step, rolling on to the next in the last scroll before it
	protected static float Rolled(float value, float step, float scroll)
	{
		float stepped = step * Math.Floor(value / step);
		float remainder = value - stepped;
		if (remainder > step - scroll)
			stepped += (scroll - step + remainder) / scroll * step;
		return stepped;
	}

	//! A drum's turn, 0 .. 10
	protected static float Digit(float value)
	{
		return value - Math.Floor(value / 10) * 10;
	}

	protected void FuelDial()
	{
		float c = 64;
		Rect(0, 0, 128, 128, 0xFF050607);
		if (!m_Avionics || !m_Avionics.m_bBattery)
			return;
		for (int i = 0; i <= 8; i++)
		{
			float a = (135 + i * 270.0 / 8) * Math.DEG2RAD;
			Line(c + Math.Cos(a) * 48, c + Math.Sin(a) * 48, c + Math.Cos(a) * 59, c + Math.Sin(a) * 59, WHITE, 2);
		}
		for (int needle = 0; needle < 2; needle++)
		{
			float pounds = m_Avionics.m_fAftLeft;
			string letter = "A";
			if (needle == 1)
			{
				pounds = m_Avionics.m_fForwardRight;
				letter = "F";
			}
			float turn = (135 + Math.Clamp(pounds / 4000, 0, 1) * 270) * Math.DEG2RAD;
			Line(c, c, c + Math.Cos(turn) * 44, c + Math.Sin(turn) * 44, WHITE, 3);
			Label(c + Math.Cos(turn) * 33, c + Math.Sin(turn) * 33, letter, AMBER, 13);
		}
		int total = Math.Round(m_Avionics.m_fTotal / 10) * 10;
		Rect(34, 90, 60, 20, 0xFF000000);
		Label(64, 100, total.ToString(5), WHITE, 15);
	}

	//! The warning receiver: nose up, own aircraft in the middle, the more dangerous the closer in
	//! The radar warning receiver's face: two rings, the cross and ticks every 15 degrees, own aircraft in the
	//! Green words on the scope: whatever white line would run through them is blanked out first
	protected void ScopeText(float x, float y, string text, int size, float side = 0.5)
	{
		if (!m_bOutside)
		{
			float wide = text.Length() * size * 0.56 + 3;
			Rect(x - wide * side, y - size * 0.47, wide, size * 0.94, 0xFF000000);
		}
		Label(x, y, text, GREEN, size, side);
	}

	//! middle, the emitters in green with a diamond round the most dangerous. \param x,y top left, side its width
	protected void Scope(ISA_FC_State state, float x, float y, float side)
	{
		if (m_bOutside)
			SizedPanel(x, y, "RWR", side);
		else
			Rect(x, y, side, side, 0xFF000000);
		if (!ISA_FC_Threats.s_bOn)
			return;
		float k = side / 192;
		float cx = x + side * 0.5;
		float cy = y + side * 0.5;
		float outer = 92 * k;
		int grid = 0xFFAEB8AE;
		if (m_bOutside)
		{
			grid = GREEN;
			outer = 82 * k;      // clear of the panel's title
			cy += 7 * k;
		}
		Arc(cx, cy, outer * 0.56, 0, 360, grid);
		Arc(cx, cy, outer * 0.18, 0, 360, grid);
		for (int tick = 0; tick < 24; tick++)
		{
			float turn = Math.PI2 * tick / 24;
			float inner = 0.84;
			if (tick % 3 == 0)
				inner = 0.76;      // at every 45 degrees half as long again
			if (tick % 6 == 0)
				inner = 0.18;
			Line(cx + Math.Sin(turn) * outer * inner, cy - Math.Cos(turn) * outer * inner,
				cx + Math.Sin(turn) * outer, cy - Math.Cos(turn) * outer, grid, 1.5 * k);
		}
		for (int arm = 0; arm < 4; arm++)
		{
			float way = Math.PI2 * arm / 4;
			Line(cx + Math.Sin(way) * outer * 0.08, cy - Math.Cos(way) * outer * 0.08,
				cx + Math.Sin(way) * outer * 0.18, cy - Math.Cos(way) * outer * 0.18, GREEN, 2.5 * k);
		}
		int large = Math.Round(21 * k);
		if (m_Avionics && m_Avionics.m_bRwrTest)
		{
			SelfTestPicture(cx, cy, outer, k, ISA_FC_Sensor.Now() - m_Avionics.m_fRwrTestStart);
			return;
		}
		bool priority = m_Avionics && m_Avionics.m_bRwrPriority;
		if (priority)
			ScopeText(x + 14 * k, y + side - 12 * k, "P", large);
		float now = ISA_FC_Sensor.Now();
		bool blink = Math.Mod(now, 0.4) < 0.25;
		// in priority only the five most dangerous are shown, else sixteen
		int most = 16;
		if (priority)
			most = 5;
		int shown = 0;
		int diamond = 0;
		bool unnamed = m_Avionics && m_Avionics.m_bRwrUnknown;
		int total = Math.Min(ISA_FC_Threats.Shown(unnamed), most);
		if (total > 0 && m_Avionics && now < m_Avionics.m_fHandoffTill)
			diamond = m_Avionics.m_iHandoff % total;
		bool apart = m_Avionics && now < m_Avionics.m_fSeparateTill;
		array<float> across = {};
		array<float> down = {};
		for (int level = ISA_FC_Threat.MISSILE; level >= ISA_FC_Threat.SEARCH; level--)
		{
			foreach (ISA_FC_Threat threat : ISA_FC_Threats.s_aThreats)
			{
				if (threat.m_iLevel != level || shown >= most || !unnamed && threat.m_sSymbol == "U")
					continue;
				shown++;
				vector to = threat.m_vPosition - state.m_vPosition;
				float bearing = Math.Atan2(vector.Dot(to, state.m_vRight), vector.Dot(to, state.m_vForward));
				float radius = outer * 0.74;
				if (level != ISA_FC_Threat.SEARCH)
					radius = outer * 0.42;
				float px = cx + Math.Sin(bearing) * radius;
				float py = cy - Math.Cos(bearing) * radius;
				// turned round the scope until it is clear of those already drawn
				for (int turned = 1; apart && turned <= 20 && Crowded(across, down, px, py, 26 * k); turned++)
				{
					px = cx + Math.Sin(bearing + turned * 0.32) * radius;
					py = cy - Math.Cos(bearing + turned * 0.32) * radius;
				}
				across.Insert(px);
				down.Insert(py);
				bool launch = level == ISA_FC_Threat.MISSILE;
				// a launch flashes its circle
				if (launch && blink)
					Arc(px, py, 18 * k, 0, 360, GREEN);
				bool airborne = threat.m_sSymbol.StartsWith("^");
				string mark = threat.m_sSymbol;
				if (airborne)
					mark = mark.Substring(1, mark.Length() - 1);
				ScopeText(px, py, mark, large);
				// a radar in the air wears a hat
				if (airborne)
				{
					Stroke({px - 6 * k, py - 9 * k, px, py - 14 * k, px + 6 * k, py - 9 * k}, false, GREEN, 2 * k);
				}
				if (shown - 1 != diamond)
					continue;
				// two figures are wider than one: the diamond is kept clear of them
				float d = 17 * k;
				if (mark.Length() > 1)
					d = 23 * k;
				Stroke({px, py - d, px + d, py, px, py + d, px - d, py}, true, GREEN, 2 * k);
			}
		}
	}

	//! The receiver's self test, as the real one goes: its word, its versions, the figures round the inner
	//! circle and the letters round the outer, all of them large, then the symbols
	protected void SelfTestPicture(float cx, float cy, float outer, float k, float since)
	{
		int size = Math.Round(17 * k);
		if (since < 2)
		{
			ScopeText(cx, cy - 10 * k, "RWR", size);
			ScopeText(cx, cy + 10 * k, "SYSTEM GO", size);
			return;
		}
		if (since < 4)
		{
			array<string> names = {"F16C", "OFP", "WO", "PA", "US"};
			array<string> versions = {"", "0020", "0040", "0050", "0060"};
			int small = Math.Round(15 * k);
			for (int i = 0; i < 5; i++)
			{
				float row = cy + (i * 17 - 43) * k;
				ScopeText(cx - 36 * k, row, names[i], small, 0);
				ScopeText(cx + 40 * k, row, versions[i], small, 1);
			}
			ScopeText(cx - 36 * k, cy + 42 * k, "TEST", small, 0);
			ScopeText(cx + 12 * k, cy + 42 * k, "OK", small, 0);
			return;
		}
		if (since < 8.6)
		{
			bool large = since >= 6.6;
			int figure = Math.Round(14 * k);
			int letter = Math.Round(13 * k);
			if (large)
			{
				figure = Math.Round(19 * k);
				letter = Math.Round(17 * k);
			}
			// from the right, anticlockwise
			for (int n = 0; n < 10 && n <= (since - 4) / 0.1; n++)
			{
				float a = n * 36 * Math.DEG2RAD;
				ScopeText(cx + Math.Cos(a) * outer * 0.47, cy - Math.Sin(a) * outer * 0.47, n.ToString(), figure);
			}
			// then from the upper left, anticlockwise
			string alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
			for (int m = 0; since >= 5 && m < 26 && m <= (since - 5) / 0.06; m++)
			{
				float b = (135 + m * 360.0 / 26) * Math.DEG2RAD;
				ScopeText(cx + Math.Cos(b) * outer * 0.79, cy - Math.Sin(b) * outer * 0.79, alphabet.Substring(m, 1), letter);
			}
			return;
		}
		if (since < 8.8)
			return;
		// small at first, then large
		if (since >= 10.8)
			k *= 1.4;
		float wide = 2.5 * k;
		// a square, high and a little right
		float px = cx + outer * 0.18;
		float py = cy - outer * 0.66;
		Stroke({px - 12 * k, py - 12 * k, px + 12 * k, py - 12 * k, px + 12 * k, py + 12 * k, px - 12 * k, py + 12 * k},
			true, GREEN, wide);
		// a large diamond, low on the left
		px = cx - outer * 0.52;
		py = cy + outer * 0.38;
		float d = 22 * k;
		Stroke({px, py - d, px + d, py, px, py + d, px - d, py}, true, GREEN, wide);
		// a circle at the bottom
		Arc(cx + outer * 0.22, cy + outer * 0.66, 15 * k, 0, 360, GREEN);
		// an aerial, high on the left
		px = cx - outer * 0.56;
		py = cy - outer * 0.38;
		Arc(px, py - 5 * k, 9 * k, 0, 180, GREEN);
		Line(px, py - 5 * k, px + 7 * k, py - 13 * k, GREEN, wide);
		Line(px, py + 4 * k, px, py + 13 * k, GREEN, wide);
		Line(px - 8 * k, py + 13 * k, px + 8 * k, py + 13 * k, GREEN, wide);
		// and the mark of an aircraft at the right
		px = cx + outer * 0.88;
		Stroke({px - 7 * k, cy + 3 * k, px, cy - 5 * k, px + 7 * k, cy + 3 * k}, false, GREEN, wide);
	}

	protected bool Crowded(array<float> across, array<float> down, float px, float py, float near)
	{
		for (int i = 0; i < across.Count(); i++)
		{
			if (Math.AbsFloat(across[i] - px) < near && Math.AbsFloat(down[i] - py) < near)
				return true;
		}
		return false;
	}

	//! The buttons beside the scope: each says in its own face what it is doing
	protected void RwrKeys(bool battery, bool test)
	{
		bool on = battery && ISA_FC_Threats.s_bOn && m_Avionics;
		float now = ISA_FC_Sensor.Now();
		bool launched = false;
		foreach (ISA_FC_Threat threat : ISA_FC_Threats.s_aThreats)
		{
			if (on && threat.m_iLevel == ISA_FC_Threat.MISSILE)
				launched = true;
		}
		// an unnamed radar that is not being shown makes the UNKNOWN button flash
		bool waiting = on && !m_Avionics.m_bRwrUnknown && ISA_FC_Threats.Shown(true) > ISA_FC_Threats.Shown(false);
		bool unknown = waiting && Math.Mod(now, 0.6) < 0.35;
		bool flash = launched && (ISA_FC_Threats.s_bLaunchSeen || Math.Mod(now, 0.4) < 0.25);
		// the self test lights every one of them
		bool lamps = test || on && m_Avionics.m_bRwrTest;

		Cell(0, 832, 1);
		KeyFace("HANDOFF", "H", lamps || on && now < m_Avionics.m_fHandoffTill, lamps || on && now < m_Avionics.m_fHandoffTill, GREEN);
		Cell(64, 832, 1);
		KeyFace("MISSILE", "LAUNCH", lamps || flash, lamps || flash, 0xFFFF4020);
		Cell(128, 832, 1);
		KeyFace("PRIORITY", "OPEN", lamps || on && m_Avionics.m_bRwrPriority, lamps || on && !m_Avionics.m_bRwrPriority, GREEN);
		Cell(192, 832, 1);
		KeyFace("UNKNOWN", "U", lamps || unknown || on && m_Avionics.m_bRwrUnknown, lamps || unknown || on && m_Avionics.m_bRwrUnknown, GREEN);
		Cell(256, 832, 1);
		KeyFace("SYS TEST", "ON", lamps || on && m_Avionics.m_bRwrTest, lamps || on && m_Avionics.m_bRwrTest, GREEN);
		Cell(320, 832, 1);
		KeyFace("TGT SEP", "ON", lamps || on && now < m_Avionics.m_fSeparateTill, lamps || on && now < m_Avionics.m_fSeparateTill, GREEN);

		// no terrain following is fitted: these two only answer the lamp test
		Cell(384, 832, 1);
		LampHalf(0, 0, 64, 64, "TF FAIL", test, 0xFFFF5020, 13);
		Cell(448, 832, 1);
		LampHalf(0, 0, 64, 64, "", test, AMBER, 13);
		// the ECM ENABLE light on the miscellaneous panel: consent given and the pod ready
		Cell(832, 768, 1);
		LampHalf(0, 0, 64, 48, "ECM", test || battery && m_Avionics && m_Avionics.m_bEcmEnable, GREEN, 13);
	}

	//! 64 x 48, a word in each half
	//! On FlightGear's key, its legend painted lit: the half that is off is shaded over
	protected void KeyFace(string upper, string lower, bool upperLit, bool lowerLit, int colour)
	{
		LampHalf(0, 0, 64, 24, upper, upperLit, colour, 11);
		LampHalf(0, 24, 64, 24, lower, lowerLit, colour, 11);
	}

	//! The pilot's fault list: what has come up and is not yet acknowledged
	protected void Faults()
	{
		Rect(0, 0, 256, 80, 0xFF000000);
		if (!m_Avionics || !m_Avionics.m_bBattery)
			return;
		// the PFL: like the DED, 24 characters a line; one fault a line, system, what failed, and its state
		for (int i = 0; i < m_Avionics.m_aListed.Count() && i < 5; i++)
		{
			Mono(5, 9 + i * 15.5, PflLine(m_Avionics.m_aListed[i]), DED_COLOUR, 10.25, 13);
		}
	}

	//! From what leaves the tanks, smoothed
	protected void FuelFlow(ISA_FC_State state)
	{
		float now = GetGame().GetWorld().GetWorldTime() * 0.001;
		if (m_fFuelSeen < 0 || state.m_fFuel > m_fFuelSeen)
		{
			m_fFuelSeen = state.m_fFuel;
			m_fFuelTime = now;
			m_fFlow = 0;
			return;
		}
		float passed = now - m_fFuelTime;
		if (passed < 0.5)
			return;
		m_fFlow = (m_fFuelSeen - state.m_fFuel) / passed * 3600;
		m_fFuelSeen = state.m_fFuel;
		m_fFuelTime = now;
	}

	//------------------------------------------------------------------------------------------------
	protected void Edge(float x, float y, float side)
	{
		if (m_bOutside)
			Frame(x, y, side, side, FRAME);
	}

	protected void Panel(float x, float y, string title)
	{
		SizedPanel(x, y, title, SIZE);
	}

	protected void SizedPanel(float x, float y, string title, float side)
	{
		Rect(x, y, side, side, BACK);
		Edge(x, y, side);
		Label(x + side * 0.5, y + 14 * side / SIZE, title, WHITE, Math.Round(16 * Math.Max(0.8, side / SIZE)));
	}

	//------------------------------------------------------------------------------------------------
	protected void Engine(float x, float y, ISA_FC_State state, ISA_FC_Inputs inputs, ISA_FC_AircraftData data)
	{
		Panel(x, y, "ENG");

		// RPM: three quarters of a turn from 0 to 110 percent
		float cx = x + 90;
		float cy = y + 108;
		float radius = 60;
		Arc(cx, cy, radius, 135, 405, GREEN);
		for (int tick = 0; tick <= 11; tick++)
		{
			float a = (135 + tick * 270.0 / 11) * Math.DEG2RAD;
			Line(cx + Math.Cos(a) * (radius - 7), cy + Math.Sin(a) * (radius - 7), cx + Math.Cos(a) * radius, cy + Math.Sin(a) * radius, GREEN, 2);
		}
		float needle = (135 + Math.Clamp(state.m_fRpm / 1.1, 0, 1) * 270) * Math.DEG2RAD;
		Line(cx, cy, cx + Math.Cos(needle) * (radius - 10), cy + Math.Sin(needle) * (radius - 10), WHITE, 3);
		int rpm = Math.Round(state.m_fRpm * 100);
		Label(cx, cy + 32, rpm.ToString(), WHITE, 22);
		Label(cx, cy + 56, "RPM %", DIM, 14);

		// throttle, with the mark of military power
		float barX = x + 200;
		float barTop = y + 48;
		float barHigh = 130;
		Frame(barX, barTop, 26, barHigh, GREEN);
		float throttle = 0;
		if (inputs)
			throttle = Math.Clamp(inputs.m_fThrottle, 0, 1);
		int colour = GREEN;
		if (state.m_fAfterburner > 0.05)
			colour = AMBER;
		Rect(barX + 3, barTop + barHigh * (1 - throttle), 20, barHigh * throttle, colour);
		if (data.m_Engine.m_fThrustAfterburner > 0)
		{
			float detent = barTop + barHigh * (1 - data.m_Engine.m_fAfterburnerDetent);
			Line(barX - 6, detent, barX + 32, detent, WHITE, 2);
		}
		float throttleLabel = barTop + barHigh + 12;
		if (m_bPainted || m_bOverlay)
			throttleLabel = barTop - 12;
		Label(barX + 13, throttleLabel, "THR", DIM, 14);
		int percent = Math.Round(throttle * 100);
		Label(barX + 52, barTop + barHigh * (1 - throttle), percent.ToString(), WHITE, 15);

		string engine = "OFF";
		if (state.m_eEngine == ISA_FC_EEngineState.STARTING)
			engine = "START";
		else if (state.m_eEngine == ISA_FC_EEngineState.RUNNING)
			engine = "RUN";
		if (state.m_fAfterburner > 0.05)
		{
			int burner = Math.Round(state.m_fAfterburner * 100);
			engine = string.Format("A/B %1", burner);
		}
		int thrust = Math.Round(state.m_fThrust / 1000);
		Label(x + 14, y + 198, engine, GREEN, 17, 0);
		Label(x + SIZE - 14, y + 198, string.Format("THRUST %1 kN", thrust), GREEN, 17, 1);

		int fuel = Math.Round(state.m_fFuel);
		Label(x + 14, y + 228, "FUEL", DIM, 15, 0);
		Label(x + SIZE - 14, y + 228, string.Format("%1 kg", fuel), WHITE, 19, 1);
		float share = Math.Clamp(state.m_fFuel / Math.Max(1, data.m_Mass.m_fFuelCapacity), 0, 1);
		Frame(x + 14, y + 246, SIZE - 28, 16, GREEN);
		Rect(x + 17, y + 249, (SIZE - 34) * share, 10, GREEN);
	}

	//------------------------------------------------------------------------------------------------
	protected void Systems(float x, float y, ISA_FC_State state, ISA_FC_Inputs inputs)
	{
		if (m_bPainted || m_bOverlay)
		{
			Rect(x, y, SIZE, SIZE, BACK);
			Edge(x, y, SIZE);
			Label(x + 12, y + 14, "SYS", WHITE, 16, 0);
			// The status field has no source in this layout. Never imply a live reading.
			if (m_Avionics)
				Label(x + SIZE - 12, y + 14, "IFF --", WHITE, 12, 1);
		}
		else
			Panel(x, y, "SYS");

		// gear: nose above, the mains below. Green down, red on the way, dark up
		int gear = DIM;
		if (state.m_fGear > 0.99)
			gear = GREEN;
		else if (state.m_fGear > 0.01)
			gear = RED;
		Lamp(x + 110, y + 40, 60, 30, "NOSE", gear);
		Lamp(x + 45, y + 80, 60, 30, "LEFT", gear);
		Lamp(x + 175, y + 80, 60, 30, "RIGHT", gear);
		Label(x + SIZE * 0.5, y + 96, "GEAR", WHITE, 15);

		string flaps = "UP";
		if (inputs && inputs.m_iFlaps == 1)
			flaps = "HALF";
		else if (inputs && inputs.m_iFlaps == 2)
			flaps = "FULL";
		Label(x + 14, y + 136, "FLAPS", DIM, 15, 0);
		Frame(x + 80, y + 128, 120, 16, GREEN);
		Rect(x + 83, y + 131, 114 * Math.Clamp(state.m_fFlaps, 0, 1), 10, GREEN);
		Label(x + SIZE - 14, y + 136, flaps, WHITE, 15, 1);

		Light(x + 14, y + 166, "SPD BRK", inputs && inputs.m_bAirbrake, AMBER);
		Light(x + 146, y + 166, "PARK BRK", inputs && inputs.m_bParkingBrake, AMBER);
		Light(x + 14, y + 202, "BRAKE", inputs && inputs.m_fBrake > 0.1, AMBER);
		Light(x + 146, y + 202, "WOW", state.m_bOnGround, GREEN);
		Light(x + 14, y + 238, "ENG", state.m_eEngine == ISA_FC_EEngineState.RUNNING, GREEN);
		Light(x + 146, y + 238, "DESTROYED", state.m_bCrashed, RED);
	}

	protected void Light(float x, float y, string name, bool on, int colour)
	{
		int shown = DIM;
		if (on)
			shown = colour;
		Lamp(x, y, 120, 28, name, shown);
	}

	protected void Lamp(float x, float y, float w, float h, string name, int colour)
	{
		if (colour != DIM)
			Rect(x, y, w, h, colour);
		Frame(x, y, w, h, colour);
		int ink = BACK;
		if (colour == DIM)
			ink = DIM;
		Label(x + w * 0.5, y + h * 0.5, name, ink, 14);
	}

	//! The part of the square on the sky side of the horizon
	protected void Sky(float left, float top, float side, float hx, float hy, float upX, float upY, int skyColour = SKY)
	{
		float cornersX[4] = {left, left + side, left + side, left};
		float cornersY[4] = {top, top, top + side, top + side};
		array<float> shape = {};
		for (int i = 0; i < 4; i++)
		{
			int next = (i + 1) % 4;
			float here = (cornersX[i] - hx) * upX + (cornersY[i] - hy) * upY;
			float there = (cornersX[next] - hx) * upX + (cornersY[next] - hy) * upY;
			if (here >= 0)
			{
				shape.Insert(PX(cornersX[i]));
				shape.Insert(PY(cornersY[i]));
			}
			if ((here >= 0) != (there >= 0))
			{
				float t = here / (here - there);
				shape.Insert(PX(cornersX[i] + (cornersX[next] - cornersX[i]) * t));
				shape.Insert(PY(cornersY[i] + (cornersY[next] - cornersY[i]) * t));
			}
		}
		if (shape.Count() < 6)
			return;
		PolygonDrawCommand polygon = new PolygonDrawCommand();
		polygon.m_iColor = Paint(skyColour);
		polygon.m_Vertices = shape;
		m_aCommands.Insert(polygon);
	}

	//------------------------------------------------------------------------------------------------
	//! Compass rose with the heading up, the track over the ground and the way home
	// Fixed watermark and relative course bar in bezel coordinates.
	protected void NavReference(ISA_FC_State state, vector origin)
	{
		float x = 40;
		float y = 460;
		for (int sign = -1; sign <= 1; sign += 2)
		{
			Line(x, y, x + sign * 5, y + 10, CYAN, 1.5);
			Line(x + sign * 5, y + 10, x + sign * 10, y, CYAN, 1.5);
			Line(x + sign * 10, y, x + sign * 19, y, CYAN, 1.5);
		}
		if (!m_Avionics || m_Avionics.Point() == vector.Zero)
			return;
		vector way = m_Avionics.Point() - m_Avionics.m_vInsError - origin;
		way[1] = 0;
		if (way.LengthSq() < 1)
			return;
		float error = ISA_FC_Math.Heading(way) - ISA_FC_Math.Heading(state.m_vForward);
		if (error > 180)
			error -= 360;
		else if (error <= -180)
			error += 360;
		float bar = x + Math.Clamp(error / 90, -1, 1) * 19;
		Line(bar, y - 10, bar, y + 15, CYAN, 1.5);
	}

	protected void Navigation(float x, float y, ISA_FC_State state, vector origin)
	{
		// the horizontal situation format as the FlightGear F-16 draws it: heading up, own aircraft low (DEP) or in
		// the middle (CEN), the range scale on the left buttons, the route and steerpoints, the radar's cone
		Rect(x, y, SIZE, SIZE, BACK);
		float cx = x + SIZE * 0.5;
		float cy = y + SIZE * 0.68;
		float radius = SIZE * 0.66;
		if (m_bHsdCentred)
		{
			cy = y + SIZE * 0.5;
			radius = SIZE * 0.44;
		}
		float heading = ISA_FC_Math.Heading(state.m_vForward);
		int range = HsdRange();
		if (m_bHsdRings)
			NavigationRings(cx, cy, radius, heading);

		// the radar's scan as two lines from the aircraft
		if (m_Fc && m_bHsdFcr && m_Fc.m_Radar.m_bRadiating && m_Fc.m_Radar.IsAirMode())
		{
			float half = m_Fc.m_Radar.Azimuth() * Math.DEG2RAD;
			float reach = Math.Min(m_Fc.m_Radar.ScaleMiles() / range, 1.3) * radius;
			float centre = m_Fc.m_Radar.ScanCentre() * Math.DEG2RAD;
			Line(cx, cy, cx + Math.Sin(centre - half) * reach, cy - Math.Cos(centre - half) * reach, DIM, 1);
			Line(cx, cy, cx + Math.Sin(centre + half) * reach, cy - Math.Cos(centre + half) * reach, DIM, 1);
		}

		if (m_Avionics)
			HsdOverlays(cx, cy, radius, range, heading, origin);

		// the current steerpoint, filled
		int number = 1;
		vector point = m_vHome;
		if (m_Avionics)
		{
			point = m_Avionics.Point() - m_Avionics.m_vInsError;
			number = m_Avionics.m_iPoint;
		}
		vector way = point - origin;
		way[1] = 0;
		float miles = way.Length() / MILE;
		float bearing = 0;
		if (way.LengthSq() > 1)
			bearing = ISA_FC_Math.Heading(way);
		float turned = (bearing - heading) * Math.DEG2RAD;
		float far = miles / range * radius;
		float hx = cx + Math.Sin(turned) * far;
		float hy = cy - Math.Cos(turned) * far;
		bool havePoint = !m_Avionics || m_Avionics.Point() != vector.Zero;
		if (m_bPainted)
		{
			if (havePoint && MapVisible(hx, hy, 5))
				NavPointSymbol(hx, hy, 2.5, 5);
		}
		else if (hx > x && hx < x + SIZE && hy > y && hy < y + SIZE)
		{
			Rect(hx - 4, hy - 4, 8, 8, WHITE);
			Arc(hx, hy, 7, 0, 360, WHITE);
		}

		// the radar's targets, as on the FCR
		if (m_Fc && m_bHsdFcr)
		{
			float now = ISA_FC_Sensor.Now();
			foreach (ISA_FC_Track track : m_Fc.m_Radar.m_aTracks)
			{
				vector at = track.At(now) - origin;
				at[1] = 0;
				float t = 0;
				if (at.LengthSq() > 1)
					t = (ISA_FC_Math.Heading(at) - heading) * Math.DEG2RAD;
				float d = at.Length() / MILE / range * radius;
				float tx = cx + Math.Sin(t) * d;
				float ty = cy - Math.Cos(t) * d;
				if (tx < x + 4 || tx > x + SIZE - 4 || ty < y + 4 || ty > y + SIZE - 4)
					continue;
				int colour = WHITE;
				if (track.m_Id == m_Fc.m_Radar.m_Bug)
					colour = YELLOW;
				if (track.m_bCoasting)
					Frame(tx - 3, ty - 3, 6, 6, colour);
				else
					Rect(tx - 3, ty - 3, 6, 6, colour);
			}
		}

		// Leave the ownship symbol clear of the route and rings.
		if (m_bPainted)
			Rect(cx - 14, cy - 14, 28, 28, BACK);
		Line(cx, cy - 10, cx, cy + 9, CYAN, 1.5);
		Line(cx - 9, cy - 2, cx + 9, cy - 2, CYAN, 1.5);
		Line(cx - 4, cy + 7, cx + 4, cy + 7, CYAN, 1.5);
	}

	//! Navigation is drawn in local page coordinates. Keep all map ink inside the bezel.
	protected bool MapVisible(float x, float y, float pad)
	{
		return x >= pad && x <= SIZE - pad && y >= pad && y <= SIZE - pad;
	}

	protected bool MapAxis(float start, float delta, inout float first, inout float last)
	{
		if (Math.AbsFloat(delta) < 0.00001)
			return start >= 0 && start <= SIZE;
		float a = -start / delta;
		float b = (SIZE - start) / delta;
		first = Math.Max(first, Math.Min(a, b));
		last = Math.Min(last, Math.Max(a, b));
		return first <= last;
	}

	protected void ClippedNavLine(float x, float y, float endX, float endY, int colour = WHITE)
	{
		float first = 0;
		float last = 1;
		float dx = endX - x;
		float dy = endY - y;
		if (MapAxis(x, dx, first, last) && MapAxis(y, dy, first, last))
			Line(x + dx * first, y + dy * first, x + dx * last, y + dy * last, colour, 1);
	}

	protected void NavPointSymbol(float x, float y, float radius, float width)
	{
		LineDrawCommand dot = new LineDrawCommand();
		dot.m_iColor = Paint(WHITE);
		dot.m_fWidth = Math.Max(0.8, S(width * m_fZoom));
		dot.m_bShouldEnclose = true;
		dot.m_Vertices = {};
		for (int i = 0; i < 16; i++)
		{
			float a = i * 22.5 * Math.DEG2RAD;
			dot.m_Vertices.Insert(PX(x + Math.Cos(a) * radius));
			dot.m_Vertices.Insert(PY(y + Math.Sin(a) * radius));
		}
		m_aCommands.Insert(dot);
	}

	protected void NavigationRings(float cx, float cy, float radius, float heading)
	{
		int rings = 3;
		if (m_bHsdCentred)
			rings = 2;
		float step = radius / rings;
		for (int ring = 1; ring <= rings; ring++)
		{
			float r = step * ring;
			float ax = cx;
			float ay = cy - r;
			for (int sample = 1; sample <= 72; sample++)
			{
				float a = sample * 5 * Math.DEG2RAD;
				float bx = cx + Math.Sin(a) * r;
				float by = cy - Math.Cos(a) * r;
				ClippedNavLine(ax, ay, bx, by, HSD_RING);
				ax = bx;
				ay = by;
			}
		}
		for (int i = 0; i < 4; i++)
		{
			float angle = (i * 90 - heading) * Math.DEG2RAD;
			float dx = Math.Sin(angle);
			float dy = -Math.Cos(angle);
			float rx = cx + dx * step;
			float ry = cy + dy * step;
			if (i == 0)
			{
				float tipX = rx + dx * 10;
				float tipY = ry + dy * 10;
				ClippedNavLine(rx, ry, tipX, tipY, HSD_RING);
				ClippedNavLine(rx - dy * 4, ry + dx * 4, tipX, tipY, HSD_RING);
				ClippedNavLine(rx + dy * 4, ry - dx * 4, tipX, tipY, HSD_RING);
			}
			else
			{
				float outer = 0;
				if (i == 2)
					outer = 6;
				ClippedNavLine(rx - dx * 6, ry - dy * 6, rx + dx * outer, ry + dy * outer, HSD_RING);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The fire control radar. Air: range upward over azimuth across. Ground: the plan from above, own nose up
	protected void Radar(float x, float y, ISA_FC_State state, ISA_FC_FireControl weapons, ISA_FC_Loadout loadout, float sea)
	{
		ISA_FC_Radar radar = weapons.m_Radar;
		Rect(x, y, RADAR_SIZE, RADAR_SIZE, BACK);
		Edge(x, y, RADAR_SIZE);


		float left = x + 34;
		float top = y + 40;
		float side = RADAR_SIZE - 68;
		float bottom = top + side;
		float cx = left + side * 0.5;

		if (radar.m_eMode == ISA_FC_ERadar.AGR)
		{
			Label(cx, top + side * 0.5, "AGR", GREEN, 18);
			return;
		}
		if (!radar.m_bRadiating)
		{
			// not radiating (on the ground, or OVRD): the format stays, empty, its range marks and the antenna
			// parked, STBY over it
			for (int still = 1; still <= 3; still++)
				Line(x + RADAR_SIZE - 30, bottom - side * still / 4, x + RADAR_SIZE - 18, bottom - side * still / 4, GREEN, 2);
			Line(cx, bottom + 10, cx, bottom + 22, GREEN, 3);
			Line(cx - 6, bottom + 10, cx + 6, bottom + 10, GREEN, 3);
			Label(cx, top + 18, "STBY", GREEN, 16);
			return;
		}
		if (radar.IsCombatMode() && radar.m_Bug == RplId.Invalid())
			Label(cx, bottom - 20, "SEARCH", DIM, 14);
		if (radar.m_bSingle)
			Label(x + 140, y + 14, "STT", WHITE, 16);
		else if (radar.m_Bug != RplId.Invalid() && radar.m_eMode == ISA_FC_ERadar.RWS)
			Label(x + 140, y + 14, "SAM", WHITE, 16);

		if (radar.m_eMode == ISA_FC_ERadar.SAR)
		{
			SarPicture(left, top, side, state, weapons);
			return;
		}

		float scale = radar.ScaleMiles();
		int miles = Math.Round(scale);
		// velocity search: the top of the picture is a closing speed, not a range
		if (radar.IsVelocityPicture())
			miles = 1200;
		// the cursor's bearing and range from the bullseye, low on the left (FlightGear F-16)
		if (m_Avionics && m_Avionics.m_aPoints.Count() > 1 && !radar.IsVelocityPicture())
		{
			float ca = radar.m_fCursorAzimuth * Math.DEG2RAD;
			float cr = radar.m_fCursorRange * scale * MILE;
			vector level = ISA_FC_Radar.Level(state);
			vector across = Vector(level[2], 0, -level[0]);
			vector cursorAt = state.m_vPosition + (level * Math.Cos(ca) + across * Math.Sin(ca)) * cr;
			vector fromBull = cursorAt - (m_Avionics.m_aPoints[1] - m_Avionics.m_vInsError);
			fromBull[1] = 0;
			int bullBearing = (int)Math.Round(ISA_FC_Math.Heading(fromBull)) % 360;
			int bullMiles = Math.Round(fromBull.Length() / MILE);
			Label(x + 8, y + RADAR_SIZE - 12, bullBearing.ToString(3) + " " + bullMiles.ToString(3), CYAN, 14, 0);
		}

		bool plan = !radar.IsAirMode();
		float now = ISA_FC_Sensor.Now();
		float px, py;
		if (plan)
		{
			GroundPicture(cx, bottom, side, radar);
			for (int ring = 1; ring <= 3; ring++)
			{
				float around = side * ring / 4;
				float open = Math.Asin(Math.Min(0.866, side * 0.5 / around)) * Math.RAD2DEG;
				Arc(cx, bottom, around, 270 - open, 270 + open, DIM);
			}
			float edge = side * 0.5 / 0.866;
			Line(cx, bottom, cx - edge * 0.866, bottom - edge * 0.5, DIM, 1);
			Line(cx, bottom, cx + edge * 0.866, bottom - edge * 0.5, DIM, 1);
		}
		else
		{
			for (int mark = 1; mark <= 3; mark++)
				Line(x + RADAR_SIZE - 30, bottom - side * mark / 4, x + RADAR_SIZE - 18, bottom - side * mark / 4, GREEN, 2);
			// the azimuth limits of a narrowed scan
			if (radar.Azimuth() < 60 && !radar.IsCombatMode())
			{
				float centre = radar.ScanCentre();
				float from = cx + (centre - radar.Azimuth()) / 120 * side;
				float to = cx + (centre + radar.Azimuth()) / 120 * side;
				Line(from, top, from, bottom, DIM, 2);
				Line(to, top, to, bottom, DIM, 2);
			}
			// the horizon
			float bank = Math.Atan2(-state.m_vRight[1], state.m_vUp[1]);
			float pitch = Math.Asin(Math.Clamp(state.m_vForward[1], -1, 1)) * Math.RAD2DEG;
			float hy = top + side * 0.5 + Math.Clamp(pitch, -60, 60) / 60 * side * 0.4;
			float ax = Math.Cos(bank);
			float ay = -Math.Sin(bank);
			Line(cx - ax * 80, hy - ay * 80, cx - ax * 20, hy - ay * 20, CYAN, 1);
			Line(cx + ax * 20, hy + ay * 20, cx + ax * 80, hy + ay * 80, CYAN, 1);
		}

		// where the antenna is
		float azimuthAt = cx + Math.Clamp(radar.m_fAntennaAzimuth, -60, 60) / 120 * side;
		Line(azimuthAt, bottom + 10, azimuthAt, bottom + 22, WHITE, 3);
		Line(azimuthAt - 6, bottom + 10, azimuthAt + 6, bottom + 10, WHITE, 3);
		float elevationAt = top + side * 0.5 - Math.Clamp(radar.m_fAntennaElevation, -60, 60) / 120 * side;
		Line(x + 20, elevationAt, x + 30, elevationAt, WHITE, 3);
		Line(x + 30, elevationAt - 6, x + 30, elevationAt + 6, WHITE, 3);

		foreach (ISA_FC_Track track : radar.m_aTracks)
		{
			bool tracked = radar.m_eMode == ISA_FC_ERadar.TWS && track.m_iHits >= 2;
			bool bugged = track.m_Id == radar.m_Bug;
			vector at = track.m_vPosition;
			if (tracked || bugged)
				at = track.At(now);
			if (radar.IsVelocityPicture())
			{
				float az, el;
				ISA_FC_Radar.Angles(state, at - state.m_vPosition, false, az, el);
				float closing = radar.Closure(track) * KNOTS / 1200;
				if (Math.AbsFloat(az) > 60 || closing < 0 || closing > 1)
					continue;
				px = cx + az / 120 * side;
				py = bottom - closing * side;
			}
			else if (!RadarPoint(state, at - state.m_vPosition, scale, plan, left, bottom, side, px, py))
				continue;
			int colour = WHITE;
			if (tracked || bugged)
				colour = YELLOW;
			// Open symbols distinguish dead reckoning from a confirmed return.
			if (track.m_bCoasting)
			{
				if (track.m_fQuality < 0.4)
					colour = DIM;
				Frame(px - 4, py - 4, 8, 8, colour);
			}
			else
				Rect(px - 4, py - 4, 8, 8, colour);
			if (!plan && radar.m_eMode == ISA_FC_ERadar.RWS && !bugged)
			{
				// the hot line: below the square when it is coming
				float coming = vector.Dot(track.m_vVelocity, state.m_vPosition - at);
				if (coming > 0)
					Line(px, py + 4, px, py + 13, colour, 2);
				else
					Line(px, py - 4, px, py - 13, colour, 2);
			}
			if (tracked || bugged)
			{
				vector ahead = ISA_FC_Radar.Level(state);
				vector aside = Vector(ahead[2], 0, -ahead[0]);
				float vx = vector.Dot(track.m_vVelocity, aside);
				float vy = vector.Dot(track.m_vVelocity, ahead);
				float speed = Math.Sqrt(vx * vx + vy * vy);
				if (speed > 3)
				{
					float start = 0;
					if (track.m_bCoasting)
						start = 5;
					Line(px + vx / speed * start, py - vy / speed * start, px + vx / speed * 18, py - vy / speed * 18, colour, 2);
				}
				if (!plan)
				{
					int thousands = Math.Round((at[1] - sea) * FEET / 1000);
					float under = 16;
					foreach (ISA_FC_Flyout flyout : weapons.m_aFlyouts)
					{
						if (flyout.m_Target == track.m_Id && flyout.m_fEnded == 0)
							under = 28;
					}
					Label(px, py + under, thousands.ToString(2), colour, 12);
				}
			}
			if (bugged)
			{
				int identity = CYAN;
				if ((track.m_iFlags & ISA_FC_Target.FRIEND) != 0)
					identity = GREEN;
				else if ((track.m_iFlags & ISA_FC_Target.HOSTILE) != 0)
					identity = RED;
				Arc(px, py, 11, 0, 360, identity);
			}
		}

		MissilesOnTargets(state, weapons, scale, plan, left, bottom, side);
		if (m_bPainted && radar.IsAirMode())
		{
			ISA_FC_Flyout flyout = weapons.MissileOfInterest();
			if (flyout && flyout.m_bActive)
				Label(left + side, top - 9, "PITBULL", WHITE, 13, 1);
		}

		// what the one held is doing
		ISA_FC_Track bug = radar.Bugged();
		if (bug)
		{
			vector way = bug.At(now) - state.m_vPosition;
			vector sight = way.Normalized();
			int course = Math.Round(ISA_FC_Math.Heading(bug.m_vVelocity));
			int knots = Math.Round(bug.m_vVelocity.Length() * KNOTS);
			int closure = Math.Round(vector.Dot(state.m_vVelocity - bug.m_vVelocity, sight) * KNOTS);
			// aspect: the angle off the target's tail, to which side
			vector tail = bug.m_vVelocity * -1;
			tail.Normalize();
			vector toUs = sight * -1;
			int aspect = Math.Round(Math.Acos(Math.Clamp(vector.Dot(tail, toUs), -1, 1)) * Math.RAD2DEG / 10);
			string hand = "L";
			if (ISA_FC_Math.Cross(bug.m_vVelocity, toUs)[1] > 0)
				hand = "R";
			Label(x + 180, y + 14, string.Format("%1%2", aspect, hand), WHITE, 14, 0);
			Label(x + 226, y + 14, course.ToString(3), WHITE, 14, 0);
			Label(x + 270, y + 14, string.Format("%1K", knots), WHITE, 14, 0);
			Label(x + RADAR_SIZE - 8, y + 14, closure.ToString(), WHITE, 14, 1);
		}

		if (!radar.m_bSingle)
		{
			// the acquisition cursor, with the heights the scan covers there
			float ux = cx + radar.m_fCursorAzimuth / 120 * side;
			float uy = bottom - radar.m_fCursorRange * side;
			if (plan)
			{
				float a = radar.m_fCursorAzimuth * Math.DEG2RAD;
				ux = cx + Math.Clamp(Math.Sin(a) * radar.m_fCursorRange, -0.5, 0.5) * side;
				uy = bottom - Math.Cos(a) * radar.m_fCursorRange * side;
			}
			Line(ux - 7, uy - 9, ux - 7, uy + 9, WHITE, 2);
			Line(ux + 7, uy - 9, ux + 7, uy + 9, WHITE, 2);
			if (!plan && !radar.IsCombatMode() && !radar.IsVelocityPicture())
			{
				float low, high;
				radar.CursorCoverage(sea, low, high);
				int upper = Math.Round(high / 1000);
				int lower = Math.Round(low / 1000);
				Label(ux + 22, uy - 8, upper.ToString(), CYAN, 13);
				Label(ux + 22, uy + 8, lower.ToString(), WHITE, 13);
			}
		}

		// the designated point on the ground
		if (plan && weapons.m_bDesignated
			&& RadarPoint(state, weapons.m_vTarget - state.m_vPosition, scale, plan, left, bottom, side, px, py))
		{
			Line(px - 8, py, px + 8, py, CYAN, 2);
			Line(px, py - 8, px, py + 8, CYAN, 2);
		}

		// the launch zone along the right edge
		if (!plan && bug && weapons.m_fRangeMax > 0 && !radar.IsVelocityPicture())
		{
			float full = scale * MILE;
			float zone = x + RADAR_SIZE - 12;
			float yMax = bottom - Math.Clamp(weapons.m_fRangeMax / full, 0, 1) * side;
			float yEscape = bottom - Math.Clamp(weapons.m_fRangeEscape / full, 0, 1) * side;
			float yMin = bottom - Math.Clamp(weapons.m_fRangeMin / full, 0, 1) * side;
			Line(zone, yMin, zone, yMax, GREEN, 2);
			Line(zone - 5, yEscape, zone, yEscape, GREEN, 2);
			Line(zone - 5, yMin, zone - 5, yEscape, GREEN, 2);
			float now_ = bottom - Math.Clamp(vector.Distance(bug.At(now), state.m_vPosition) / full, 0, 1) * side;
			Line(zone - 14, now_, zone - 6, now_, WHITE, 3);
		}
	}

	//! A tail on every target a missile is on its way to, flashing once its seeker is on; a cross over the target
	//! in the last eight seconds, flashing for five more after it is over
	protected void MissilesOnTargets(ISA_FC_State state, ISA_FC_FireControl weapons, float scale, bool plan,
		float left, float bottom, float side)
	{
		if (plan)
			return;
		float now = ISA_FC_Sensor.Now();
		bool blink = Math.Mod(now, 0.5) < 0.25;
		foreach (ISA_FC_Flyout flyout : weapons.m_aFlyouts)
		{
			ISA_FC_Track track = weapons.m_Radar.Find(flyout.m_Target);
			if (!track || weapons.m_Radar.IsVelocityPicture())
				continue;
			float px, py;
			if (!RadarPoint(state, track.At(now) - state.m_vPosition, scale, plan, left, bottom, side, px, py))
				continue;
			bool over = flyout.m_fEnded != 0;
			if (!over && (flyout.m_fToActive > 0 || blink))
				Rect(px - 3, py + 6, 6, 14, WHITE);
			bool last = !over && flyout.m_fToImpact >= 0 && flyout.m_fToImpact <= 8;
			if (last || over && blink)
			{
				Line(px - 10, py - 10, px + 10, py + 10, RED, 3);
				Line(px - 10, py + 10, px + 10, py - 10, RED, 3);
			}
		}
	}

	//! The ground map under the sweep
	protected void GroundPicture(float cx, float bottom, float side, ISA_FC_Radar radar)
	{
		// moving target and sea keep the land only faintly behind them
		float strength = 1;
		if (radar.m_eMode != ISA_FC_ERadar.GM)
			strength = 0.4;
		float step = side / ISA_FC_GroundMap.RANGES;
		for (int column = 0; column < ISA_FC_GroundMap.COLUMNS; column++)
		{
			float a = (column * 3 - 60) * Math.DEG2RAD;
			float b = (column * 3 - 57) * Math.DEG2RAD;
			float sa = Math.Sin(a);
			float ca = Math.Cos(a);
			float sb = Math.Sin(b);
			float cb = Math.Cos(b);
			for (int ring = 0; ring < ISA_FC_GroundMap.RANGES; ring++)
			{
				int level = Math.Round(radar.m_Map.m_aCells[column * ISA_FC_GroundMap.RANGES + ring] * strength * 8);
				if (level <= 0)
					continue;
				float near = ring * step;
				float far = near + step;
				PolygonDrawCommand cell = new PolygonDrawCommand();
				cell.m_iColor = Phosphor(level);
				float half = side * 0.5;
				if (sa * near > half && sb * near > half || sa * near < -half && sb * near < -half)
					continue;
				cell.m_Vertices = {PX(cx + Math.Clamp(sa * near, -half, half)), PY(bottom - ca * near),
					PX(cx + Math.Clamp(sa * far, -half, half)), PY(bottom - ca * far),
					PX(cx + Math.Clamp(sb * far, -half, half)), PY(bottom - cb * far),
					PX(cx + Math.Clamp(sb * near, -half, half)), PY(bottom - cb * near)};
				m_aCommands.Insert(cell);
			}
		}
	}

	//! \param level 1..8
	protected int Phosphor(int level)
	{
		int glow = Math.ClampInt(level * 26, 0, 208);
		return 0xFF000000 | (glow / 4 << 16) | (glow << 8) | (glow / 4);
	}

	//! The synthetic aperture image, away from the aircraft upward
	protected void SarPicture(float left, float top, float side, ISA_FC_State state, ISA_FC_FireControl weapons)
	{
		ISA_FC_Radar radar = weapons.m_Radar;
		Frame(left, top, side, side, DIM);
		if (!radar.m_bImage)
			return;
		ISA_FC_SarPatch patch = radar.m_Sar;
		int cells = ISA_FC_SarPatch.CELLS;
		float size = side / cells;
		for (int row = 0; row < patch.m_iRows; row++)
		{
			float py = top + side - (row + 1) * size;
			// neighbours of one shade are drawn as one
			int from = 0;
			int level = Math.Round(patch.m_aCells[row * cells] * 8);
			for (int column = 1; column <= cells; column++)
			{
				int next = -1;
				if (column < cells)
					next = Math.Round(patch.m_aCells[row * cells + column] * 8);
				if (next == level)
					continue;
				if (level > 0)
					Rect(left + from * size, py, (column - from) * size, size, Phosphor(level));
				from = column;
				level = next;
			}
		}

		float ux = left + (radar.m_fPatchX + 0.5) * side;
		float uy = top + (0.5 - radar.m_fPatchY) * side;
		Line(ux - 14, uy, ux - 4, uy, WHITE, 2);
		Line(ux + 4, uy, ux + 14, uy, WHITE, 2);
		Line(ux, uy - 14, ux, uy - 4, WHITE, 2);
		Line(ux, uy + 4, ux, uy + 14, WHITE, 2);
		float miles = vector.Distance(radar.PatchPoint(), state.m_vPosition) / MILE;
		Label(left + side * 0.5, top + side + 14, miles.ToString(-1, 1), WHITE, 14);

		if (!weapons.m_bDesignated)
			return;
		vector way = weapons.m_vTarget - patch.m_vCentre;
		vector aside = Vector(patch.m_vAhead[2], 0, -patch.m_vAhead[0]);
		float tx = vector.Dot(way, aside) / ISA_FC_SarPatch.SIZE;
		float ty = vector.Dot(way, patch.m_vAhead) / ISA_FC_SarPatch.SIZE;
		if (Math.AbsFloat(tx) > 0.5 || Math.AbsFloat(ty) > 0.5)
			return;
		Arc(left + (tx + 0.5) * side, top + (0.5 - ty) * side, 9, 0, 360, CYAN);
	}

	//! \return false when outside the display
	protected bool RadarPoint(ISA_FC_State state, vector way, float scale, bool plan, float left, float bottom, float side,
		out float px, out float py)
	{
		float azimuth, elevation;
		ISA_FC_Radar.Angles(state, way, false, azimuth, elevation);
		float share = way.Length() / (scale * MILE);
		if (Math.AbsFloat(azimuth) > 60 || share > 1)
			return false;
		if (plan)
		{
			px = left + side * 0.5 + Math.Sin(azimuth * Math.DEG2RAD) * share * side;
			py = bottom - Math.Cos(azimuth * Math.DEG2RAD) * share * side;
			if (Math.AbsFloat(px - left - side * 0.5) > side * 0.5)
				return false;
		}
		else
		{
			px = left + side * 0.5 + azimuth / 120 * side;
			py = bottom - share * side;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The weapon page of the Maverick: what its seeker sees, from a camera of its own
	protected void MaverickPage(float x, float y, ISA_FC_State state, ISA_FC_FireControl weapons, ISA_FC_Loadout loadout)
	{
		ISA_FC_MaverickSight seeker = weapons.m_Maverick;
		float left = x + 34;
		float top = y + 40;
		float side = RADAR_SIZE - 68;
		Surround(x, y, left, top, side);
		int look = LOOK_MONO;
		if (weapons.GroundData().m_eSeeker == ISA_FC_ESeeker.HEAT_IMAGE)
			look = LOOK_WHOT;
		// ahead of and below the aircraft, so that it is not in its own picture
		vector eye = state.m_vPosition + state.m_vForward * 8 - state.m_vUp * 2;
		m_bShowVideo = true;
		Picture(m_wVideo, m_bVideo, SEEKER_CAMERA, left, top, side, state, eye, seeker.Direction(state), seeker.View(), look);

		float cx = left + side * 0.5;
		float cy = top + side * 0.5;
		// the cross with its open middle, and the gate when it holds
		Line(left + 20, cy, cx - 24, cy, GREEN, 2);
		Line(cx + 24, cy, left + side - 20, cy, GREEN, 2);
		Line(cx, top + 20, cx, cy - 24, GREEN, 2);
		Line(cx, cy + 24, cx, top + side - 20, GREEN, 2);
		if (seeker.m_bLocked)
		{
			for (int across = -1; across <= 1; across += 2)
			{
				for (int down = -1; down <= 1; down += 2)
				{
					Line(cx + across * 20, cy + down * 20, cx + across * 8, cy + down * 20, WHITE, 3);
					Line(cx + across * 20, cy + down * 20, cx + across * 20, cy + down * 8, WHITE, 3);
				}
			}
		}

		array<string> modes = {"PRE", "VIS", "BORE"};
		Label(x + 8, y + 14, modes[seeker.m_eMode], GREEN, 16, 0);
		ISA_FC_WeaponData weapon = weapons.GroundData();
		string kind = "IIR";
		if (weapon.m_eSeeker == ISA_FC_ESeeker.TELEVISION)
			kind = "CCD";
		else if (weapon.m_eSeeker == ISA_FC_ESeeker.LASER)
			kind = "LSR";
		Label(x + RADAR_SIZE * 0.5, y + 14, string.Format("%1 %2", weapons.m_sGround, kind), WHITE, 16);
		string zoom = "WIDE";
		if (seeker.m_bNarrow)
			zoom = "NARO";
		Label(x + RADAR_SIZE - 8, y + 14, zoom, GREEN, 16, 1);

		string status = seeker.m_sCue;
		if (seeker.m_bLocked)
			status = "LOCK";
		Label(x + 8, y + RADAR_SIZE - 14, status, WHITE, 16, 0);
		float miles = seeker.m_fRange / MILE;
		Label(x + RADAR_SIZE * 0.5, y + RADAR_SIZE - 14, miles.ToString(-1, 1), WHITE, 16);
		Label(x + RADAR_SIZE - 8, y + RADAR_SIZE - 14, Armed(weapons, loadout), AMBER, 16, 1);
	}

	protected string Armed(ISA_FC_FireControl weapons, ISA_FC_Loadout loadout)
	{
		string arm = "SAFE";
		if (weapons.m_bArm)
			arm = "ARM";
		return string.Format("%1 %2", loadout.Count(m_Combat, weapons.m_sGround), arm);
	}

	//! The background goes round a picture: the canvas lies over it
	protected void Surround(float x, float y, float left, float top, float side)
	{
		Rect(x, y, RADAR_SIZE, top - y, BACK);
		Rect(x, top + side, RADAR_SIZE, y + RADAR_SIZE - top - side, BACK);
		Rect(x, top, left - x, side, BACK);
		Rect(left + side, top, x + RADAR_SIZE - left - side, side, BACK);
		Edge(x, y, RADAR_SIZE);
	}

	//! One camera into one square of the screen, roll stabilised
	protected void Picture(RenderTargetWidget screen, inout bool shown, int camera, float left, float top, float side,
		ISA_FC_State state, vector eye, vector forward, float view, int look)
	{
		if (!screen)
			return;
		BaseWorld world = GetGame().GetWorld();
		vector right = ISA_FC_Math.Cross(vector.Up, forward);
		if (right.LengthSq() < 0.001)
			right = state.m_vRight;
		right.Normalize();
		vector mat[4];
		mat[0] = right;
		mat[1] = ISA_FC_Math.Cross(forward, right);
		mat[2] = forward;
		mat[3] = eye;

		world.SetCameraType(camera, CameraType.PERSPECTIVE);
		world.SetCameraVerticalFOV(camera, view);
		world.SetCameraNearPlane(camera, 5);
		world.SetCameraFarPlane(camera, GetGame().GetViewDistance());
		world.SetCameraEx(camera, mat);
		// exposed as the pilot's own eye is, else the feed burns out to white
		world.SetCameraHDRBrightness(camera, world.GetCameraHDRBrightness(world.GetCurrentCameraId()));
		Look(world, camera, look);
		FrameSlot.SetPos(screen, m_fOriginX + left * m_fZoom, m_fOriginY + top * m_fZoom);
		FrameSlot.SetSize(screen, side * m_fZoom, side * m_fZoom);
		if (m_bOverlay)
			screen.SetOpacity(OPACITIES[s_iOpacity]);
		FeedLog(world, camera, look);
		if (!shown)
		{
			screen.SetWorld(world, camera);
			screen.SetVisible(true);
			shown = true;
		}
	}

	//! To be read in the log while the picture is being got right, every 5 s
	protected void FeedLog(BaseWorld world, int camera, int look)
	{
		float now = ISA_FC_Sensor.Now();
		if (now < m_fFeedLog && look == m_iFeedLook)
			return;
		m_fFeedLog = now + 5;
		m_iFeedLook = look;
		bool hdr = Resource.Load(PICTURE_HDR).IsValid();
		bool heat = Resource.Load(PICTURE_WHOT).IsValid();
		vector seen[4];
		world.GetCamera(camera, seen);
		float height = seen[3][1] - world.GetSurfaceY(seen[3][0], seen[3][2]);
		PrintFormat("[ISA_FC] feed: eye %1 m above the ground, looking %2", height, seen[2]);
		PrintFormat("[ISA_FC] feed: camera %1, look %2, exposure %3 (eye %4), materials %5 %6, cockpit %7", camera, look,
			world.GetCameraHDRBrightness(camera), world.GetCameraHDRBrightness(world.GetCurrentCameraId()), hdr, heat, !m_bOutside);
	}

	//! Heat picture, white or black hot, or black and white
	protected void Look(BaseWorld world, int camera, int look)
	{
		bool thermal = m_Combat.m_bThermalPicture && look != LOOK_MONO;
		// tone mapping first, as in the game's sights; the sensor's own look goes over it
		world.SetCameraPostProcessEffect(camera, 10, PostProcessEffectType.HDR, PICTURE_HDR);
		if (thermal)
		{
			ResourceName palette = PICTURE_WHOT;
			if (look == LOOK_BHOT)
				palette = PICTURE_BHOT;
			world.SetCameraPostProcessEffect(camera, 12, PostProcessEffectType.None, "");
			world.SetCameraPostProcessEffect(camera, 11, PostProcessEffectType.ThermalImaging, palette);
			return;
		}
		world.SetCameraPostProcessEffect(camera, 12, PostProcessEffectType.None, "");
		world.SetCameraPostProcessEffect(camera, 11, PostProcessEffectType.Colors, PICTURE_MONO);
	}

	//------------------------------------------------------------------------------------------------
	//! The targeting pod: its picture and the symbols of the F-16C's pod page
	protected void PodPage(float x, float y, ISA_FC_State state, ISA_FC_FireControl weapons, float sea)
	{
		ISA_FC_TargetPod pod = weapons.m_Pod;
		float left = x + 34;
		float top = y + 40;
		float side = RADAR_SIZE - 68;
		float cx = left + side * 0.5;
		float cy = top + side * 0.5;
		float bottom = top + side;

		string mode = "A-G";
		if (pod.m_bAir)
			mode = "A-A";
		if (!pod.Active())
		{
			Rect(x, y, RADAR_SIZE, RADAR_SIZE, BACK);
			Edge(x, y, RADAR_SIZE);
			Label(x + 8, y + 14, "STBY", GREEN, 16, 0);
			if (!pod.Ready())
			{
				int percent = pod.Warm() * 100;
				Label(cx, cy - 12, "NOT TIMED OUT", WHITE, 18);
				Label(cx, cy + 14, string.Format("%1 %%", percent), WHITE, 18);
			}
			return;
		}

		Surround(x, y, left, top, side);
		vector eye = weapons.PodEye();
		vector forward = pod.Direction(eye);
		int look = LOOK_WHOT;
		string sensor = "WHOT";
		if (pod.m_eSensor == ISA_FC_EPodSensor.BHOT)
		{
			look = LOOK_BHOT;
			sensor = "BHOT";
		}
		else if (pod.m_eSensor == ISA_FC_EPodSensor.TV)
		{
			look = LOOK_MONO;
			sensor = "TV";
		}
		// with the inset, the heat camera is behind and the daylight camera in the middle half
		if (pod.Inset())
			look = LOOK_WHOT;
		m_bShowVideo = true;
		Picture(m_wVideo, m_bVideo, SEEKER_CAMERA, left, top, side, state, eye, forward, pod.View(), look);
		if (pod.Inset())
		{
			m_bShowInset = true;
			Picture(m_wInset, m_bInset, INSET_CAMERA, left + side * 0.25, top + side * 0.25, side * 0.5, state, eye, forward,
				pod.View() * 0.5, LOOK_MONO);
			Frame(left + side * 0.25, top + side * 0.25, side * 0.5, side * 0.5, GREEN);
		}

		Label(x + 8, y + 14, mode, GREEN, 16, 0);
		Label(cx, y + 14, sensor, GREEN, 16);
		Label(x + RADAR_SIZE - 8, y + 14, pod.ViewName(), GREEN, 16, 1);
		if (pod.m_bLst)
			Label(x + 17, y + 312, "LSS", WHITE, 13);
		if (pod.m_bSnowplow)
			Label(x + 17, y + 160, "SP", WHITE, 14);
		if (pod.m_bXr && (pod.Sharp() || Math.Mod(ISA_FC_Sensor.Now(), 0.5) < 0.3))
			Label(x + RADAR_SIZE - 17, cy, "XR", WHITE, 14);

		// the crosshairs: long while slaved, short once it holds something
		bool tracking = pod.m_eTrack != ISA_FC_EPodTrack.SLAVE;
		float reach = side * 0.46;
		if (tracking)
			reach = 40;
		Line(cx - reach, cy, cx - 12, cy, GREEN, 2);
		Line(cx + 12, cy, cx + reach, cy, GREEN, 2);
		Line(cx, cy - reach, cx, cy - 12, GREEN, 2);
		Line(cx, cy + 12, cx, cy + reach, GREEN, 2);
		if (pod.m_eTrack == ISA_FC_EPodTrack.POINT)
			Frame(cx - 18, cy - 18, 36, 36, WHITE);

		// where the turret points: top is the nose, the middle straight down
		float right = vector.Dot(forward, state.m_vRight);
		float up = vector.Dot(forward, state.m_vUp);
		float ahead = vector.Dot(forward, state.m_vForward);
		float off = Math.Min(1, Math.Acos(Math.Clamp(-up, -1, 1)) * Math.RAD2DEG / 90);
		float flat = Math.Max(0.001, Math.Sqrt(right * right + ahead * ahead));
		float sx = cx + right / flat * off * side * 0.44;
		float sy = cy - ahead / flat * off * side * 0.44;
		Line(sx - 6, sy, sx, sy - 6, WHITE, 2);
		Line(sx, sy - 6, sx + 6, sy, WHITE, 2);
		Line(sx + 6, sy, sx, sy + 6, WHITE, 2);
		Line(sx, sy + 6, sx - 6, sy, WHITE, 2);

		// north as it lies in the picture
		vector across = ISA_FC_Math.Cross(vector.Up, forward);
		if (across.LengthSq() > 0.001)
		{
			across.Normalize();
			vector over = ISA_FC_Math.Cross(forward, across);
			float nx = vector.Dot(vector.Forward, across);
			float ny = vector.Dot(vector.Forward, over);
			float px = left + side - 36;
			float py = bottom - 62;
			Line(px, py, px + nx * 24, py - ny * 24, WHITE, 2);
			Label(px + nx * 33, py - ny * 33, "N", WHITE, 13);
		}

		// the system point: map position and height
		int east = pod.m_vPoint[0] / 10;
		int north = pod.m_vPoint[2] / 10;
		int height = (pod.m_vPoint[1] - sea) * FEET;
		if (!pod.m_bAir)
		{
			Label(left + 6, top + 12, string.Format("%1 %2", east.ToString(4), north.ToString(4)), WHITE, 14, 0);
			Label(left + 6, top + 30, string.Format("%1 FT", height), WHITE, 14, 0);
		}
		// what the gap of the crosshairs measures at that distance
		int metres = 2 * pod.m_fRange * Math.Tan(pod.View() * 0.5 * Math.DEG2RAD) * 24 / side;
		Label(cx, bottom - 12, string.Format("%1 M", metres), WHITE, 13);
		float zoom = pod.m_fZoom;
		Label(left + side - 6, top + 12, zoom.ToString(-1, 1) + "X", WHITE, 14, 1);
		if (pod.m_bMasked)
			Label(cx, top + 44, "M", AMBER, 22);
		if (pod.m_bLst)
		{
			string found = "SEARCH";
			if (pod.m_bSpotFound)
				found = "DETECT";
			Label(cx, bottom - 32, found, WHITE, 14);
		}

		array<string> tracks = {"", "AREA", "POINT", "INR"};
		Label(x + 8, bottom + 14, tracks[pod.m_eTrack], WHITE, 16, 0);
		// E: reckoned, T: reckoned while holding something, L: measured by the laser
		string quality = "E";
		if (weapons.m_bLasing)
			quality = "L";
		else if (tracking)
			quality = "T";
		float miles = pod.m_fRange / MILE;
		Label(cx, bottom + 14, string.Format("%1 %2", quality, miles.ToString(-1, 1)), WHITE, 16);
		if (weapons.m_bLaserArm && (!weapons.m_bLasing || Math.Mod(ISA_FC_Sensor.Now(), 0.4) < 0.25))
			Label(x + RADAR_SIZE - 8, bottom + 14, "L", AMBER, 18, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! The display of the HARM targeting system: the radars it hears, seen from above with the nose up
	protected void HadPage(float x, float y, ISA_FC_State state, ISA_FC_FireControl weapons)
	{
		ISA_FC_Hts hts = weapons.m_Hts;
		Rect(x, y, RADAR_SIZE, RADAR_SIZE, BACK);
		Edge(x, y, RADAR_SIZE);
		Label(x + 8, y + 14, "HAD", GREEN, 16, 0);
		if (!hts.Active())
		{
			Label(x + RADAR_SIZE * 0.5, y + RADAR_SIZE * 0.5, "HTS OFF", DIM, 20);
			return;
		}
		if (!hts.Ready())
		{
			Label(x + RADAR_SIZE * 0.5, y + RADAR_SIZE * 0.5, "HTS INIT", DIM, 20);
			return;
		}

		// own aircraft below the middle, so that what is a little behind the wing line shows too
		float cx = x + RADAR_SIZE * 0.5;
		float cy = y + RADAR_SIZE * 0.72;
		float reach = RADAR_SIZE * 0.56;
		Arc(cx, cy, reach, -90 - ISA_FC_Hts.HALF_ANGLE, -90 + ISA_FC_Hts.HALF_ANGLE, DIM);
		Arc(cx, cy, reach * 0.5, -90 - ISA_FC_Hts.HALF_ANGLE, -90 + ISA_FC_Hts.HALF_ANGLE, DIM);
		Line(cx, cy - 10, cx, cy + 10, CYAN, 2);
		Line(cx - 10, cy, cx + 10, cy, CYAN, 2);
		Label(x + 8, y + 82, hts.m_iMiles.ToString(), GREEN, 15, 0);

		float now = ISA_FC_Sensor.Now();
		array<string> codes = {"S", "M", "A", "?"};
		foreach (ISA_FC_Target target : hts.m_aHeard)
		{
			vector way = target.At(now) - state.m_vPosition;
			float azimuth, elevation;
			ISA_FC_Radar.Angles(state, way, false, azimuth, elevation);
			// beyond the scale it waits at the rim
			float along = Math.Min(way.Length() / (hts.m_iMiles * MILE), 1) * reach;
			float px = cx + Math.Sin(azimuth * Math.DEG2RAD) * along;
			float py = cy - Math.Cos(azimuth * Math.DEG2RAD) * along;
			int type = (target.m_iFlags / ISA_FC_Target.TYPE) % 4;
			Label(px, py, codes[type], YELLOW, 18);
			if (target.m_Id != hts.m_Selected)
				continue;
			Frame(px - 11, py - 11, 22, 22, WHITE);
			float miles = way.Length() / MILE;
			Label(x + RADAR_SIZE * 0.5, y + RADAR_SIZE - 14,
				string.Format("%1  %2  %3", codes[type], Math.Round(azimuth), miles.ToString(-1, 1)), WHITE, 16);
		}
		Label(x + RADAR_SIZE - 8, y + 14, hts.m_aHeard.Count().ToString(), GREEN, 16, 1);
		if (weapons.HadSoi())
			Label(x + RADAR_SIZE * 0.5, y + 14, "SOI", WHITE, 16);
	}

	//------------------------------------------------------------------------------------------------
	//! The weapon page of the HARM: the radars it hears, by bearing and distance
	protected void HarmPage(float x, float y, ISA_FC_State state, ISA_FC_FireControl weapons, ISA_FC_Loadout loadout)
	{
		ISA_FC_HarmSight harm = weapons.m_Harm;
		float left = x + 34;
		float top = y + 40;
		float side = RADAR_SIZE - 68;
		float bottom = top + side;
		float cx = left + side * 0.5;
		Rect(x, y, RADAR_SIZE, RADAR_SIZE, BACK);
		Edge(x, y, RADAR_SIZE);

		string mode = "HAS";
		if (harm.m_eMode == ISA_FC_EHarm.POS)
			mode = "POS";
		Label(x + 8, y + 14, mode, GREEN, 16, 0);
		Label(x + RADAR_SIZE * 0.5, y + 14, weapons.m_sGround, WHITE, 16);
		Label(x + RADAR_SIZE - 8, y + RADAR_SIZE - 14, Armed(weapons, loadout), AMBER, 16, 1);

		// the scale reaches the farthest of what is heard
		float now = ISA_FC_Sensor.Now();
		float farthest = 0;
		foreach (ISA_FC_Target heard : harm.m_aHeard)
			farthest = Math.Max(farthest, vector.Distance(heard.At(now), state.m_vPosition) / MILE);
		int miles = 20;
		while (miles < farthest && miles < 160)
			miles *= 2;
		Label(x + 8, y + 82, miles.ToString(), GREEN, 15, 0);
		Frame(left, top, side, side, DIM);
		Line(cx, top, cx, bottom, DIM, 1);
		Line(left, top + side * 0.5, left + side, top + side * 0.5, DIM, 1);

		array<string> codes = {"S", "M", "A", "?"};
		foreach (ISA_FC_Target target : harm.m_aHeard)
		{
			vector way = target.At(now) - state.m_vPosition;
			float azimuth, elevation;
			ISA_FC_Radar.Angles(state, way, false, azimuth, elevation);
			float px = cx + Math.Clamp(azimuth / 120, -0.5, 0.5) * side;
			float py = bottom - Math.Clamp(way.Length() / (miles * MILE), 0, 1) * side;
			int type = (target.m_iFlags / ISA_FC_Target.TYPE) % 4;
			Label(px, py, codes[type], YELLOW, 18);
			if (harm.m_eMode == ISA_FC_EHarm.HAS && target.m_Id == harm.m_Selected)
				Frame(px - 11, py - 11, 22, 22, WHITE);
		}

		if (harm.m_eMode == ISA_FC_EHarm.POS && weapons.m_bDesignated)
		{
			float bearing, below;
			ISA_FC_Radar.Angles(state, weapons.m_vTarget - state.m_vPosition, false, bearing, below);
			float ux = cx + Math.Clamp(bearing / 120, -0.5, 0.5) * side;
			float uy = bottom - Math.Clamp(harm.m_fRange / (miles * MILE), 0, 1) * side;
			Line(ux - 9, uy, ux + 9, uy, CYAN, 2);
			Line(ux, uy - 9, ux, uy + 9, CYAN, 2);
		}
		if (harm.m_fRange > 0)
		{
			float range = harm.m_fRange / MILE;
			Label(x + RADAR_SIZE * 0.5, y + RADAR_SIZE - 14, range.ToString(-1, 1), WHITE, 16);
		}
		if (harm.m_bInRange)
			Label(x + 8, y + RADAR_SIZE - 14, "IN RNG", WHITE, 16, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Stores management: master mode, what is selected, what hangs where
	protected void Stores(float x, float y, ISA_FC_FireControl weapons, ISA_FC_Loadout loadout, ISA_FC_CombatData combat)
	{
		Panel(x, y, "SMS");

		array<string> modes = {"NAV", "A-A", "A-G", "DGFT", "MSL"};
		Label(x + 8, y + 14, modes[weapons.Master()], GREEN, 16, 0);
		string arm = "SAFE";
		int armColour = DIM;
		if (weapons.m_bArm)
		{
			arm = "ARM";
			armColour = AMBER;
		}
		Label(x + SIZE - 8, y + 14, arm, armColour, 16, 1);

		if (!combat || !combat.m_Arsenal || !loadout)
			return;

		string selected = "";
		string code = "";
		if (weapons.Bombs())
		{
			array<string> ways = {"CCIP", "CCRP", "STRF"};
			selected = weapons.m_sGround;
			Label(x + 8, y + 46, ways[weapons.m_eDelivery], WHITE, 16, 0);
		}
		else if (weapons.Missiles())
		{
			selected = weapons.Missile();
		}
		if (weapons.Gun())
			Label(x + SIZE - 8, y + 46, "GUN", WHITE, 16, 1);
		if (!selected.IsEmpty())
		{
			foreach (ISA_FC_StoreData store : combat.m_Arsenal.m_aStores)
			{
				if (store.m_sWeapon == selected && store.m_iCount == 1)
					code = store.m_sCode;
			}
			Label(x + SIZE * 0.5, y + 46, string.Format("%1 %2", loadout.Count(combat, selected), code), GREEN, 16);
		}

		// the inventory as the FlightGear F-16's PageSMSINV lays it out: the stations down two stairs, the left wing's
		// from the top left inward, the right wing's mirrored, the centre line at the bottom; CAT I or III at the top
		string category = "CAT I";
		if (m_Avionics && m_Avionics.m_aFaults.Contains("STORES|CONFIG"))
			category = "CAT III";
		Label(x + SIZE * 0.5, y + 70, category, WHITE, 14);
		int count = combat.m_aStations.Count();
		int middle = count / 2;
		float inset = 34;
		float spread = 26;
		float rowStep = 36;
		float centreRow = 198;
		if (m_bPainted)
		{
			inset = 26;
			spread = 8;
			rowStep = 34;
			centreRow = 196;
		}
		for (int i = 0; i < count; i++)
		{
			float px, row;
			float side = 0;
			if (i < middle)
			{
				px = x + inset + i * spread;
				row = y + 62 + i * rowStep;
			}
			else if (i == middle && count % 2 == 1)
			{
				px = x + SIZE * 0.5;
				row = y + centreRow;
				side = 0.5;
			}
			else
			{
				int fromRight = count - 1 - i;
				px = x + SIZE - inset - fromRight * spread;
				row = y + 62 + fromRight * rowStep;
				side = 1;
			}
			Label(px, row, combat.m_aStations[i].Name(), DIM, 12, side);
			if (i >= loadout.m_aStores.Count() || i >= loadout.m_aLeft.Count())
				continue;
			ISA_FC_StoreData hung = combat.m_Arsenal.Store(loadout.m_aStores[i]);
			if (!hung)
				continue;
			int colour = GREEN;
			if (!selected.IsEmpty() && loadout.WeaponOn(combat, i) == selected)
				colour = WHITE;
			string line = hung.m_sCode;
			if (hung.m_iCount > 0)
			{
				line = string.Format("%1%2", loadout.m_aLeft[i], hung.m_sCode);
				if (loadout.m_aLeft[i] == 0)
					colour = DIM;
			}
			Label(px, row + 15, line, colour, 13, side);
		}

		string ammoName = "";
		if (!combat.m_Arsenal.m_aAmmo.IsEmpty())
			ammoName = combat.m_Arsenal.Ammo(loadout.m_iAmmo).m_sName;
		if (ammoName.Length() > 3)
			ammoName = ammoName.Substring(0, 3);
		int rounds = loadout.m_iRounds / 10;
		Label(x + 8, y + 236, string.Format("%1 %2", rounds, ammoName), GREEN, 15, 0);
		Label(x + 8, y + 262, string.Format("CHAFF %1", loadout.m_iChaff), GREEN, 15, 0);
		Label(x + SIZE - 8, y + 262, string.Format("FLARE %1", loadout.m_iFlares), GREEN, 15, 1);
	}

	//------------------------------------------------------------------------------------------------
	// The formats added after the FlightGear F-16's display system (NikolaiVChr/f16, GPL-2.0): TFR, DTE, TCN and the
	// CNTL pages of the FCR and the HSD. Written anew in Enforce Script; the layout and the buttons follow FlightGear's
	//------------------------------------------------------------------------------------------------
	protected bool CntlUp(int side, int page)
	{
		return m_aCntl[side] && (page == PAGE_FCR || page == PAGE_HSD);
	}

	//! A word beside a button, boxed when lit. number as in Button()
	protected void Osb(int number, string text, bool lit, int ink = GREEN)
	{
		float x;
		float y;
		float side = 0.5;
		if (number <= 5)
		{
			x = BUTTON_AT + (number - 1) * BUTTON_STEP;
			y = 13;
		}
		else if (number <= 10)
		{
			x = 500;
			y = BUTTON_AT + (number - 6) * BUTTON_STEP;
			side = 1;
		}
		else
		{
			x = 12;
			y = BUTTON_AT + (20 - number) * BUTTON_STEP;
			side = 0;
		}
		array<string> rows = {};
		text.Split("\n", rows, false);
		if (ink == WHITE && number <= 5 && rows.Count() > 1)
			y = 22;
		for (int r = 0; r < rows.Count(); r++)
		{
			float at = y + (r - (rows.Count() - 1) * 0.5) * 17;
			int colour = ink;
			if (lit)
			{
				float width = rows[r].Length() * 10 + 8;
				float from = x - width * 0.5;
				if (side == 0)
					from = x - 4;
				else if (side == 1)
					from = x - width + 4;
				Rect(from, at - 9, width, 18, ink);
				colour = 0xFF000000;
			}
			Label(x, at, rows[r], colour, 15, side);
		}
	}

	protected void CntlLegends(int page)
	{
		if (page == PAGE_FCR)
		{
			Osb(5, "CNTL", true);
			Osb(1, "MTR\nLO", false);
			Osb(2, "ALT BLK\nOFF", false);
			Osb(3, "TGT HIS\n3", false);
			Osb(4, "LVL\n1", false);
			Osb(6, "CHAN\n1", false);
			Osb(7, "MK INT\n2", false);
			Osb(8, "BAND\nWIDE", false);
			Osb(9, "BCN DLY\n1.2", false);
			Osb(10, "DCPL", false);
			return;
		}
		Osb(5, "CNTL", false, WHITE);
		if (m_bHsdControlPage2)
		{
			Osb(10, "PAGE\n2", false, WHITE);
			Osb(2, "BULL", m_bHsdBull, WHITE);
			Osb(20, "FCR", m_bHsdFcr, WHITE);
			return;
		}
		Osb(10, "PAGE\n1", false, WHITE);
		Osb(20, "NAV1", m_bHsdRoute, WHITE);
		Osb(19, "NAV2", false, WHITE);
		Osb(18, "NAV3", false, WHITE);
		Osb(17, "RINGS", m_bHsdRings, WHITE);
		Osb(6, "LINE1", false, WHITE);
		Osb(7, "LINE2", false, WHITE);
		Osb(8, "LINE3", false, WHITE);
		Osb(9, "LINE4", false, WHITE);
	}

	//! Up and down arrows on OSB 20 and 19 with the range between them, as FlightGear draws them
	protected void RangeArrows(int miles, bool up = true, bool down = true, int ink = GREEN)
	{
		float ax = 18;
		float upY = BUTTON_AT;
		float downY = BUTTON_AT + BUTTON_STEP;
		if (up)
		{
			Line(ax - 7, upY + 5, ax, upY - 6, ink, 2);
			Line(ax, upY - 6, ax + 7, upY + 5, ink, 2);
			Line(ax + 7, upY + 5, ax - 7, upY + 5, ink, 2);
		}
		if (down)
		{
			Line(ax - 7, downY - 5, ax, downY + 6, ink, 2);
			Line(ax, downY + 6, ax + 7, downY - 5, ink, 2);
			Line(ax + 7, downY - 5, ax - 7, downY - 5, ink, 2);
		}
		Label(ax - 6, (upY + downY) * 0.5, miles.ToString(), ink, 16, 0);
	}

	//! FCR: the mode and sub mode, NORM, OVRD and CNTL along the top; range, azimuth, bars and M down the left;
	//! CONT and C Z on the right (the FlightGear F-16's PageFCR, OSB 11 to 15 there being 1 to 5 here)
	protected void FcrLegends(ISA_FC_Radar radar)
	{
		array<string> roots = {"CRM", "CRM", "CRM", "ACM", "ACM", "ACM", "GM", "GM", "GMT", "SEA", "AGR"};
		array<string> subs = {"RWS", "TWS", "VSR", "20", "60", "BORE", "", "SAR", "", "", ""};
		Osb(1, roots[radar.m_eMode], false);
		Osb(2, subs[radar.m_eMode], false);
		Osb(3, "NORM", false);
		Osb(4, "OVRD", !radar.m_bRadiating);
		Osb(5, "CNTL", false);
		int miles = Math.Round(radar.ScaleMiles());
		if (radar.IsVelocityPicture())
			miles = 1200;
		RangeArrows(miles);
		Osb(18, "A\n" + (radar.Azimuth() / 10).ToString(), false);
		Osb(17, radar.Bars().ToString() + "\nB", false);
		Osb(16, "M", false);
		Osb(6, "CONT", false);
		Osb(9, "C\nZ", false);
	}

	protected int HsdScale()
	{
		int scale = m_iHsdMiles;
		if (m_bHsdCoupled && m_Fc)
			scale = Math.Round(m_Fc.m_Radar.ScaleMiles());
		return Math.ClampInt(scale, 10, 160);
	}

	protected int HsdRange()
	{
		if (m_bHsdCentred)
			return HsdScale();
		return HsdScale() * 3 / 2;
	}

	protected void HsdLegends()
	{
		string centre = "DEP";
		if (m_bHsdCentred)
			centre = "CEN";
		Osb(1, centre, false, WHITE);
		string couple = "DCPL";
		if (m_bHsdCoupled)
			couple = "CPL";
		Osb(2, couple, false, WHITE);
		Osb(3, "NORM", false, WHITE);
		Osb(4, "MSG", false, WHITE);
		Osb(5, "CNTL", false, WHITE);
		int scale = HsdScale();
		RangeArrows(HsdRange(), scale < 160, scale > 10, WHITE);
		Osb(10, "C\nZ", false, WHITE);
	}

	//! TGP after FlightGear's FLIR format: OPER / STBY, the field of view, the picture's polarity, and on the left the
	//! laser, the snowplow and the spot tracker
	protected void TgpLegends(ISA_FC_FireControl weapons)
	{
		ISA_FC_TargetPod pod = weapons.m_Pod;
		string state = "OPER";
		if (pod.m_bOverride)
			state = "STBY";
		Osb(1, state, true);
		Osb(2, "SOI", weapons.m_eSoi == ISA_FC_ESoi.TGP);
		string fov = "WIDE";
		if (pod.m_fZoom > 3)
			fov = "NARO";
		Osb(3, fov, false);
		array<string> sensors = {"WHOT", "BHOT", "TV"};
		Osb(4, sensors[pod.m_eSensor], false);
		Osb(5, "TGP", false);
		Osb(20, "LASR", weapons.m_bLaserArm);
		Osb(18, "SP", pod.m_bSnowplow);
		Osb(17, "LST", pod.m_bLst);
	}

	//! HAD after FlightGear's PageHAS: HAS, the table, the field of view, SRCH and UFC along the top, RS on the right
	protected void HadLegends(ISA_FC_FireControl weapons)
	{
		Osb(1, "HAS", weapons.m_eSoi == ISA_FC_ESoi.HAD);
		Osb(2, "TBL1", false);
		Osb(3, string.Format("%1", weapons.m_Hts.m_iMiles), false);
		Osb(4, "SRCH", true);
		Osb(5, "UFC", false);
		Osb(7, "RS", false);
		RangeArrows(weapons.m_Hts.m_iMiles);
	}

	//! What HSD CNTL turns on: range rings, the route through the steerpoints and the bullseye (steerpoint 1)
	protected void HsdOverlays(float cx, float cy, float side, int range, float heading, vector origin)
	{
		if (m_bPainted)
		{
			// Stream the route in sequence. An empty slot breaks the line.
			bool previous = false;
			float px, py;
			for (int n = 1; n < ISA_FC_Avionics.FIRST_MARK; n++)
			{
				vector waypoint = m_Avionics.m_aPoints[n];
				if (waypoint == vector.Zero)
				{
					previous = false;
					continue;
				}
				vector offset = waypoint - m_Avionics.m_vInsError - origin;
				offset[1] = 0;
				float angle = 0;
				if (offset.LengthSq() > 1)
					angle = (ISA_FC_Math.Heading(offset) - heading) * Math.DEG2RAD;
				float distance = offset.Length() * side / (MILE * range);
				float mx = cx + Math.Sin(angle) * distance;
				float my = cy - Math.Cos(angle) * distance;
				if (m_bHsdRoute)
				{
					if (previous)
						ClippedNavLine(px, py, mx, my);
					if (n != m_Avionics.m_iPoint && MapVisible(mx, my, 4))
						NavPointSymbol(mx, my, 3.5, 1);
				}
				if (n == 1 && m_bHsdBull && MapVisible(mx, my, 12))
				{
					Arc(mx, my, 6, 0, 360, CYAN);
					Arc(mx, my, 11, 0, 360, CYAN);
				}
				px = mx;
				py = my;
				previous = true;
			}
			return;
		}
		array<float> xs = {};
		array<float> ys = {};
		for (int i = 1; i < m_Avionics.m_aPoints.Count(); i++)
		{
			vector way = m_Avionics.m_aPoints[i] - m_Avionics.m_vInsError - origin;
			way[1] = 0;
			float miles = way.Length() / MILE;
			float turned = 0;
			if (way.LengthSq() > 1)
				turned = (ISA_FC_Math.Heading(way) - heading) * Math.DEG2RAD;
			float far = miles / range * side;
			xs.Insert(cx + Math.Sin(turned) * far);
			ys.Insert(cy - Math.Cos(turned) * far);
		}
		if (m_bHsdRoute)
		{
			for (int k = 1; k < xs.Count(); k++)
			{
				if (m_Avionics.m_aPoints[k + 1] == vector.Zero || m_Avionics.m_aPoints[k] == vector.Zero)
					continue;
				if (Math.AbsFloat(xs[k] - cx) > side * 1.3 || Math.AbsFloat(ys[k] - cy) > side * 1.3)
					continue;
				Line(xs[k - 1], ys[k - 1], xs[k], ys[k], WHITE, 1);
			}
		}
		if (m_bHsdBull && xs.Count() > 0 && Math.AbsFloat(xs[0] - cx) < side && Math.AbsFloat(ys[0] - cy) < side)
		{
			Arc(xs[0], ys[0], 6, 0, 360, CYAN);
			Arc(xs[0], ys[0], 11, 0, 360, CYAN);
		}
	}

	protected void FcrControl(ISA_FC_FireControl weapons)
	{
		Rect(0, 0, RADAR_SIZE, RADAR_SIZE, BACK);
		Label(RADAR_SIZE * 0.5, RADAR_SIZE * 0.5, "FCR CNTL", DIM, 20);
	}

	protected void TfrLegends()
	{
		Osb(1, "NORM", m_iTfrMode == 1);
		Osb(2, "LPI", m_iTfrMode == 2);
		Osb(3, "STBY", m_iTfrMode == 3);
		Osb(5, "WX", m_iTfrMode == 4);
		Osb(6, "1000", m_iTfrClear >= 1000);
		Osb(7, "500", m_iTfrClear == 500);
		Osb(8, "300", m_iTfrClear == 300);
		Osb(9, "200", m_iTfrClear == 200);
		Osb(10, "VLC", m_iTfrClear < 200);
		Osb(17, "OFF", m_iTfrMode == 0);
	}

	protected void TcnLegends()
	{
		string band = "X";
		if (m_Avionics && m_Avionics.m_bTacanY)
			band = "Y";
		int channel = 0;
		if (m_Avionics)
			channel = m_Avionics.m_iTacan;
		Osb(1, "CH\n" + channel.ToString() + band, false);
		Osb(3, "T/R", false);
	}

	//! The buttons of the added formats and of the CNTL pages. \return true if the press was theirs
	protected bool MoreButton(int side, int page, int number)
	{
		if ((page == PAGE_FCR || page == PAGE_HSD) && number == 5)
		{
			m_aCntl[side] = !m_aCntl[side];
			return true;
		}
		if (page == PAGE_HSD && !m_aCntl[side])
		{
			switch (number)
			{
				case 1: m_bHsdCentred = !m_bHsdCentred; return true;
				case 2: m_bHsdCoupled = !m_bHsdCoupled; return true;
				case 20:
				case 19:
				{
					int scale = HsdScale();
					if (number == 20 && scale < 160)
					{
						m_iHsdMiles = scale * 2;
						m_bHsdCoupled = false;
					}
					else if (number == 19 && scale > 10)
					{
						m_iHsdMiles = scale / 2;
						m_bHsdCoupled = false;
					}
					return true;
				}
			}
		}
		if (page == PAGE_HSD && m_aCntl[side])
		{
			if (number == 10)
				m_bHsdControlPage2 = !m_bHsdControlPage2;
			else if (m_bHsdControlPage2)
			{
				if (number == 2)
					m_bHsdBull = !m_bHsdBull;
				if (number == 20)
					m_bHsdFcr = !m_bHsdFcr;
			}
			else if (number == 20)
				m_bHsdRoute = !m_bHsdRoute;
			else if (number == 17)
				m_bHsdRings = !m_bHsdRings;
			return true;
		}
		if (page == PAGE_FCR && m_aCntl[side])
			return true;
		if (page == PAGE_TFR)
		{
			switch (number)
			{
				case 1: m_iTfrMode = 1; break;
				case 2: m_iTfrMode = 2; break;
				case 3: m_iTfrMode = 3; break;
				case 5: m_iTfrMode = 4; break;
				case 6: m_iTfrClear = 1000; break;
				case 7: m_iTfrClear = 500; break;
				case 8: m_iTfrClear = 300; break;
				case 9: m_iTfrClear = 200; break;
				case 10: m_iTfrClear = 100; break;
				case 17: m_iTfrMode = 0; break;
			}
			return true;
		}
		if (page == PAGE_DTE)
		{
			if (number == 10)
			{
				m_bDtePage2 = !m_bDtePage2;
				return true;
			}
			if (!m_Avionics)
				return true;
			if (m_bDtePage2 && number == 4)
			{
				s_aCartridge = {};
				s_aCartridge.Copy(m_Avionics.m_aPoints);
				m_sDte = "SAVED";
			}
			else if (!m_bDtePage2 && (number == 3 || number == 20))
			{
				if (s_aCartridge && s_aCartridge.Count() == m_Avionics.m_aPoints.Count())
				{
					m_Avionics.m_aPoints.Copy(s_aCartridge);
					m_sDte = "LOADED";
				}
				else
					m_sDte = "NO DATA";
			}
			return true;
		}
		if (page == PAGE_TCN)
		{
			if (m_Avionics && number == 1)
				m_Avionics.m_bTacanY = !m_Avionics.m_bTacanY;
			return true;
		}
		return false;
	}

	//! The E-scope: the ground ahead in profile, the set clearance over it and the path the aircraft flies now.
	//! Ten miles across, two thousand feet over and under the aircraft
	protected void TfrPage(ISA_FC_State state, vector origin, float sea)
	{
		Rect(0, 0, SIZE, SIZE, BACK);
		array<string> modes = {"OFF", "NORM", "LPI", "STBY", "WX"};
		float left = 20;
		float right = SIZE - 20;
		float top = 40;
		float bottom = SIZE - 40;
		float middle = (top + bottom) * 0.5;
		float feetPerDot = 4000 / (bottom - top);
		Line(left, middle, right, middle, DIM, 1);
		Line(left, top, left, bottom, DIM, 1);
		// the marks of the miles, close at first as on FlightGear's scale: 1, 2, 4, 6, 10
		array<float> marks = {1, 2, 4, 6, 10};
		foreach (float mark : marks)
		{
			float mx = left + (right - left) * Math.Sqrt(mark / 10);
			Line(mx, bottom - 6, mx, bottom, DIM, 1);
			Label(mx, bottom + 10, mark.ToString(), DIM, 11);
		}
		Label(SIZE * 0.5, 14, "TFR " + modes[m_iTfrMode], GREEN, 15);
		if (m_iTfrMode == 0 || m_iTfrMode == 3)
		{
			Label(SIZE * 0.5, middle - 20, modes[m_iTfrMode], DIM, 18);
			return;
		}
		BaseWorld world = GetGame().GetWorld();
		vector ahead = state.m_vVelocity;
		ahead[1] = 0;
		if (ahead.LengthSq() < 1)
			ahead = state.m_vForward;
		ahead[1] = 0;
		ahead.Normalize();
		float clearance = m_iTfrClear / FEET;
		bool flyUp = false;
		array<float> ground = {};
		array<float> over = {};
		int samples = 24;
		float lastX, lastY, lastCx, lastCy;
		for (int i = 0; i <= samples; i++)
		{
			float share = i / (samples * 1.0);
			float metres = share * share * 10 * MILE;
			vector at = origin + ahead * metres;
			float surface = Math.Max(world.GetSurfaceY(at[0], at[2]), sea);
			float gx = left + (right - left) * share;
			float gy = middle - (surface - origin[1]) * FEET / feetPerDot;
			float cy = middle - (surface + clearance - origin[1]) * FEET / feetPerDot;
			gy = Math.Clamp(gy, top, bottom);
			cy = Math.Clamp(cy, top, bottom);
			if (i > 0)
			{
				Line(lastX, lastY, gx, gy, AMBER, 2);
				if (i % 2 == 0)
					Line(lastCx, lastCy, gx, cy, GREEN, 1);
			}
			lastX = gx;
			lastY = gy;
			lastCx = gx;
			lastCy = cy;
			// what the aircraft would be over there, flying as now
			float speed = Math.Max(state.m_vVelocity.Length(), 1);
			float climbs = state.m_vVelocity[1] / speed * metres;
			if (metres > 0 && metres < 3 * MILE && origin[1] + climbs < surface + clearance * 0.5)
				flyUp = true;
		}
		// the flight path, straight from the aircraft at its climb angle
		float horizontal = Math.Max(1, Math.Sqrt(state.m_vVelocity[0] * state.m_vVelocity[0] + state.m_vVelocity[2] * state.m_vVelocity[2]));
		float slope = state.m_vVelocity[1] / horizontal;
		float endY = middle - slope * 10 * MILE * FEET / feetPerDot;
		Line(left, middle, right, Math.Clamp(endY, top, bottom), WHITE, 2);
		if (flyUp)
			Label(SIZE * 0.5, middle - 40, "FLY UP", RED, 18);
		Label(right, top - 10, string.Format("SET %1", m_iTfrClear), WHITE, 13, 1);
		if (m_iTfrClear < 200)
			Label(right, top - 10, "VLC", WHITE, 13, 1);
	}

	protected void DteLegends()
	{
		Osb(1, "ON", false, WHITE);
		if (m_bDtePage2)
		{
			Osb(10, "PAGE\n2", false, WHITE);
			Osb(20, "GPS", false, WHITE);
			Osb(19, "COLR", false, WHITE);
			// Simulator extensions for route storage and the TACAN shortcut.
			Osb(4, "SAVE", false, WHITE);
			Osb(5, "TCN", false, WHITE);
			return;
		}
		Osb(10, "PAGE\n1", false, WHITE);
		Osb(2, "CLSD", false, WHITE);
		Osb(3, "LOAD", false, WHITE);
		Osb(20, "MPD", false, WHITE);
		Osb(19, "COMM", false, WHITE);
	}

	protected void DtePage()
	{
		Rect(0, 0, SIZE, SIZE, BACK);
		Label(SIZE * 0.5, SIZE * 0.33, "DTC ID", WHITE, 12);
		string id = "ISA";
		if (!s_aCartridge)
			id = "-----";
		Label(SIZE * 0.5, SIZE * 0.38, id, WHITE, 12);
		if (m_sDte != "")
			Label(SIZE * 0.5, SIZE * 0.66, m_sDte, WHITE, 12);
	}

	protected void TcnPage(ISA_FC_State state)
	{
		Rect(0, 0, SIZE, SIZE, BACK);
		if (!m_Avionics)
			return;
		Label(SIZE * 0.5, SIZE * 0.5 - 12, "MODE", WHITE, 18);
		Label(SIZE * 0.5, SIZE * 0.5 + 10, HSI_NOTES[Math.ClampInt(m_Avionics.m_iHsi, 0, HSI_NOTES.Count() - 1)], WHITE, 18);
		ISA_FC_Station station = ISA_FC_Nav.Tacan(m_Avionics.m_iTacan, m_Avionics.m_bTacanY);
		string status = "NO SIGNAL";
		if (station)
		{
			vector way = station.Beacon() - state.m_vPosition;
			way[1] = 0;
			status = station.m_sName + "  " + (way.Length() / MILE).ToString(-1, 1) + " NM";
		}
		Label(SIZE * 0.5, SIZE - 40, "STATUS", DIM, 14);
		Label(SIZE * 0.5, SIZE - 22, status, GREEN, 14);
	}

	//------------------------------------------------------------------------------------------------
	protected float PX(float x)
	{
		return S(m_fOriginX + x * m_fZoom);
	}

	protected float PY(float y)
	{
		return S(m_fOriginY + y * m_fZoom);
	}

	protected float S(float value)
	{
		return m_Workspace.DPIScale(value);
	}

	//! Page ink is independent of panel lamps, other instruments and the overlay background.
	// The cockpit render target feeds an HDR material. Direct UI bytes lift
	// dark greys into the midtones and clip the bright end of the test ramp.
	// Preserve coverage and reserve headroom for the brightest strokes.
	protected int PanelInk(int colour)
	{
		if (!m_bCockpitTarget)
			return colour;
		if (m_bGreenGlass && (colour == WHITE || colour == GREEN || colour == CYAN || colour == AMBER || colour == YELLOW || colour == RED))
			colour = 0xFF54FF6A;
		int r = (colour >> 16) & 255;
		int g = (colour >> 8) & 255;
		int b = colour & 255;
		return (colour & 0xFF000000) | (((r * r + 512) >> 10) << 16) | (((g * g + 512) >> 10) << 8) | ((b * b + 512) >> 10);
	}

	protected int Paint(int colour, bool label = false)
	{
		return PanelInk(DisplayInk(colour, label));
	}

	protected int DisplayInk(int colour, bool label)
	{
		if (m_bPainted)
		{
			if (colour == WHITE)
				return 0xFFFFFFFF;
			if (colour == DIM)
				return 0xFF8A968E;
			if (colour == GREEN)
			{
				if (label)
					return 0xFF58DCFF;
				return 0xFF5CFF80;
			}
		}
		else if (m_bOverlay && label && colour == DIM)
			return 0xFF50B66C;
		return colour;
	}

	protected void Rect(float x, float y, float w, float h, int colour)
	{
		if (w <= 0 || h <= 0)
			return;
		if (m_bOverlay && (colour == SEE_THROUGH || (colour & 0x00FFFFFF) == 0))
		{
			int alpha = (colour >> 24) & 255;
			if (colour == SEE_THROUGH)
				alpha = 255;
			colour = ARGB(Math.Round(alpha * OPACITIES[s_iOpacity]), 0, 0, 0);
		}
		else if (m_bOutside && colour == BACK)
			colour = SEE_THROUGH;
		m_aCommands.Insert(ISA_VC_Canvas.Rect(PX(x), PY(y), PX(x + w), PY(y + h), Paint(colour)));
	}

	protected void Line(float x0, float y0, float x1, float y1, int colour, float width)
	{
		float pixels = S(width * m_fZoom);
		if (m_bPainted || m_bOverlay)
			pixels = Math.Max(0.8, pixels);
		m_aCommands.Insert(ISA_VC_Canvas.Line(PX(x0), PY(y0), PX(x1), PY(y1), Paint(colour), pixels));
	}

	protected void Frame(float x, float y, float w, float h, int colour)
	{
		Line(x, y, x + w, y, colour, 2);
		Line(x + w, y, x + w, y + h, colour, 2);
		Line(x + w, y + h, x, y + h, colour, 2);
		Line(x, y + h, x, y, colour, 2);
	}

	//! Angles in degrees, clockwise from three o'clock
	protected void Arc(float x, float y, float radius, float from, float to, int colour)
	{
		int pieces = Math.Ceil((to - from) / 6);
		float step = (to - from) / pieces;
		bool whole = to - from >= 360;
		array<float> at = {};
		for (int i = 0; i <= pieces; i++)
		{
			// a whole circle ends where it began
			if (whole && i == pieces)
				break;
			float a = (from + step * i) * Math.DEG2RAD;
			at.Insert(x + Math.Cos(a) * radius);
			at.Insert(y + Math.Sin(a) * radius);
		}
		Stroke(at, whole, colour, 2);
	}

	//! A run of straight pieces drawn as one: at every bend the two meet along one edge, with no notch or step.
	//! \param at x and y of each point in turn \param closed the last joins the first
	protected void Stroke(notnull array<float> at, bool closed, int colour, float width)
	{
		int count = at.Count() / 2;
		if (count < 2)
			return;
		colour = Paint(colour);
		if (m_bPainted || m_bOverlay)
			width = Math.Max(width, 0.8 / S(m_fZoom));
		float half = width * 0.5;
		array<float> one = {};
		array<float> other = {};
		for (int i = 0; i < count; i++)
		{
			int before = i - 1;
			int after = i + 1;
			if (closed)
			{
				before = (i + count - 1) % count;
				after = (i + 1) % count;
			}
			float inX = 0;
			float inY = 0;
			float outX = 0;
			float outY = 0;
			if (before >= 0)
				Normal(at, before, i, inX, inY);
			if (after < count)
				Normal(at, i, after, outX, outY);
			if (before < 0)
			{
				inX = outX;
				inY = outY;
			}
			if (after >= count)
			{
				outX = inX;
				outY = inY;
			}
			// where the edges of the two pieces cross; a very sharp bend is not let run far out
			float sharp = Math.Max(0.25, 1 + inX * outX + inY * outY);
			float mx = (inX + outX) * half / sharp;
			float my = (inY + outY) * half / sharp;
			one.Insert(PX(at[i * 2] + mx));
			one.Insert(PY(at[i * 2 + 1] + my));
			other.Insert(PX(at[i * 2] - mx));
			other.Insert(PY(at[i * 2 + 1] - my));
		}
		int pieces = count - 1;
		if (closed)
			pieces = count;
		for (int piece = 0; piece < pieces; piece++)
		{
			int from = piece * 2;
			int to = ((piece + 1) % count) * 2;
			PolygonDrawCommand polygon = new PolygonDrawCommand();
			polygon.m_iColor = colour;
			polygon.m_Vertices = {other[from], other[from + 1], other[to], other[to + 1], one[to], one[to + 1],
				one[from], one[from + 1]};
			m_aCommands.Insert(polygon);
		}
	}

	//! The unit vector square to the piece from one point to another
	protected void Normal(array<float> at, int from, int to, out float x, out float y)
	{
		float dx = at[to * 2] - at[from * 2];
		float dy = at[to * 2 + 1] - at[from * 2 + 1];
		float length = Math.Sqrt(dx * dx + dy * dy);
		if (length < 0.0001)
			return;
		x = -dy / length;
		y = dx / length;
	}

	//! \param side 0 the text begins at the point, 0.5 it is centred on it, 1 it ends there
	protected void Label(float x, float y, string text, int colour, int size, float side = 0.5)
	{
		if (text.IsEmpty())
			return;
		colour = Paint(colour, true);
		// Widget text is drawn on top of the canvas, so the dimming veil alone cannot dim it.
		if (m_fDisplayInk < 1)
		{
			int alpha = Math.Round(m_fDisplayInk * 255);
			colour = (colour & 0x00FFFFFF) | (alpha << 24);
		}
		m_Labels.Draw(m_Workspace, m_wRoot, FONT, m_fOriginX + x * m_fZoom, m_fOriginY + y * m_fZoom,
			text, colour, Math.MaxInt(1, Math.Round(size * m_fZoom)), side, 0.5, 1);
	}
}

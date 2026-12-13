//! The rearming and refuelling screen, opened by the pilot of an aircraft standing on the ground: fuel, gun, decoys,
//! what hangs on every station and ready made loadouts, with the weight of it all, and one button that fills up
//! everything that is hung. An unarmed aircraft has the fuel only.

modded enum ChimeraMenuPreset
{
	ISA_FC_Rearm
}

class ISA_FC_RearmMenu : ChimeraMenuBase
{
	protected static const ResourceName FONT = "{D3E75BCBECEB273E}UI/Fonts/NotoSans/NotoSans-Enhanced-Regular-JP-KOR-SC-LAT.fnt";
	protected static const float WIDE = 1100;
	protected static const float HIGH = 620;
	protected static const float POUNDS = 2.20462;

	protected static const int SHADE = 0x90000000;
	protected static const int PANEL = 0xF42A3846;
	protected static const int BAR = 0xF4233040;
	protected static const int MAP = 0xFF1C2833;
	protected static const int CELL = 0xFF6E8794;
	protected static const int HEAD = 0xFF8A9298;
	protected static const int INK = 0xFF16222E;
	protected static const int TEXT = 0xFFF0F4F6;
	protected static const int EDGE = 0xFF8A9AA8;
	protected static const int KNOB = 0xFFD0D8DE;
	protected static const int GREEN = 0xFF5E8A36;
	protected static const int GREY = 0xFF98A8AC;
	protected static const int RED = 0xFFFF6050;
	protected static const int LIT = 0xFF3E5468;

	// what a place on the screen does
	protected static const int DEED_CANCEL = 1;
	protected static const int DEED_OK = 2;
	protected static const int DEED_FUEL = 3;
	protected static const int DEED_ROUNDS = 4;
	protected static const int DEED_FLARES = 5;
	protected static const int DEED_CHAFF = 6;
	protected static const int DEED_AMMO = 7;
	protected static const int DEED_LOADOUTS = 8;
	protected static const int DEED_FILL = 9;
	protected static const int DEED_CODE = 10;     // and the two after it, one for each wheel
	protected static const int DEED_STATION = 100;
	protected static const int DEED_CHOICE = 200;

	protected static ISA_FC_AircraftComponent s_Plane;

	protected WorkspaceWidget m_Workspace;
	protected Widget m_wCanvas;
	protected ref array<TextWidget> m_aTexts = {};
	protected int m_iTexts;
	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};
	protected ref array<float> m_aButtons = {};     // x, y, width, height, deed
	protected ref ISA_FC_Loadout m_Load;            // the one being put together
	protected string m_sLoadout;                    // name of the ready made one taken
	protected int m_iList = -1;                     // open list: a station, -2 the ready made loadouts, -1 none
	protected int m_iDrag;                          // slider held
	protected bool m_bDown = true;
	protected float m_fX;                           // where the pointer is
	protected float m_fY;
	protected int m_iPad = 15;                      // ways of the gamepad's pad held down, a bit each
	protected bool m_bListText;                     // the rows of the open list are being written

	//------------------------------------------------------------------------------------------------
	static bool CanOpen(ISA_FC_AircraftComponent plane)
	{
		if (!plane)
			return false;
		ISA_FC_State state = plane.GetState();
		return state.m_bOnGround && !state.m_bCrashed && state.m_vVelocity.LengthSq() < 1;
	}

	static void Open(ISA_FC_AircraftComponent plane)
	{
		MenuManager menus = GetGame().GetMenuManager();
		if (!menus || !CanOpen(plane) || menus.IsAnyMenuOpen() || menus.IsAnyDialogOpen())
			return;
		s_Plane = plane;
		menus.OpenMenu(ChimeraMenuPreset.ISA_FC_Rearm);
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		super.OnMenuOpen();
		m_Workspace = GetGame().GetWorkspace();
		Widget root = GetRootWidget();
		if (!root || !s_Plane)
			return;
		int flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wCanvas = m_Workspace.CreateWidget(WidgetType.CanvasWidgetTypeID, flags, Color.FromInt(0xFFFFFFFF), 1, root);
		FrameSlot.SetAnchorMin(m_wCanvas, 0, 0);
		FrameSlot.SetAnchorMax(m_wCanvas, 1, 1);
		FrameSlot.SetOffsets(m_wCanvas, 0, 0, 0, 0);

		// a copy of what is aboard now
		ISA_FC_CombatData combat = s_Plane.GetData().m_Combat;
		float internalFuel = s_Plane.GetData().m_Mass.m_fFuelCapacity;
		m_Load = new ISA_FC_Loadout();
		if (combat)
		{
			m_Load.Init(combat, internalFuel);
			s_Plane.GetLoadout().m_fFuel = s_Plane.GetState().m_fFuel;
			m_Load.Decode(combat, s_Plane.GetLoadout().Encode(), internalFuel);
		}
		else
		{
			m_Load.m_fFuel = s_Plane.GetState().m_fFuel;
		}

		GetGame().GetInputManager().AddActionListener(UIConstants.MENU_ACTION_BACK, EActionTrigger.DOWN, OnBack);
		// start the mouse in the middle: left where flying had it, it may lie anywhere
		int px, py;
		WidgetManager.GetMousePos(px, py);
		PrintFormat("[ISA_FC] rearm screen: mouse at %1 %2, keyboard and mouse %3", px, py,
			GetGame().GetInputManager().IsUsingMouseAndKeyboard());
		GetGame().GetInputManager().SetCursorPosition(m_Workspace.GetWidth() / 2, m_Workspace.GetHeight() / 2);
		m_fX = m_Workspace.DPIUnscale(m_Workspace.GetWidth()) * 0.5;
		m_fY = m_Workspace.DPIUnscale(m_Workspace.GetHeight()) * 0.5;
	}

	override void OnMenuClose()
	{
		GetGame().GetInputManager().RemoveActionListener(UIConstants.MENU_ACTION_BACK, EActionTrigger.DOWN, OnBack);
		m_aTexts.Clear();
		m_wCanvas = null;
		super.OnMenuClose();
	}

	protected void OnBack()
	{
		Close();
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		// rolling, shot at or out of the seat: the ground crew is gone
		if (!s_Plane || !CanOpen(s_Plane) || s_Plane.GetPilot() != SCR_PlayerController.GetLocalControlledEntity())
		{
			Close();
			return;
		}
		if (!m_wCanvas)
			return;

		InputManager input = GetGame().GetInputManager();
		input.ActivateContext("ISA_FC_RearmContext");
		bool down = input.GetActionValue("ISA_FC_UiPick") > 0.5;
		bool pressed = down && !m_bDown;
		m_bDown = down;
		if (!down)
			m_iDrag = 0;

		bool mouse = input.IsUsingMouseAndKeyboard();
		if (mouse)
		{
			int px, py;
			WidgetManager.GetMousePos(px, py);
			m_fX = m_Workspace.DPIUnscale(px);
			m_fY = m_Workspace.DPIUnscale(py);
		}
		else
		{
			PadMove(input);
		}

		Draw();

		float x = m_fX;
		float y = m_fY;
		if (m_iDrag != 0 && mouse)
			Slide(m_iDrag, x);
		if (!pressed)
			return;
		// the ones drawn last lie on top
		for (int b = m_aButtons.Count() - 5; b >= 0; b -= 5)
		{
			if (x < m_aButtons[b] || x > m_aButtons[b] + m_aButtons[b + 2] || y < m_aButtons[b + 1] || y > m_aButtons[b + 1] + m_aButtons[b + 3])
				continue;
			int deed = Math.Round(m_aButtons[b + 4]);
			// with the gamepad the sliders are moved left and right, not by pressing on them
			if (mouse || deed < DEED_FUEL || deed > DEED_CHAFF)
				Deed(deed, x);
			return;
		}
		m_iList = -1;
	}

	//------------------------------------------------------------------------------------------------
	//! One press of the pad: to the nearest button that way, or on a slider, a tenth along it
	protected void PadMove(InputManager input)
	{
		array<string> names = {"ISA_FC_PadUp", "ISA_FC_PadDown", "ISA_FC_PadLeft", "ISA_FC_PadRight"};
		int way = -1;
		for (int i = 0; i < 4; i++)
		{
			int mask = 1 << i;
			if (input.GetActionValue(names[i]) < 0.5)
				m_iPad = m_iPad & ~mask;
			else if (!(m_iPad & mask))
			{
				m_iPad = m_iPad | mask;
				way = i;
			}
		}
		if (way < 0)
			return;

		if (way >= 2 && m_iList == -1)
		{
			for (int s = 0; s + 4 < m_aButtons.Count(); s += 5)
			{
				int deed = Math.Round(m_aButtons[s + 4]);
				if (deed < DEED_FUEL || deed > DEED_CHAFF || m_fX < m_aButtons[s] || m_fX > m_aButtons[s] + m_aButtons[s + 2]
						|| m_fY < m_aButtons[s + 1] || m_fY > m_aButtons[s + 1] + m_aButtons[s + 3])
					continue;
				float step = 0.1;
				if (way == 2)
					step = -0.1;
				Slide(deed, Left() + 753 + (Share(deed) + step) * 250);
				return;
			}
		}

		float best = 100000;
		float toX = m_fX;
		float toY = m_fY;
		for (int b = 0; b + 4 < m_aButtons.Count(); b += 5)
		{
			// an open list lies over the rest: only its rows
			if (m_iList != -1 && Math.Round(m_aButtons[b + 4]) < DEED_CHOICE)
				continue;
			float cx = m_aButtons[b] + m_aButtons[b + 2] * 0.5;
			float cy = m_aButtons[b + 1] + m_aButtons[b + 3] * 0.5;
			float along = cy - m_fY;
			float aside = cx - m_fX;
			if (way >= 2)
			{
				along = cx - m_fX;
				aside = cy - m_fY;
			}
			if (way == 0 || way == 2)
				along = -along;
			if (along < 4)
				continue;
			float far = along + 2 * Math.AbsFloat(aside);
			if (far < best)
			{
				best = far;
				toX = cx;
				toY = cy;
			}
		}
		m_fX = toX;
		m_fY = toY;
	}

	//! How far along its slider
	protected float Share(int deed)
	{
		ISA_FC_CombatData combat = s_Plane.GetData().m_Combat;
		if (deed == DEED_ROUNDS)
			return m_Load.m_iRounds / Math.Max(1.0, combat.m_Gun.m_iRounds);
		if (deed == DEED_FLARES)
			return m_Load.m_iFlares / Math.Max(1.0, combat.m_iFlares);
		if (deed == DEED_CHAFF)
			return m_Load.m_iChaff / Math.Max(1.0, combat.m_iChaff);
		return m_Load.m_fFuel / Math.Max(1, Capacity());
	}

	//------------------------------------------------------------------------------------------------
	protected void Deed(int deed, float x)
	{
		ISA_FC_CombatData combat = s_Plane.GetData().m_Combat;
		if (deed >= DEED_CHOICE)
		{
			int choice = deed - DEED_CHOICE;
			if (m_iList == -2 && choice < combat.m_aPresets.Count())
			{
				m_Load.Preset(combat, combat.m_aPresets[choice]);
				m_sLoadout = combat.m_aPresets[choice].m_sName;
			}
			else if (m_iList >= 0)
			{
				array<string> choices = Choices(combat.m_aStations[m_iList]);
				if (choice < choices.Count())
					m_Load.Hang(combat, m_iList, choices[choice]);
				m_sLoadout = "";
			}
			m_iList = -1;
			m_Load.m_fFuel = Math.Min(m_Load.m_fFuel, m_Load.FuelCapacity(combat, s_Plane.GetData().m_Mass.m_fFuelCapacity));
			return;
		}
		m_iList = -1;
		if (deed >= DEED_STATION)
		{
			m_iList = deed - DEED_STATION;
		}
		else if (deed == DEED_LOADOUTS)
		{
			m_iList = -2;
		}
		else if (deed == DEED_AMMO)
		{
			m_Load.m_iAmmo = (m_Load.m_iAmmo + 1) % combat.m_Arsenal.m_aAmmo.Count();
		}
		else if (deed >= DEED_CODE && deed < DEED_CODE + 3)
			ISA_FC_Laser.s_iBombCode = ISA_FC_Laser.Turned(ISA_FC_Laser.s_iBombCode, deed - DEED_CODE + 1);
		else if (deed == DEED_FILL)
		{
			Fill();
		}
		else if (deed >= DEED_FUEL && deed <= DEED_CHAFF)
		{
			m_iDrag = deed;
			Slide(deed, x);
		}
		else if (deed == DEED_CANCEL)
		{
			Close();
		}
		else if (deed == DEED_OK)
		{
			if (combat)
			{
				s_Plane.RequestRearm(m_Load.Encode());
			}
			else
			{
				int fuel = Math.Round(m_Load.m_fFuel);
				s_Plane.RequestRearm(fuel.ToString());
			}
			Close();
		}
	}

	//! Every hung store full again, the drum, the decoys and the tanks
	protected void Fill()
	{
		ISA_FC_CombatData combat = s_Plane.GetData().m_Combat;
		float internalFuel = s_Plane.GetData().m_Mass.m_fFuelCapacity;
		if (!combat)
		{
			m_Load.m_fFuel = internalFuel;
			return;
		}
		for (int i = 0; i < m_Load.m_aStores.Count(); i++)
			m_Load.Hang(combat, i, m_Load.m_aStores[i]);
		m_Load.m_iRounds = combat.m_Gun.m_iRounds;
		m_Load.m_iFlares = combat.m_iFlares;
		m_Load.m_iChaff = combat.m_iChaff;
		m_Load.m_fFuel = m_Load.FuelCapacity(combat, internalFuel);
	}

	protected void Slide(int deed, float x)
	{
		float left = Left() + 745;
		float share = Math.Clamp((x - left - 8) / 250, 0, 1);
		ISA_FC_CombatData combat = s_Plane.GetData().m_Combat;
		if (deed == DEED_FUEL)
			m_Load.m_fFuel = share * Capacity();
		else if (deed == DEED_ROUNDS)
			m_Load.m_iRounds = Math.Round(share * combat.m_Gun.m_iRounds);
		else if (deed == DEED_FLARES)
			m_Load.m_iFlares = Math.Round(share * combat.m_iFlares);
		else if (deed == DEED_CHAFF)
			m_Load.m_iChaff = Math.Round(share * combat.m_iChaff);
	}

	//! What a station takes, nothing first
	protected array<string> Choices(ISA_FC_StationData station)
	{
		array<string> choices = {};
		station.m_sAllowed.Split(",", choices, true);
		choices.InsertAt("", 0);
		return choices;
	}

	protected float Capacity()
	{
		float internalFuel = s_Plane.GetData().m_Mass.m_fFuelCapacity;
		if (!s_Plane.GetData().m_Combat)
			return internalFuel;
		return m_Load.FuelCapacity(s_Plane.GetData().m_Combat, internalFuel);
	}

	protected float Left()
	{
		return (m_Workspace.DPIUnscale(m_Workspace.GetWidth()) - WIDE) * 0.5;
	}

	//------------------------------------------------------------------------------------------------
	protected void Draw()
	{
		m_aCommands.Clear();
		m_aButtons.Clear();
		m_iTexts = 0;

		ISA_FC_AircraftData data = s_Plane.GetData();
		ISA_FC_CombatData combat = data.m_Combat;
		float screenW = m_Workspace.DPIUnscale(m_Workspace.GetWidth());
		float screenH = m_Workspace.DPIUnscale(m_Workspace.GetHeight());
		float left = Left();
		float top = (screenH - HIGH) * 0.5;

		Rect(0, 0, screenW, screenH, SHADE);
		Rect(left, top, WIDE, HIGH, PANEL);
		Label(left + 16, top + 28, data.m_sName + "  REARM / REFUEL", TEXT, 22, 0);
		Label(left + WIDE - 24, top + 28, "X", TEXT, 20);
		Button(left + WIDE - 44, top + 8, 40, 40, DEED_CANCEL);

		// the sliders
		float x = left + 590;
		Slider(x, top + 70, "FUEL", m_Load.m_fFuel / Math.Max(1, Capacity()), string.Format("%1 lb", Math.Round(m_Load.m_fFuel * POUNDS)), DEED_FUEL);
		if (combat)
			Armament(left, top, x, combat);

		Rect(x, top + 350, 495, 44, GREEN);
		Label(x + 247, top + 372, "REARM / REFUEL ALL", TEXT, 18);
		Button(x, top + 350, 495, 44, DEED_FILL);

		Foot(left, top, data, combat);
		if (combat)
			Lists(left, top, combat);

		for (int i = m_iTexts; i < m_aTexts.Count(); i++)
			m_aTexts[i].SetVisible(false);
		Pointer();
		CanvasWidget.Cast(m_wCanvas).SetDrawCommands(m_aCommands);
	}

	//! An arrow of our own where the mouse is: the game's cursor does not always appear over this screen
	protected void Pointer()
	{
		float x = m_fX;
		float y = m_fY;
		Line(x, y, x, y + 18, 0xFF000000, 5);
		Line(x, y, x + 12, y + 13, 0xFF000000, 5);
		Line(x, y + 18, x + 12, y + 13, 0xFF000000, 5);
		Line(x, y, x, y + 18, 0xFFFFFFFF, 2);
		Line(x, y, x + 12, y + 13, 0xFFFFFFFF, 2);
		Line(x, y + 18, x + 12, y + 13, 0xFFFFFFFF, 2);
	}

	protected void Armament(float left, float top, float x, ISA_FC_CombatData combat)
	{
		PylonMap(left + 16, top + 60, combat);
		Stations(left + 16, top + 350, combat);

		Slider(x, top + 100, "GUN AMMO", m_Load.m_iRounds / Math.Max(1.0, combat.m_Gun.m_iRounds), m_Load.m_iRounds.ToString(), DEED_ROUNDS);
		Label(x, top + 144, "AMMO TYPE", TEXT, 16, 0);
		Frame(x + 155, top + 132, 340, 26, EDGE);
		Label(x + 163, top + 145, combat.m_Arsenal.Ammo(m_Load.m_iAmmo).m_sName, TEXT, 15, 0);
		Button(x + 155, top + 132, 340, 26, DEED_AMMO);
		Slider(x, top + 172, "FLARE", m_Load.m_iFlares / Math.Max(1.0, combat.m_iFlares), m_Load.m_iFlares.ToString(), DEED_FLARES);
		Slider(x, top + 202, "CHAFF", m_Load.m_iChaff / Math.Max(1.0, combat.m_iChaff), m_Load.m_iChaff.ToString(), DEED_CHAFF);

		Label(x, top + 276, "SELECT LOADOUT:", TEXT, 16, 0);
		Frame(x, top + 292, 495, 28, EDGE);
		Label(x + 8, top + 306, m_sLoadout, TEXT, 15, 0);
		Label(x + 482, top + 306, "v", TEXT, 14);
		Button(x, top + 292, 495, 28, DEED_LOADOUTS);
	}

	//! Weights and the two buttons
	protected void Foot(float left, float top, ISA_FC_AircraftData data, ISA_FC_CombatData combat)
	{
		float foot = top + HIGH - 70;
		Rect(left, foot, WIDE, 70, BAR);
		Rect(left + 16, foot + 18, 160, 38, GREY);
		Label(left + 96, foot + 37, "CANCEL", TEXT, 18);
		Button(left + 16, foot + 18, 160, 38, DEED_CANCEL);
		Rect(left + WIDE - 176, foot + 18, 160, 38, GREEN);
		Label(left + WIDE - 96, foot + 37, "OK", TEXT, 18);
		Button(left + WIDE - 176, foot + 18, 160, 38, DEED_OK);

		// the laser code of bombs and laser missiles: the first digit is fixed, a click turns one of the others
		if (combat)
		{
			Label(left + 212, foot + 37, "BOMB CODE   1", TEXT, 16, 0);
			for (int digit = 1; digit <= 3; digit++)
			{
				int place = 100;
				if (digit == 2)
					place = 10;
				else if (digit == 3)
					place = 1;
				float at = left + 320 + digit * 28;
				Rect(at, foot + 22, 24, 30, GREY);
				Label(at + 12, foot + 37, (ISA_FC_Laser.s_iBombCode / place % 10).ToString(), TEXT, 18);
				Button(at, foot + 22, 24, 30, DEED_CODE + digit - 1);
			}
		}

		float mass = data.m_Mass.m_fEmptyMass + data.m_Mass.m_fPayload + m_Load.m_fFuel;
		if (combat)
			mass += m_Load.Mass(combat);
		int total = Math.Round(mass * POUNDS);
		int most = Math.Round(data.m_Mass.m_fMaxMass * POUNDS);
		int colour = TEXT;
		if (total > most)
			colour = RED;
		Label(left + 440, foot + 28, "TOTAL WEIGHT", TEXT, 16, 1);
		Label(left + 550, foot + 28, string.Format("%1 / %2", total, most), colour, 21);
		Label(left + 550, foot + 54, "lbs", TEXT, 14);
		Label(left + 660, foot + 28, "MAXIMUM WEIGHT", TEXT, 16, 0);
	}

	//! The aircraft from ahead, with the stations under the wing
	//! Where on the aircraft the stations are, seen from above with the nose up: made from their positions alone,
	//! so it serves any airframe
	protected void PylonMap(float x, float y, ISA_FC_CombatData combat)
	{
		Rect(x, y, 540, 270, MAP);
		float cx = x + 270;
		int count = combat.m_aStations.Count();
		if (count == 0)
			return;

		// from left to right, whatever order they are listed in
		array<int> order = {};
		float widest = 0.1;
		float front = -1000;
		float back = 1000;
		for (int i = 0; i < count; i++)
		{
			vector at = combat.m_aStations[i].m_vPosition;
			widest = Math.Max(widest, Math.AbsFloat(at[0]));
			front = Math.Max(front, at[2]);
			back = Math.Min(back, at[2]);
			int place = 0;
			while (place < order.Count() && combat.m_aStations[order[place]].m_vPosition[0] <= at[0])
				place++;
			order.InsertAt(i, place);
		}

		float wide = Math.Min(54, 500 / count - 3);
		float gap = wide + 4;
		array<float> across = {};
		array<float> down = {};
		foreach (int station : order)
		{
			vector position = combat.m_aStations[station].m_vPosition;
			across.Insert(cx + position[0] / widest * 232);
			float aft = 0.5;
			if (front - back > 0.01)
				aft = (front - position[2]) / (front - back);
			down.Insert(y + 80 + aft * 120);
		}
		// pushed apart where they would lie on one another, as much to the left as to the right
		array<float> pushed = {};
		pushed.Copy(across);
		for (int a = 1; a < count; a++)
			pushed[a] = Math.Max(pushed[a], pushed[a - 1] + gap);
		for (int b = count - 2; b >= 0; b--)
			across[b] = Math.Min(across[b], across[b + 1] - gap);
		for (int c = 0; c < count; c++)
			across[c] = (across[c] + pushed[c]) * 0.5;

		// the centre line with the nose, and the wing as the line through the stations
		Line(cx, y + 22, cx, y + 248, EDGE, 1);
		Line(cx - 8, y + 34, cx, y + 20, TEXT, 3);
		Line(cx, y + 20, cx + 8, y + 34, TEXT, 3);
		Label(x + 14, y + 20, "L", EDGE, 16);
		Label(x + 526, y + 20, "R", EDGE, 16);
		// the named stations, such as that of the targeting pod, are not part of the wing
		int last = -1;
		for (int d = 0; d < count; d++)
		{
			if (!combat.m_aStations[order[d]].m_sLabel.IsEmpty())
				continue;
			if (last >= 0)
				Line(across[last], down[last], across[d], down[d], EDGE, 2);
			last = d;
		}

		for (int e = 0; e < count; e++)
		{
			int index = order[e];
			float left = across[e] - wide * 0.5;
			float top = down[e] - 24;
			ISA_FC_StoreData store = combat.m_Arsenal.Store(m_Load.m_aStores[index]);
			int fill = INK;
			if (store)
				fill = CELL;
			if (m_iList == index)
				fill = LIT;
			Rect(left, top, wide, 48, fill);
			Frame(left, top, wide, 48, EDGE);
			Label(across[e], top + 13, combat.m_aStations[index].Name(), TEXT, 15);
			if (store)
			{
				int shade = TEXT;
				if (store.m_iCount > 0 && m_Load.m_aLeft[index] < store.m_iCount)
					shade = RED;
				Label(across[e], top + 34, store.m_sCode, shade, 11);
			}
			Button(left, top, wide, 48, DEED_STATION + index);
		}
	}

	protected void Stations(float x, float y, ISA_FC_CombatData combat)
	{
		int count = combat.m_aStations.Count();
		float width = 540.0 / count;
		// left wing on the left, as on the map above
		for (int i = 0; i < count; i++)
		{
			float at = x + i * width;
			Rect(at + 1, y, width - 2, 24, HEAD);
			Label(at + width * 0.5, y + 12, combat.m_aStations[i].Name(), TEXT, 15);
			int back = CELL;
			if (m_iList == i)
				back = LIT;
			Rect(at + 1, y + 25, width - 2, 70, back);
			ISA_FC_StoreData store = combat.m_Arsenal.Store(m_Load.m_aStores[i]);
			if (store)
			{
				Label(at + width * 0.5, y + 48, store.m_sCode, TEXT, 12);
				if (store.m_iCount > 0)
				{
					int shade = TEXT;
					if (m_Load.m_aLeft[i] < store.m_iCount)
						shade = RED;
					Label(at + width * 0.5, y + 72, string.Format("x%1", m_Load.m_aLeft[i]), shade, 14);
				}
			}
			Button(at + 1, y, width - 2, 95, DEED_STATION + i);
		}
	}

	//! The open list, over everything
	protected void Lists(float left, float top, ISA_FC_CombatData combat)
	{
		array<string> rows = {};
		float x = left + 590;
		float y = top + 322;
		if (m_iList == -2)
		{
			foreach (ISA_FC_PresetData preset : combat.m_aPresets)
				rows.Insert(preset.m_sName);
		}
		else if (m_iList >= 0)
		{
			foreach (string id : Choices(combat.m_aStations[m_iList]))
			{
				ISA_FC_StoreData store = combat.m_Arsenal.Store(id);
				if (store)
					rows.Insert(store.m_sName);
				else
					rows.Insert("EMPTY");
			}
			y = top + 60;
		}
		if (rows.IsEmpty())
			return;
		// a long list is set closer, so that it stays on the panel
		float step = Math.Min(28, (HIGH - 70) / rows.Count());
		Rect(x, y, 495, rows.Count() * step + 8, BAR);
		Frame(x, y, 495, rows.Count() * step + 8, EDGE);
		m_bListText = true;
		for (int i = 0; i < rows.Count(); i++)
		{
			Label(x + 12, y + 4 + (i + 0.5) * step, rows[i], TEXT, 16, 0);
			Button(x, y + 4 + i * step, 495, step, DEED_CHOICE + i);
		}
		m_bListText = false;
	}

	protected void Slider(float x, float y, string name, float share, string value, int deed)
	{
		Label(x, y + 12, name, TEXT, 16, 0);
		Frame(x + 155, y, 266, 24, EDGE);
		float at = x + 155 + Math.Clamp(share, 0, 1) * 250;
		Rect(at, y + 4, 16, 16, KNOB);
		Label(x + 430, y + 12, value, TEXT, 15, 0);
		Button(x + 155, y, 266, 24, deed);
	}

	//------------------------------------------------------------------------------------------------
	protected void Button(float x, float y, float w, float h, int deed)
	{
		m_aButtons.Insert(x);
		m_aButtons.Insert(y);
		m_aButtons.Insert(w);
		m_aButtons.Insert(h);
		m_aButtons.Insert(deed);
	}

	protected float S(float value)
	{
		return m_Workspace.DPIScale(value);
	}

	//! Texts are widgets above the canvas: under an open list they are not drawn
	protected bool Covered(float x, float y)
	{
		if (m_iList == -1)
			return false;
		float left = Left() + 590;
		float top = (m_Workspace.DPIUnscale(m_Workspace.GetHeight()) - HIGH) * 0.5;
		if (x < left || x > left + 495)
			return false;
		if (m_iList == -2)
			return y > top + 322 && y < top + 330 + s_Plane.GetData().m_Combat.m_aPresets.Count() * 28;
		int rows = Choices(s_Plane.GetData().m_Combat.m_aStations[m_iList]).Count();
		return y > top + 60 && y < top + 68 + rows * Math.Min(28, (HIGH - 70) / rows);
	}

	protected void Rect(float x, float y, float w, float h, int colour)
	{
		PolygonDrawCommand polygon = new PolygonDrawCommand();
		polygon.m_iColor = colour;
		polygon.m_Vertices = {S(x), S(y), S(x + w), S(y), S(x + w), S(y + h), S(x), S(y + h)};
		m_aCommands.Insert(polygon);
	}

	protected void Line(float x0, float y0, float x1, float y1, int colour, float width)
	{
		LineDrawCommand line = new LineDrawCommand();
		line.m_iColor = colour;
		line.m_fWidth = S(width);
		line.m_Vertices = {S(x0), S(y0), S(x1), S(y1)};
		m_aCommands.Insert(line);
	}

	protected void Frame(float x, float y, float w, float h, int colour)
	{
		Line(x, y, x + w, y, colour, 2);
		Line(x + w, y, x + w, y + h, colour, 2);
		Line(x + w, y + h, x, y + h, colour, 2);
		Line(x, y + h, x, y, colour, 2);
	}

	//! \param side 0 the text begins at the point, 0.5 it is centred on it, 1 it ends there
	protected void Label(float x, float y, string text, int colour, int size, float side = 0.5)
	{
		// the list itself is drawn after what it covers, so its own rows are the later ones
		if (Covered(x, y) && !m_bListText)
			return;
		if (m_iTexts >= m_aTexts.Count())
		{
			int flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
			TextWidget made = TextWidget.Cast(m_Workspace.CreateWidget(WidgetType.TextWidgetTypeID, flags, Color.FromInt(colour), 2, GetRootWidget()));
			FrameSlot.SetAnchorMin(made, 0, 0);
			FrameSlot.SetAnchorMax(made, 0, 0);
			FrameSlot.SetSizeToContent(made, true);
			made.SetFont(FONT);
			m_aTexts.Insert(made);
		}
		TextWidget widget = m_aTexts[m_iTexts];
		m_iTexts++;
		widget.SetVisible(true);
		widget.SetExactFontSize(size);
		widget.SetColorInt(colour);
		widget.SetText(text);
		FrameSlot.SetAlignment(widget, side, 0.5);
		FrameSlot.SetPos(widget, x, y);
	}
}

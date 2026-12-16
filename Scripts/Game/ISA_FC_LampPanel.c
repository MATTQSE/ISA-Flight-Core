//! Per-seat indications derived from the simulated aircraft. No shared acknowledgement latch.
class ISA_FC_Annunciators
{
	static const int FUEL = 1;
	static const int GEN_L = 2;
	static const int GEN_R = 4;
	static const int HYD_L = 8;
	static const int HYD_R = 16;
	static const int CANOPY = 32;
	static const int CABIN = 64;
	static const int CHECK_GEAR = 128;
	static const int ENGINE = 256;
	static const int MASTER = 512;
	static const int GEAR = 1024;
	static const int HALF_FLAPS = 2048;
	static const int FULL_FLAPS = 4096;
	static const int HOOK = 8192;
	static const int NAV = 16384;
	static const int INST = 32768;
	static const int AP = 65536;

	int m_iLights;
	bool m_bTest;
	protected int m_iFaults;
	protected bool m_bMaster;

	void Acknowledge()
	{
		m_bMaster = false;
	}

	void Update(ISA_FC_State state, ISA_FC_DisplayStation station, bool displays)
	{
		ISA_FC_TwinSystems twin = state.m_Twin;
		if (!twin || !twin.BatteryPower())
		{
			m_iLights = 0;
			m_iFaults = 0;
			m_bMaster = false;
			return;
		}
		int faults;
		if (state.m_fFuel * ISA_FC_Avionics.POUNDS < station.m_Keypad.m_Nav.m_iBingo) faults |= FUEL;
		if (!twin.Generator(false)) faults |= GEN_L;
		if (!twin.Generator(true)) faults |= GEN_R;
		if (twin.Pressure(false) < 1200) faults |= HYD_L;
		if (twin.Pressure(true) < 1200) faults |= HYD_R;
		if (twin.m_fCabinFeet > 10000) faults |= CABIN;
		if (!state.m_bOnGround)
		{
			if (state.m_fCanopy > 0.02) faults |= CANOPY;
			if (state.m_fGear < 0.95 && state.m_fFlaps > 0.75) faults |= CHECK_GEAR;
			if (state.m_eEngine != ISA_FC_EEngineState.RUNNING) faults |= ENGINE;
		}
		if (faults & ~m_iFaults) m_bMaster = true;
		if (!faults) m_bMaster = false;
		m_iFaults = faults;
		m_iLights = faults;
		if (m_bMaster) m_iLights |= MASTER;
		if (state.m_fGear >= 0.99) m_iLights |= GEAR;
		if (state.m_fFlaps >= 0.49) m_iLights |= HALF_FLAPS;
		if (state.m_fFlaps >= 0.99) m_iLights |= FULL_FLAPS;
		if (state.m_fHook >= 0.99) m_iLights |= HOOK;
		if (twin.m_bAutopilot) m_iLights |= AP;
		if (displays)
		{
			if (station.m_iSteering == 9) m_iLights |= INST;
			else m_iLights |= NAV;
		}
		if (m_bTest) m_iLights = -1;
	}
}

//! Only the local crew needs this target. Keep the artwork in the aircraft addon.
class ISA_FC_LampPanel
{
	protected Widget m_wRoot;
	protected RTTextureWidget m_wTarget;
	protected CanvasWidget m_wCanvas;
	protected ref array<IEntity> m_aParts = {};
	protected ref array<ref CanvasWidgetCommand> m_aDraw = {};
	protected ref array<ref ImageDrawCommand> m_aWindows = {};
	protected ref array<int> m_aSignals = {};
	protected ref PolygonDrawCommand m_Back;
	protected int m_iLast;
	protected int m_iLevel = -1;
	protected bool m_bDrawn;

	void ISA_FC_LampPanel(ISA_FC_CockpitData cockpit)
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		m_wRoot = workspace.CreateWidgets(cockpit.m_sLayout);
		if (!m_wRoot || !cockpit.m_aLegends) return;
		m_wTarget = RTTextureWidget.Cast(m_wRoot.FindAnyWidget("RTTexture0"));
		Widget content = m_wRoot.FindAnyWidget("Content");
		if (!m_wTarget || !content) return;
		FrameSlot.SetSize(m_wTarget, 1024, 1024);
		int flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wCanvas = CanvasWidget.Cast(workspace.CreateWidget(WidgetType.CanvasWidgetTypeID, flags, Color.White, 0, content));
		FrameSlot.SetAnchorMin(m_wCanvas, 0, 0);
		FrameSlot.SetAnchorMax(m_wCanvas, 1, 1);
		FrameSlot.SetOffsets(m_wCanvas, 0, 0, 0, 0);
		float side = workspace.DPIScale(1024);
		m_Back = new PolygonDrawCommand();
		m_Back.m_iColor = 0xFF000000;
		m_Back.m_Vertices = {0, 0, side, 0, side, side, 0, side};
		SharedItemRef texture = CanvasWidget.LoadTexture(cockpit.m_sLampSheet);
		if (!texture) return;
		foreach (ISA_FC_LegendData lamp : cockpit.m_aLegends)
		{
			vector at = lamp.m_vWindow;
			vector src = at;
			float h = lamp.m_iHeight;
			if (lamp.m_vSource[2] > 0)
			{
				src = lamp.m_vSource;
				h = lamp.m_iSourceHeight;
			}
			ImageDrawCommand image = new ImageDrawCommand();
			image.m_pTexture = texture;
			image.m_fUV[0] = src[0] / 1024;
			image.m_fUV[1] = src[1] / 1024;
			image.m_fUV[2] = (src[0] + src[2]) / 1024;
			image.m_fUV[3] = (src[1] + h) / 1024;
			image.m_Position = Vector(workspace.DPIScale(at[0]), workspace.DPIScale(at[1]), 0);
			image.m_Size = Vector(workspace.DPIScale(at[2]), workspace.DPIScale(lamp.m_iHeight), 0);
			image.m_iColor = 0xFF404040;
			m_aWindows.Insert(image);
			m_aSignals.Insert(lamp.m_iSignal);
		}
	}

	void Attach(IEntity part)
	{
		if (!m_wCanvas) return;
		m_wTarget.SetRenderTarget(part);
		m_aParts.Insert(part);
	}

	void Draw(int lights, int level = 10)
	{
		if (!m_wCanvas || (m_bDrawn && m_iLast == lights && m_iLevel == level)) return;
		m_iLevel = level;
		int ink = Math.Round(6.4 * level);
		m_aDraw.Clear();
		m_aDraw.Insert(m_Back);
		foreach (int i, ImageDrawCommand image : m_aWindows)
			if (lights & m_aSignals[i])
			{
				image.m_iColor = 0xFF000000 | (ink << 16) | (ink << 8) | ink;
				m_aDraw.Insert(image);
			}
		m_wCanvas.SetDrawCommands(m_aDraw);
		m_bDrawn = true;
		m_iLast = lights;
	}

	void Delete()
	{
		foreach (IEntity part : m_aParts)
			if (part && m_wTarget) m_wTarget.RemoveRenderTarget(part);
		m_aParts.Clear();
		if (m_wRoot) m_wRoot.RemoveFromHierarchy();
		m_wRoot = null;
		m_wTarget = null;
		m_wCanvas = null;
	}
}

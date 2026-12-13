//! The live screens of a cockpit, on the machine of its pilot: a model with the faces of the screens, and a render
//! target they show, drawn like the displays of the player's screen.
class ISA_FC_Cockpit
{
	protected static const float NEAR_EYE = 0.9;   // [m] a camera this close to the pilot's eye is in the cockpit

	protected ref ISA_FC_CockpitData m_Data;
	protected IEntity m_Owner;
	protected IEntity m_Screens;
	protected Widget m_wRoot;
	protected RTTextureWidget m_wTarget;
	protected ref ISA_FC_Mfd m_Mfd;
	protected ref ISA_FC_Gauges m_Gauges;
	protected bool m_bShown = true;

	//------------------------------------------------------------------------------------------------
	void ISA_FC_Cockpit(IEntity owner, ISA_FC_CockpitData data, vector home)
	{
		m_Owner = owner;
		m_Data = data;
		m_Screens = ISA_FC_Ordnance.Model(owner.GetWorld(), data.m_sScreens, owner.GetOrigin());
		m_wRoot = GetGame().GetWorkspace().CreateWidgets(data.m_sLayout);
		Widget content;
		if (m_wRoot)
		{
			m_wTarget = RTTextureWidget.Cast(m_wRoot.FindAnyWidget("RTTexture0"));
			content = m_wRoot.FindAnyWidget("Content");
		}
		if (!m_Screens || !m_wTarget || !content)
		{
			PrintFormat("[ISA_FC] no cockpit screens: model %1, render target %2", m_Screens != null, m_wTarget != null);
			Delete();
			return;
		}
		owner.AddChild(m_Screens, -1);
		vector mat[4];
		Math3D.MatrixIdentity4(mat);
		m_Screens.SetLocalTransform(mat);
		m_Screens.Update();
		m_wTarget.SetRenderTarget(m_Screens);
		m_Mfd = new ISA_FC_Mfd(content, home);
		m_Gauges = new ISA_FC_Gauges(owner, data);
		Show(false);
	}

	//------------------------------------------------------------------------------------------------
	bool IsValid()
	{
		return m_Mfd != null;
	}

	//! True while the view is that of the pilot in the cockpit
	bool IsInside(vector camera)
	{
		return vector.Distance(camera, m_Owner.CoordToParent(m_Data.m_vEye)) < NEAR_EYE;
	}

	//------------------------------------------------------------------------------------------------
	//! Hidden, the still pictures of the cockpit show
	void Show(bool shown)
	{
		if (!m_Screens || shown == m_bShown)
			return;
		m_bShown = shown;
		if (shown)
			m_Screens.SetFlags(EntityFlags.VISIBLE, true);
		else
			m_Screens.ClearFlags(EntityFlags.VISIBLE, true);
	}

	//------------------------------------------------------------------------------------------------
	void Draw(ISA_FC_State state, ISA_FC_Inputs inputs, ISA_FC_AircraftData data, vector origin, float sea,
		ISA_FC_FireControl weapons, ISA_FC_Loadout loadout)
	{
		if (!m_Mfd)
			return;
		m_Mfd.DrawCockpit(state, inputs, data, origin, sea, weapons, loadout);
		if (m_Gauges)
			m_Gauges.Pose(m_Mfd.m_aGauges);
	}

	//------------------------------------------------------------------------------------------------
	void Button(int side, int number, ISA_FC_FireControl weapons)
	{
		if (m_Mfd)
			m_Mfd.Button(side, number, weapons);
	}

	void Dim(int side, int way)
	{
		if (m_Mfd)
			m_Mfd.Dim(side, way);
	}

	void SetAvionics(ISA_FC_Avionics avionics)
	{
		if (m_Mfd)
			m_Mfd.SetAvionics(avionics);
	}

	//------------------------------------------------------------------------------------------------
	void Delete()
	{
		if (m_wTarget && m_Screens)
			m_wTarget.RemoveRenderTarget(m_Screens);
		m_Mfd = null;
		if (m_Gauges)
			m_Gauges.Delete();
		m_Gauges = null;
		if (m_wRoot)
			m_wRoot.RemoveFromHierarchy();
		m_wRoot = null;
		m_wTarget = null;
		if (m_Screens)
			SCR_EntityHelper.DeleteEntityAndChildren(m_Screens);
		m_Screens = null;
	}
}

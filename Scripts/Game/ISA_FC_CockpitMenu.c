//! The free mouse cursor of the cockpit: an empty menu, so that the game shows its cursor. The aircraft is flown on
//! with the keys meanwhile; the pilot controller does the clicking.

modded enum ChimeraMenuPreset
{
	ISA_FC_Cursor
}

class ISA_FC_CockpitMenu : ChimeraMenuBase
{
	protected static ISA_FC_CockpitMenu s_Open;

	//------------------------------------------------------------------------------------------------
	static bool CursorOut()
	{
		return s_Open != null;
	}

	static void Toggle()
	{
		MenuManager menus = GetGame().GetMenuManager();
		if (!menus)
			return;
		if (s_Open)
			s_Open.Close();
		else if (!menus.IsAnyMenuOpen() && !menus.IsAnyDialogOpen())
			menus.OpenMenu(ChimeraMenuPreset.ISA_FC_Cursor);
	}

	static void Shut()
	{
		if (s_Open)
			s_Open.Close();
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		super.OnMenuOpen();
		s_Open = this;
		InputManager input = GetGame().GetInputManager();
		input.AddActionListener(UIConstants.MENU_ACTION_BACK, EActionTrigger.DOWN, Close);
		input.AddActionListener("EditorToggle", EActionTrigger.DOWN, Close);
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		InputManager input = GetGame().GetInputManager();
		input.ActivateContext("MenuWithEditorContext");
	}

	override void OnMenuClose()
	{
		InputManager input = GetGame().GetInputManager();
		input.RemoveActionListener(UIConstants.MENU_ACTION_BACK, EActionTrigger.DOWN, Close);
		input.RemoveActionListener("EditorToggle", EActionTrigger.DOWN, Close);
		s_Open = null;
		super.OnMenuClose();
	}
}

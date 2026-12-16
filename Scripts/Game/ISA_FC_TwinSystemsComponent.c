//! Only prefabs with this component add a pair of engine channels to the network stream.
[ComponentEditorProps(category: "ISA FC", description: "Independent engines, hydraulics and cabin pressure for two-engine jets")]
class ISA_FC_TwinSystemsComponentClass : ScriptComponentClass
{
}

class ISA_FC_TwinSystemsComponent : ScriptComponent
{
	ref ISA_FC_TwinSystems m_Systems = new ISA_FC_TwinSystems();

	void Send(bool server, RplId aircraft)
	{
		int settings = m_Systems.Settings();
		vector left = m_Systems.Channel(m_Systems.m_Left);
		vector right = m_Systems.Channel(m_Systems.m_Right);
		vector meters = m_Systems.Instruments();
		if (server)
			Rpc(RpcDo_Twin, settings, left, right, meters);
		else
		{
			SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (controller)
				controller.ISA_FC_SendTwin(aircraft, settings, left, right, meters);
		}
	}

	void ReceiveFromPilot(int settings, vector left, vector right, vector meters)
	{
		if (m_Systems.Read(settings, left, right, meters))
			Rpc(RpcDo_Twin, settings, left, right, meters);
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Broadcast)]
	protected void RpcDo_Twin(int settings, vector left, vector right, vector meters)
	{
		ISA_FC_AircraftComponent plane = ISA_FC_AircraftComponent.Cast(GetOwner().FindComponent(ISA_FC_AircraftComponent));
		if (plane && !ISA_VC_Crew.IsLocal(plane.GetPilot()))
			m_Systems.Read(settings, left, right, meters);
	}

	override bool RplSave(ScriptBitWriter writer)
	{
		writer.WriteInt(m_Systems.Settings());
		writer.WriteVector(m_Systems.Channel(m_Systems.m_Left));
		writer.WriteVector(m_Systems.Channel(m_Systems.m_Right));
		writer.WriteVector(m_Systems.Instruments());
		return true;
	}

	override bool RplLoad(ScriptBitReader reader)
	{
		int settings;
		vector left, right, meters;
		reader.ReadInt(settings);
		reader.ReadVector(left);
		reader.ReadVector(right);
		reader.ReadVector(meters);
		return m_Systems.Read(settings, left, right, meters);
	}
}

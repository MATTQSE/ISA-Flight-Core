//! The pilot's machine owns no right to call the server from the aircraft: its words travel through the player controller
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	void ISA_FC_SendTwin(RplId aircraft, int settings, vector left, vector right, vector meters)
	{
		Rpc(ISA_FC_RpcAsk_Twin, aircraft, settings, left, right, meters);
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Server)]
	protected void ISA_FC_RpcAsk_Twin(RplId aircraft, int settings, vector left, vector right, vector meters)
	{
		if (!GetControlledEntity())
			return;
		ISA_FC_AircraftComponent plane = ISA_FC_Flown(aircraft);
		if (!plane || !plane.GetState().m_Twin)
			return;
		ISA_FC_TwinSystemsComponent twin = ISA_FC_TwinSystemsComponent.Cast(plane.GetOwner().FindComponent(ISA_FC_TwinSystemsComponent));
		if (twin)
			twin.ReceiveFromPilot(settings, left, right, meters);
	}

	void ISA_FC_SendState(RplId aircraft, vector position, vector velocity, vector forward, vector up, vector rates, vector engine, array<int> frame)
	{
		Rpc(ISA_FC_RpcAsk_State, aircraft, position, velocity, forward, up, rates, engine, frame);
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Server)]
	protected void ISA_FC_RpcAsk_State(RplId aircraft, vector position, vector velocity, vector forward, vector up, vector rates, vector engine, array<int> frame)
	{
		if (!GetControlledEntity() || !ISA_FC_FlightFrame.Valid(frame))
			return;
		ISA_FC_AircraftComponent plane = ISA_FC_Flown(aircraft);
		if (plane)
			plane.ReceiveFromPilot(position, velocity, forward, up, rates, engine, frame);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the aircraft if the sender really is its pilot
	protected ISA_FC_AircraftComponent ISA_FC_Flown(RplId aircraft)
	{
		IEntity entity = ISA_FC_Sensor.EntityOf(aircraft);
		if (!entity)
			return null;
		ISA_FC_AircraftComponent plane = ISA_FC_AircraftComponent.Cast(entity.FindComponent(ISA_FC_AircraftComponent));
		if (!plane || plane.GetPilot() != GetControlledEntity())
			return null;
		return plane;
	}

	void ISA_FC_AskLaunch(RplId aircraft, string weapon, RplId target, vector position, vector velocity, vector forward, vector aim, int code)
	{
		Rpc(ISA_FC_RpcAsk_Launch, aircraft, weapon, target, position, velocity, forward, aim, code);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void ISA_FC_RpcAsk_Launch(RplId aircraft, string weapon, RplId target, vector position, vector velocity, vector forward, vector aim, int code)
	{
		ISA_FC_AircraftComponent plane = ISA_FC_Flown(aircraft);
		if (plane)
			plane.ServerLaunch(weapon, target, position, velocity, forward, aim, code);
	}

	void ISA_FC_AskGun(RplId aircraft, vector position, vector velocity, vector forward, int count)
	{
		Rpc(ISA_FC_RpcAsk_Gun, aircraft, position, velocity, forward, count);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void ISA_FC_RpcAsk_Gun(RplId aircraft, vector position, vector velocity, vector forward, int count)
	{
		ISA_FC_AircraftComponent plane = ISA_FC_Flown(aircraft);
		if (plane)
			plane.ServerGun(position, velocity, forward, count);
	}

	void ISA_FC_AskRearm(RplId aircraft, string load)
	{
		Rpc(ISA_FC_RpcAsk_Rearm, aircraft, load);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void ISA_FC_RpcAsk_Rearm(RplId aircraft, string load)
	{
		ISA_FC_AircraftComponent plane = ISA_FC_Flown(aircraft);
		if (plane)
			plane.ServerRearm(load);
	}

	void ISA_FC_AskJettison(RplId aircraft, bool onGround)
	{
		Rpc(ISA_FC_RpcAsk_Jettison, aircraft, onGround);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void ISA_FC_RpcAsk_Jettison(RplId aircraft, bool onGround)
	{
		ISA_FC_AircraftComponent plane = ISA_FC_Flown(aircraft);
		if (plane)
			plane.ServerJettison(onGround);
	}

	//! Pilot to server: whether the radar radiates, and whom it holds
	void ISA_FC_AskRadar(RplId aircraft, bool on, RplId held, int jamming)
	{
		Rpc(ISA_FC_RpcAsk_Radar, aircraft, on, held, jamming);
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Server)]
	protected void ISA_FC_RpcAsk_Radar(RplId aircraft, bool on, RplId held, int jamming)
	{
		ISA_FC_AircraftComponent plane = ISA_FC_Flown(aircraft);
		if (plane)
			plane.ServerRadar(on, held, jamming);
	}

	//! Server to the pilot: one thing the warning receiver hears
	void ISA_FC_SendThreat(int id, vector position, int code, int level)
	{
		Rpc(ISA_FC_RpcDo_Threat, id, position, code, level);
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Owner)]
	protected void ISA_FC_RpcDo_Threat(int id, vector position, int code, int level)
	{
		ISA_FC_Threats.Put(id, position, code, level);
	}

	void ISA_FC_AskStationJettison(RplId aircraft, int stations)
	{
		Rpc(ISA_FC_RpcAsk_StationJettison, aircraft, stations);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void ISA_FC_RpcAsk_StationJettison(RplId aircraft, int stations)
	{
		ISA_FC_AircraftComponent plane = ISA_FC_Flown(aircraft);
		if (plane)
			plane.ServerStationJettison(stations);
	}

	void ISA_FC_AskDecoys(RplId aircraft, bool flare, bool chaff)
	{
		Rpc(ISA_FC_RpcAsk_Decoys, aircraft, flare, chaff);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void ISA_FC_RpcAsk_Decoys(RplId aircraft, bool flare, bool chaff)
	{
		ISA_FC_AircraftComponent plane = ISA_FC_Flown(aircraft);
		if (plane)
			plane.ServerDecoys(flare, chaff);
	}

	//------------------------------------------------------------------------------------------------
	//! This player is lasing that point. Called by whoever lases, on foot or in the pilot seat
	void ISA_FC_Lase(vector spot, int code)
	{
		if (Replication.IsServer())
			ISA_FC_Lased(spot, code);
		else
			Rpc(ISA_FC_RpcAsk_Lase, spot, code);
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Server)]
	protected void ISA_FC_RpcAsk_Lase(vector spot, int code)
	{
		ISA_FC_Lased(spot, code);
	}

	protected void ISA_FC_Lased(vector spot, int code)
	{
		IEntity me = GetControlledEntity();
		if (!me || vector.Distance(me.GetOrigin(), spot) > 40000)
			return;
		ISA_FC_Laser.s_Server.Put(GetPlayerId(), spot, code);
	}

	void ISA_FC_SendSpot(int owner, vector position, int code)
	{
		Rpc(ISA_FC_RpcDo_Spot, owner, position, code);
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Owner)]
	protected void ISA_FC_RpcDo_Spot(int owner, vector position, int code)
	{
		ISA_FC_Laser.s_Heard.Put(owner, position, code);
	}

	//------------------------------------------------------------------------------------------------
	protected float m_fISA_FC_LaseWait;
	protected bool m_bISA_FC_Down;
	protected bool m_bISA_FC_Marking;
	protected float m_fISA_FC_Range = -1;      // [m] what the sight shows, under 0: nothing came back
	protected float m_fISA_FC_RangeUntil;
	protected ref ISA_FC_DesignatorView m_ISA_FC_View;

	override void OnUpdate(float timeSlice)
	{
		super.OnUpdate(timeSlice);
		ISA_FC_UpdateLaser(timeSlice);
	}

	//! On foot, looking through a laser designator. A press of the fire button or the lase key turns the laser on and
	//! off with the knob at MARK, or takes one range with it at RANGE
	protected void ISA_FC_UpdateLaser(float timeSlice)
	{
		if (System.IsConsoleApp() || this != GetGame().GetPlayerController())
			return;
		InputManager input = GetGame().GetInputManager();
		input.ActivateContext("ISA_FC_LaseContext");
		bool down = input.GetActionValue("ISA_FC_Lase") > 0.5 || input.GetActionValue("ISA_FC_Soflam") > 0.5;
		bool pressed = down && !m_bISA_FC_Down;
		bool changed = down != m_bISA_FC_Down;
		m_bISA_FC_Down = down;
		m_fISA_FC_LaseWait -= timeSlice;

		IEntity me = GetControlledEntity();
		IEntity held;
		ISA_FC_DesignatorComponent designator;
		if (me && GetIsBinocularsZoomed())
		{
			SCR_GadgetManagerComponent gadgets = SCR_GadgetManagerComponent.GetGadgetManager(me);
			if (gadgets && SCR_BinocularsComponent.Cast(gadgets.GetHeldGadgetComponent()))
				held = gadgets.GetHeldGadgetComponent().GetOwner();
			if (held)
				designator = ISA_FC_DesignatorComponent.Cast(held.FindComponent(ISA_FC_DesignatorComponent));
		}
		if (!designator)
		{
			// taken from the eye it stops
			m_bISA_FC_Marking = false;
			m_fISA_FC_RangeUntil = 0;
			if (m_ISA_FC_View)
				m_ISA_FC_View.Hide();
			return;
		}

		if (changed)
			designator.Pose(down);
		// the wheel is taken only while the designator is at the eye
		input.ActivateContext("ISA_FC_SoflamContext");
		float wheel = input.GetActionValue("ISA_FC_SoflamZoom");
		if (Math.AbsFloat(wheel) > 0.01)
			designator.Zoom(wheel);
		float now = ISA_FC_Sensor.Now();
		if (pressed && designator.m_iMode == ISA_FC_EDesignator.MARK)
		{
			m_bISA_FC_Marking = !m_bISA_FC_Marking;
			m_fISA_FC_LaseWait = 0;
		}
		if (designator.m_iMode != ISA_FC_EDesignator.MARK)
			m_bISA_FC_Marking = false;
		bool once = pressed && designator.m_iMode == ISA_FC_EDesignator.RANGE;
		if (once || m_bISA_FC_Marking && m_fISA_FC_LaseWait <= 0)
		{
			vector point;
			m_fISA_FC_Range = ISA_FC_Measure(me, held, designator, point);
			m_fISA_FC_RangeUntil = now + 5;
			if (m_bISA_FC_Marking)
			{
				m_fISA_FC_LaseWait = 0.2;
				if (m_fISA_FC_Range >= 0)
					ISA_FC_Lase(point, designator.m_iCode);
			}
		}

		if (!m_ISA_FC_View)
			m_ISA_FC_View = new ISA_FC_DesignatorView();
		m_ISA_FC_View.Draw(designator, now < m_fISA_FC_RangeUntil, m_fISA_FC_Range);
	}

	//! \return the distance to what is looked at, -1 if nothing sends the pulse back
	protected float ISA_FC_Measure(IEntity me, IEntity held, ISA_FC_DesignatorComponent designator, out vector point)
	{
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		if (!camera)
			return -1;
		vector mat[4];
		camera.GetWorldTransform(mat);
		array<IEntity> exclude = {me, held};
		float range = -1;
		// FIRST takes what is met first. LAST looks on past things that stand before something farther
		for (int i = 0; i < 5; i++)
		{
			TraceParam trace = new TraceParam();
			trace.Start = mat[3];
			trace.End = mat[3] + mat[2] * designator.m_fReach;
			trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
			trace.LayerMask = EPhysicsLayerPresets.Projectile;
			trace.ExcludeArray = exclude;
			float met = me.GetWorld().TraceMove(trace, null);
			if (met >= 1)
				break;
			range = designator.m_fReach * met;
			point = mat[3] + mat[2] * range;
			if (!designator.m_bLast || !trace.TraceEnt || GenericTerrainEntity.Cast(trace.TraceEnt))
				break;
			exclude.Insert(trace.TraceEnt);
		}
		return range;
	}

	//------------------------------------------------------------------------------------------------
	//! Server to the pilot: one thing the sensors have around the aircraft
	void ISA_FC_SendContact(RplId id, vector position, vector velocity, vector forward, int flags)
	{
		Rpc(ISA_FC_RpcDo_Contact, id, position, velocity, forward, flags);
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Owner)]
	protected void ISA_FC_RpcDo_Contact(RplId id, vector position, vector velocity, vector forward, int flags)
	{
		ISA_FC_Contacts.Put(id, position, velocity, forward, flags);
	}
}

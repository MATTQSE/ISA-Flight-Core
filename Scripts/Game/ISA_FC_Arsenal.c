//! Weapons, external stores and ammunition (Configs/Weapons), what an airframe may carry on which station, its radar
//! and its gun, and the load that is aboard right now.

enum ISA_FC_EWeapon
{
	IR_MISSILE,
	RADAR_MISSILE,
	BOMB,
	MAVERICK,          // air to ground, optical or laser
	HARM               // anti radiation
}

enum ISA_FC_ESeeker
{
	NONE,
	HEAT_IMAGE,
	TELEVISION,
	LASER,
	ANTIRADAR,
	ANTIRADAR_ACTIVE   // anti radiation with a position memory and its own radar for the end
}

[BaseContainerProps()]
class ISA_FC_WeaponData
{
	[Attribute(desc: "Name used by the stores")]
	string m_sId;
	[Attribute("0", UIWidgets.ComboBox, "Kind", "", ParamEnumArray.FromEnum(ISA_FC_EWeapon))]
	ISA_FC_EWeapon m_eKind;
	[Attribute(desc: "Model, shown on the station and in flight. Empty: a streak in flight, nothing on the station", uiwidget: UIWidgets.ResourceNamePicker, params: "et", category: "Body")]
	ResourceName m_sModel;
	[Attribute(desc: "Model once it has left, with the wings out. Empty: the same as before", uiwidget: UIWidgets.ResourceNamePicker, params: "et", category: "Body")]
	ResourceName m_sModelOut;
	[Attribute("0", UIWidgets.ComboBox, "Air to ground missiles and laser guided bombs: what they see with", "", ParamEnumArray.FromEnum(ISA_FC_ESeeker))]
	ISA_FC_ESeeker m_eSeeker;
	[Attribute("0", desc: "Laser: leads a moving spot", category: "Seeker")]
	bool m_bLead;
	[Attribute("0", desc: "Anti radiation with own radar: how close it comes on [m]", category: "Seeker")]
	float m_fActiveRange;
	[Attribute("3", desc: "Length of the model, for the flame of the motor behind it [m]", category: "Body")]
	float m_fLength;
	[Attribute("0", desc: "Bomb that steers itself to the designated point by satellite", category: "Guidance")]
	bool m_bGps;
	[Attribute("100", desc: "Mass at launch [kg]", category: "Body")]
	float m_fMass;
	[Attribute("0.13", desc: "Diameter, for the drag [m]", category: "Body")]
	float m_fDiameter;
	[Attribute("0.4", desc: "Drag coefficient below Mach 0.9, on the cross section", category: "Body")]
	float m_fDragCoefficient;

	[Attribute("0", desc: "Propellant burnt [kg]", category: "Motor")]
	float m_fPropellant;
	[Attribute("0", desc: "Thrust of the boost [N]", category: "Motor")]
	float m_fBoostThrust;
	[Attribute("0", desc: "[s]", category: "Motor")]
	float m_fBoostTime;
	[Attribute("0", desc: "Thrust of the sustain [N]", category: "Motor")]
	float m_fSustainThrust;
	[Attribute("0", desc: "[s]", category: "Motor")]
	float m_fSustainTime;

	[Attribute("30", desc: "Largest load factor", category: "Guidance")]
	float m_fMaxG;
	[Attribute("4", desc: "Constant of the proportional navigation", category: "Guidance")]
	float m_fNavGain;
	[Attribute("0.5", desc: "Straight ahead this long after launch [s]", category: "Guidance")]
	float m_fGuideDelay;
	[Attribute("60", desc: "Battery: the missile ends after this [s]", category: "Guidance")]
	float m_fBattery;
	[Attribute("0", desc: "Infrared: how far it sees a fighter from behind. Radar: where its own radar takes over [m]", category: "Seeker")]
	float m_fSeekerRange;
	[Attribute("3", desc: "Half angle it searches on its own [deg]", category: "Seeker")]
	float m_fSeekerView;
	[Attribute("40", desc: "How far off its own nose it can follow [deg]", category: "Seeker")]
	float m_fSeekerGimbal;
	[Attribute("1", desc: "Infrared: sees a target from every side, not only from behind", category: "Seeker")]
	bool m_bAllAspect;
	[Attribute("0.5", desc: "Share of decoys it sees through", category: "Seeker")]
	float m_fDecoyResistance;

	[Attribute("1", desc: "Safe this long after release [s]", category: "Warhead")]
	float m_fArmTime;
	[Attribute("0", desc: "Proximity fuze: bursts this close to the target [m]", category: "Warhead")]
	float m_fFuze;
	[Attribute("150", desc: "Damage to an aircraft of this mod at the centre of the burst", category: "Warhead")]
	float m_fDamage;
	[Attribute("12", desc: "[m]", category: "Warhead")]
	float m_fBlastRadius;
	[Attribute("1", desc: "Charges of the game set off at the burst, each that of a TM-62", category: "Warhead")]
	int m_iCharges;

	bool IsAirToAir()
	{
		return m_eKind == ISA_FC_EWeapon.IR_MISSILE || m_eKind == ISA_FC_EWeapon.RADAR_MISSILE;
	}
}

//! What can hang on a station: weapons with their rack, or a fuel tank
[BaseContainerProps()]
class ISA_FC_StoreData
{
	[Attribute(desc: "Name used by the stations and loadouts")]
	string m_sId;
	[Attribute(desc: "Code on the stores page")]
	string m_sCode;
	[Attribute(desc: "Name in the rearming screen")]
	string m_sName;
	[Attribute(desc: "Weapon carried, empty for a tank")]
	string m_sWeapon;
	[Attribute("0", desc: "How many of it")]
	int m_iCount;
	[Attribute("0", desc: "Mass of rack, rail or empty tank [kg]")]
	float m_fMass;
	[Attribute("0", desc: "Fuel inside [kg]")]
	float m_fFuel;
	[Attribute("0", desc: "Added drag coefficient of the aircraft")]
	float m_fDrag;
	[Attribute("0", desc: "A targeting pod", category: "Pod")]
	bool m_bPod;
	[Attribute("0", desc: "The HARM targeting system", category: "Pod")]
	bool m_bHts;
	[Attribute("60", desc: "Targeting pod: from power on to the first picture [s]. The real one takes about 720", category: "Pod")]
	float m_fStartTime;
	[Attribute(desc: "Model of a store that is not a weapon", uiwidget: UIWidgets.ResourceNamePicker, params: "et", category: "Pod")]
	ResourceName m_sModel;
	[Attribute(desc: "Rack the weapons hang on, shown with those still on it. Empty: no rack", uiwidget: UIWidgets.ResourceNamePicker, params: "et", category: "Rack")]
	ResourceName m_sRack;
	[Attribute("0 0 0", desc: "Places on the rack from the station: x outboard, y up, z forward. The last one is let go first", category: "Rack")]
	vector m_vPlace1;
	[Attribute("0 0 0", category: "Rack")]
	vector m_vPlace2;
	[Attribute("0 0 0", category: "Rack")]
	vector m_vPlace3;
}

[BaseContainerProps()]
class ISA_FC_AmmoData
{
	[Attribute(desc: "Name")]
	string m_sName;
	[Attribute("1030", desc: "Speed at the muzzle [m/s]")]
	float m_fMuzzleSpeed;
	[Attribute("0.00045", desc: "Slowing: m/s2 = this * speed * speed, at sea level")]
	float m_fDrag;
	[Attribute("12", desc: "Damage of one hit")]
	float m_fDamage;
}

[BaseContainerProps(configRoot: true)]
class ISA_FC_Arsenal
{
	[Attribute()]
	ref array<ref ISA_FC_WeaponData> m_aWeapons;
	[Attribute()]
	ref array<ref ISA_FC_StoreData> m_aStores;
	[Attribute()]
	ref array<ref ISA_FC_AmmoData> m_aAmmo;

	static ISA_FC_Arsenal Load(ResourceName path)
	{
		Resource resource = Resource.Load(path);
		if (!resource || !resource.IsValid())
			return null;
		ISA_FC_Arsenal arsenal = ISA_FC_Arsenal.Cast(BaseContainerTools.CreateInstanceFromContainer(resource.GetResource().ToBaseContainer()));
		if (!arsenal || !arsenal.m_aWeapons || !arsenal.m_aStores || !arsenal.m_aAmmo || arsenal.m_aAmmo.IsEmpty())
			return null;
		return arsenal;
	}

	ISA_FC_WeaponData Weapon(string id)
	{
		foreach (ISA_FC_WeaponData weapon : m_aWeapons)
		{
			if (weapon.m_sId == id)
				return weapon;
		}
		return null;
	}

	ISA_FC_StoreData Store(string id)
	{
		foreach (ISA_FC_StoreData store : m_aStores)
		{
			if (store.m_sId == id)
				return store;
		}
		return null;
	}

	ISA_FC_AmmoData Ammo(int index)
	{
		return m_aAmmo[Math.ClampInt(index, 0, m_aAmmo.Count() - 1)];
	}
}

[BaseContainerProps()]
class ISA_FC_RadarData
{
	[Attribute("40", desc: "Fighter of 5 m2 seen against the sky [NM]")]
	float m_fDetectRange;
	[Attribute("0", desc: "Maximum range against 5 m2 after search bonuses [NM], zero for no cap")]
	float m_fMaxDetectRange;
	[Attribute("0.75", desc: "Share of that range looking down into the ground")]
	float m_fLookDown;
	[Attribute("60", desc: "Antenna travel to either side, and up and down [deg]")]
	float m_fGimbal;
	[Attribute("60", desc: "Antenna speed [deg/s]")]
	float m_fScanSpeed;
	[Attribute("71", desc: "Looking down, targets closing or opening slower than this over the ground are lost in it [kt]")]
	float m_fClutterSpeed;
	[Attribute("10", desc: "Track files in track while scan")]
	int m_iTracks;
	[Attribute("13", desc: "A track not seen is dropped after this [s]")]
	float m_fTrackMemory;
}

[BaseContainerProps()]
class ISA_FC_GunData
{
	[Attribute("510", desc: "Rounds in the drum")]
	int m_iRounds;
	[Attribute("100", desc: "Rounds a second")]
	float m_fRate;
	[Attribute("0.3", desc: "Time to come up to speed [s]")]
	float m_fSpinUp;
	[Attribute("3", desc: "Dispersion, one standard deviation [mrad]")]
	float m_fDispersion;
	[Attribute("0.26", desc: "Mass of a round [kg]")]
	float m_fRoundMass;
	[Attribute("-0.9 2.1 3", desc: "Muzzle, from the origin of the entity [m]")]
	vector m_vMuzzle;
}

[BaseContainerProps()]
class ISA_FC_StationData
{
	[Attribute("1", desc: "Number of the station")]
	int m_iNumber;
	[Attribute(desc: "Name shown instead of the number")]
	string m_sLabel;
	[Attribute(desc: "Stores it takes, by name, comma between. Empty is always allowed")]
	string m_sAllowed;
	[Attribute("0 1.2 0", desc: "Where a weapon leaves from, from the origin of the entity [m]")]
	vector m_vPosition;
	[Attribute(desc: "Launcher rail drawn at the station's point while an air to air missile is on it. Empty: none, or the station has its own", uiwidget: UIWidgets.ResourceNamePicker, params: "et", category: "Mount")]
	ResourceName m_sRail;
	[Attribute("0 0 0", desc: "Where an air to air missile touches its rail, from the station's point [m]", category: "Mount")]
	vector m_vMissile;
	[Attribute("0 0 0", desc: "Way from there to the missile's middle, which is half its thickness away: 0 -1 0 under a rail, -1 0 0 or 1 0 0 beside one. 0 0 0: its middle is there", category: "Mount")]
	vector m_vHang;
	[Attribute(desc: "Pylon drawn at the station's point while any other store is on it. Empty: none", uiwidget: UIWidgets.ResourceNamePicker, params: "et", category: "Mount")]
	ResourceName m_sPylon;
	[Attribute("0", desc: "How far below the station's point the other stores hang: the foot of the pylon, less 0.16 [m]", category: "Mount")]
	float m_fDrop;
	[Attribute("0", desc: "How far the station leans outboard about the fore and aft line: its stores hang square to the skin there [deg]", category: "Mount")]
	float m_fCant;

	//! The station's own frame: x right, y up, z forward, turned outboard by its cant
	void Frame(out vector mat[4])
	{
		Math3D.MatrixIdentity4(mat);
		float a = m_fCant * Math.DEG2RAD;
		if (m_vPosition[0] < 0)
			a = -a;
		float c = Math.Cos(a);
		float s = Math.Sin(a);
		mat[0] = Vector(c, s, 0);
		mat[1] = Vector(-s, c, 0);
		mat[3] = m_vPosition;
	}

	//! A place given from the station's point, in the aircraft's own space
	vector Canted(vector v)
	{
		vector mat[4];
		Frame(mat);
		return mat[0] * v[0] + mat[1] * v[1] + mat[2] * v[2];
	}

	string Name()
	{
		if (m_sLabel.IsEmpty())
			return m_iNumber.ToString();
		return m_sLabel;
	}
}

[BaseContainerProps()]
class ISA_FC_PresetData
{
	[Attribute(desc: "Name in the rearming screen")]
	string m_sName;
	[Attribute(desc: "One store for every station, in their order, comma between")]
	string m_sStores;
}

//! The armament of an airframe. An aircraft without it carries no weapons and no radar
[BaseContainerProps()]
class ISA_FC_CombatData
{
	[Attribute(desc: "Weapons and stores", uiwidget: UIWidgets.ResourceNamePicker, params: "conf")]
	ResourceName m_sArsenal;
	[Attribute()]
	ref ISA_FC_RadarData m_Radar;
	[Attribute()]
	ref ISA_FC_GunData m_Gun;
	[Attribute()]
	ref array<ref ISA_FC_StationData> m_aStations;
	[Attribute(desc: "Loadouts. The first one is aboard at spawn")]
	ref array<ref ISA_FC_PresetData> m_aPresets;
	[Attribute("60")]
	int m_iFlares;
	[Attribute("60")]
	int m_iChaff;
	[Attribute("1", desc: "Heat pictures with the engine's thermal imaging. Off: plain black and white")]
	bool m_bThermalPicture;

	ref ISA_FC_Arsenal m_Arsenal;     // loaded from m_sArsenal

	bool Prepare()
	{
		m_Arsenal = ISA_FC_Arsenal.Load(m_sArsenal);
		return m_Arsenal && m_Radar && m_Gun && m_aStations && m_aPresets;
	}
}

//! What is aboard: fuel, gun, decoys and what hangs on every station
class ISA_FC_Loadout
{
	float m_fFuel;               // [kg], only in the rearming screen and its message: in flight the state counts
	int m_iRounds;
	int m_iAmmo;
	int m_iFlares;
	int m_iChaff;
	ref array<string> m_aStores = {};    // per station, empty string: nothing
	ref array<int> m_aLeft = {};         // weapons still on it

	protected static const float BOMB_TOP = 0.105;    // [m] top of a bomb's body above the point of its station

	//------------------------------------------------------------------------------------------------
	void Init(ISA_FC_CombatData combat, float internalFuel)
	{
		m_iRounds = combat.m_Gun.m_iRounds;
		m_iFlares = combat.m_iFlares;
		m_iChaff = combat.m_iChaff;
		m_aStores.Clear();
		m_aLeft.Clear();
		for (int i = 0; i < combat.m_aStations.Count(); i++)
		{
			m_aStores.Insert("");
			m_aLeft.Insert(0);
		}
		if (!combat.m_aPresets.IsEmpty())
			Preset(combat, combat.m_aPresets[0]);
		m_fFuel = FuelCapacity(combat, internalFuel);
	}

	void Preset(ISA_FC_CombatData combat, ISA_FC_PresetData preset)
	{
		array<string> ids = {};
		preset.m_sStores.Split(",", ids, false);
		for (int i = 0; i < m_aStores.Count(); i++)
		{
			string id = "";
			if (i < ids.Count())
				id = ids[i];
			Hang(combat, i, id);
		}
	}

	//! \return false if the station does not take it
	static bool Allows(ISA_FC_StationData station, string id)
	{
		if (id.IsEmpty())
			return true;
		array<string> allowed = {};
		station.m_sAllowed.Split(",", allowed, true);
		return allowed.Contains(id);
	}

	void Hang(ISA_FC_CombatData combat, int station, string id)
	{
		if (station < 0 || station >= m_aStores.Count())
			return;
		ISA_FC_StoreData store = combat.m_Arsenal.Store(id);
		if (!store || !Allows(combat.m_aStations[station], id))
		{
			m_aStores[station] = "";
			m_aLeft[station] = 0;
			return;
		}
		m_aStores[station] = id;
		m_aLeft[station] = store.m_iCount;
	}

	//------------------------------------------------------------------------------------------------
	float FuelCapacity(ISA_FC_CombatData combat, float internalFuel)
	{
		float fuel = internalFuel;
		foreach (string id : m_aStores)
		{
			ISA_FC_StoreData store = combat.m_Arsenal.Store(id);
			if (store)
				fuel += store.m_fFuel;
		}
		return fuel;
	}

	//! External stores only. A tank or pod counts even when empty, a rack loses its rounds individually.
	float ExternalShare(ISA_FC_CombatData combat)
	{
		if (m_aStores.IsEmpty())
			return 0;
		float occupied = 0;
		for (int i = 0; i < m_aStores.Count(); i++)
		{
			ISA_FC_StoreData store = combat.m_Arsenal.Store(m_aStores[i]);
			if (!store)
				continue;
			if (store.m_sWeapon.IsEmpty() || store.m_iCount <= 0)
				occupied += 1;
			else
			{
				float fill = m_aLeft[i];
				fill = Math.Clamp(fill / store.m_iCount, 0, 1);
				if (!store.m_sRack.IsEmpty())
					fill = Math.Lerp(0.2, 1, fill);
				occupied += fill;
			}
		}
		return occupied / m_aStores.Count();
	}

	//! Everything hanging and in the drum, without fuel [kg]
	float Mass(ISA_FC_CombatData combat)
	{
		float mass = m_iRounds * combat.m_Gun.m_fRoundMass;
		for (int i = 0; i < m_aStores.Count(); i++)
		{
			ISA_FC_StoreData store = combat.m_Arsenal.Store(m_aStores[i]);
			if (!store)
				continue;
			mass += store.m_fMass;
			ISA_FC_WeaponData weapon = combat.m_Arsenal.Weapon(store.m_sWeapon);
			if (weapon)
				mass += weapon.m_fMass * m_aLeft[i];
		}
		return mass;
	}

	float Drag(ISA_FC_CombatData combat)
	{
		float drag = 0;
		for (int i = 0; i < m_aStores.Count(); i++)
		{
			ISA_FC_StoreData store = combat.m_Arsenal.Store(m_aStores[i]);
			// an empty missile rail is next to nothing, an empty bomb rack stays
			if (store && (m_aLeft[i] > 0 || store.m_sWeapon.IsEmpty()))
				drag += store.m_fDrag;
			else if (store)
				drag += store.m_fDrag * 0.3;
		}
		return drag;
	}

	//! Whether a HARM targeting system hangs anywhere
	bool HasHts(ISA_FC_CombatData combat)
	{
		for (int i = 0; i < m_aStores.Count(); i++)
		{
			ISA_FC_StoreData store = combat.m_Arsenal.Store(m_aStores[i]);
			if (store && store.m_bHts)
				return true;
		}
		return false;
	}

	//! The station with a targeting pod on it, -1 if there is none
	int PodStation(ISA_FC_CombatData combat)
	{
		for (int i = 0; i < m_aStores.Count(); i++)
		{
			ISA_FC_StoreData store = combat.m_Arsenal.Store(m_aStores[i]);
			if (store && store.m_bPod)
				return i;
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	//! Where a weapon of a station hangs, from the point of the station. \param index counted from 0, the highest
	//! leaves first
	vector HangPoint(ISA_FC_CombatData combat, int station, int index)
	{
		ISA_FC_StoreData store = combat.m_Arsenal.Store(m_aStores[station]);
		if (!store)
			return vector.Zero;
		ISA_FC_StationData spot = combat.m_aStations[station];
		ISA_FC_WeaponData weapon = combat.m_Arsenal.Weapon(store.m_sWeapon);
		if (OnRail(store, weapon))
			return spot.m_vMissile + spot.m_vHang * (weapon.m_fDiameter * 0.5);
		vector foot = Foot(combat, station);
		if (!store.m_sRack.IsEmpty())
		{
			vector place = store.m_vPlace1;
			if (index == 1)
				place = store.m_vPlace2;
			else if (index >= 2)
				place = store.m_vPlace3;
			// outboard is to the left on the left wing
			if (combat.m_aStations[station].m_vPosition[0] < 0)
				place[0] = -place[0];
			return foot + place;
		}
		if (!weapon || weapon.m_eKind != ISA_FC_EWeapon.BOMB)
			return foot;
		// a bomb has its lugs against the pylon, the thicker the lower its middle
		return foot + Vector(0, BOMB_TOP - weapon.m_fDiameter * 0.5, 0);
	}

	//! An air to air missile hangs on a launcher rail, anything else from the pylon
	static bool OnRail(ISA_FC_StoreData store, ISA_FC_WeaponData weapon)
	{
		return store && weapon && store.m_sRack.IsEmpty()
			&& (weapon.m_eKind == ISA_FC_EWeapon.IR_MISSILE || weapon.m_eKind == ISA_FC_EWeapon.RADAR_MISSILE);
	}

	//! Where the store of a station that does not hang on a rail has its feet, from the point of the station
	vector Foot(ISA_FC_CombatData combat, int station)
	{
		ISA_FC_StoreData store = combat.m_Arsenal.Store(m_aStores[station]);
		if (!store || OnRail(store, combat.m_Arsenal.Weapon(store.m_sWeapon)))
			return vector.Zero;
		return Vector(0, -combat.m_aStations[station].m_fDrop, 0);
	}

	//! The rail or pylon drawn on a station for what is loaded there, empty for none
	ResourceName MountModel(ISA_FC_CombatData combat, int station)
	{
		ISA_FC_StoreData store = combat.m_Arsenal.Store(m_aStores[station]);
		if (!store)
			return "";
		if (OnRail(store, combat.m_Arsenal.Weapon(store.m_sWeapon)))
			return combat.m_aStations[station].m_sRail;
		return combat.m_aStations[station].m_sPylon;
	}

	string WeaponOn(ISA_FC_CombatData combat, int station)
	{
		ISA_FC_StoreData store = combat.m_Arsenal.Store(m_aStores[station]);
		if (!store || m_aLeft[station] <= 0)
			return "";
		return store.m_sWeapon;
	}

	int Count(ISA_FC_CombatData combat, string weapon)
	{
		int count = 0;
		for (int i = 0; i < m_aStores.Count(); i++)
		{
			if (WeaponOn(combat, i) == weapon)
				count += m_aLeft[i];
		}
		return count;
	}

	//! How far the Maverick on each station looks beside what the other sensors point it at, [deg] right and up. A
	//! missile hung on a station is a little off until it is boresighted
	protected ref map<int, vector> m_mBore = new map<int, vector>();

	vector Bore(int station)
	{
		vector off;
		if (!m_mBore.Find(station, off))
		{
			float round = Math.RandomFloat(0, Math.PI2);
			float size = Math.RandomFloat(0.5, 1.3);
			off = Vector(Math.Cos(round) * size, Math.Sin(round) * size, 0);
			m_mBore.Set(station, off);
		}
		return off;
	}

	void SetBore(int station, vector off)
	{
		m_mBore.Set(station, off);
	}

	//! New missiles on the rails
	void ForgetBore()
	{
		m_mBore.Clear();
		m_iWanted = -1;
	}

	int m_iWanted = -1;      // station the pilot stepped to, taken while it holds the weapon asked for

	//! On to the next station with this weapon
	void StepStation(ISA_FC_CombatData combat, string weapon)
	{
		int now = NextStation(combat, weapon);
		if (now < 0)
			return;
		int stations = m_aStores.Count();
		for (int step = 1; step <= stations; step++)
		{
			int i = (now + step) % stations;
			if (WeaponOn(combat, i) == weapon && m_aLeft[i] > 0)
			{
				m_iWanted = i;
				return;
			}
		}
	}

	//! The station the next one leaves from: the one stepped to, else from the outside in, left and right in turn. -1 if
	//! there is none
	int NextStation(ISA_FC_CombatData combat, string weapon)
	{
		int stations = m_aStores.Count();
		if (m_iWanted >= 0 && m_iWanted < stations && WeaponOn(combat, m_iWanted) == weapon && m_aLeft[m_iWanted] > 0)
			return m_iWanted;
		int best = -1;
		int bestKey = -1;
		for (int i = 0; i < stations; i++)
		{
			if (WeaponOn(combat, i) != weapon)
				continue;
			int out_ = Math.AbsInt(i * 2 - (stations - 1));
			int key = m_aLeft[i] * 100 + out_;
			if (key > bestKey)
			{
				best = i;
				bestKey = key;
			}
		}
		return best;
	}

	//! The next kind of weapon of these kinds aboard after `now`; `now` itself if it is the only one
	string NextWeapon(ISA_FC_CombatData combat, string now, bool airToAir)
	{
		array<string> kinds = {};
		foreach (ISA_FC_WeaponData weapon : combat.m_Arsenal.m_aWeapons)
		{
			if (weapon.IsAirToAir() == airToAir && Count(combat, weapon.m_sId) > 0)
				kinds.Insert(weapon.m_sId);
		}
		if (kinds.IsEmpty())
			return now;
		int at = kinds.Find(now);
		return kinds[(at + 1) % kinds.Count()];
	}

	//------------------------------------------------------------------------------------------------
	//! As it travels over the network
	string Encode()
	{
		string text = string.Format("%1;%2;%3;%4;%5;", Math.Round(m_fFuel), m_iRounds, m_iAmmo, m_iFlares, m_iChaff);
		for (int i = 0; i < m_aStores.Count(); i++)
		{
			text += string.Format("%1:%2,", m_aStores[i], m_aLeft[i]);
		}
		return text;
	}

	//! Takes over a message, kept within what the airframe can carry
	void Decode(ISA_FC_CombatData combat, string text, float internalFuel)
	{
		array<string> parts = {};
		text.Split(";", parts, false);
		if (parts.Count() < 6)
			return;
		m_iRounds = Math.ClampInt(parts[1].ToInt(), 0, combat.m_Gun.m_iRounds);
		m_iAmmo = Math.ClampInt(parts[2].ToInt(), 0, combat.m_Arsenal.m_aAmmo.Count() - 1);
		m_iFlares = Math.ClampInt(parts[3].ToInt(), 0, combat.m_iFlares);
		m_iChaff = Math.ClampInt(parts[4].ToInt(), 0, combat.m_iChaff);
		array<string> stations = {};
		parts[5].Split(",", stations, false);
		for (int i = 0; i < m_aStores.Count(); i++)
		{
			array<string> pair = {};
			if (i < stations.Count())
				stations[i].Split(":", pair, false);
			string id = "";
			if (pair.Count() > 0)
				id = pair[0];
			Hang(combat, i, id);
			if (pair.Count() > 1)
				m_aLeft[i] = Math.ClampInt(pair[1].ToInt(), 0, m_aLeft[i]);
		}
		m_fFuel = Math.Clamp(parts[0].ToFloat(), 0, FuelCapacity(combat, internalFuel));
	}
}

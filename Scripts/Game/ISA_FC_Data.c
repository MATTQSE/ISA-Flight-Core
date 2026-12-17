//! Every tunable number of an aircraft. One .conf per airframe (Configs/Aircraft), picked by the prefab.
//! Axes of the aircraft: +X right, +Y up, +Z forward. Positions are relative to the origin of the entity.
//! All of the sub objects must be written in a .conf, empty ones too: a missing one stops the aircraft.

[BaseContainerProps()]
class ISA_FC_MassData
{
	[Attribute("9000", desc: "Empty mass [kg]")]
	float m_fEmptyMass;
	[Attribute("3000", desc: "Internal fuel at spawn and its largest amount [kg]")]
	float m_fFuelCapacity;
	[Attribute("0", desc: "Stores and pilot [kg]")]
	float m_fPayload;
	[Attribute("19000", desc: "Largest mass at take off, shown in the rearming screen [kg]")]
	float m_fMaxMass;
	[Attribute("0 1.8 0", desc: "Centre of gravity [m]")]
	vector m_vCentreOfGravity;
	[Attribute("75000", desc: "Moment of inertia in pitch [kg m2]")]
	float m_fInertiaPitch;
	[Attribute("85000", desc: "Moment of inertia in yaw [kg m2]")]
	float m_fInertiaYaw;
	[Attribute("13000", desc: "Moment of inertia in roll [kg m2]")]
	float m_fInertiaRoll;
}

[BaseContainerProps()]
class ISA_FC_AeroData
{
	[Attribute("28", desc: "Wing area [m2]", category: "Lift")]
	float m_fWingArea;
	[Attribute("10", desc: "Wing span, for ground effect [m]", category: "Lift")]
	float m_fWingSpan;
	[Attribute("0.05", desc: "Lift coefficient at zero angle of attack", category: "Lift")]
	float m_fLiftZero;
	[Attribute("4.2", desc: "Lift coefficient per radian of angle of attack", category: "Lift")]
	float m_fLiftSlope;
	[Attribute("1.5", desc: "Largest lift coefficient", category: "Lift")]
	float m_fLiftMax;
	[Attribute("0.9", desc: "Largest lift coefficient pushing (negative)", category: "Lift")]
	float m_fLiftMaxNegative;
	[Attribute("28", desc: "Angle of attack where the wing stalls [deg]", category: "Lift")]
	float m_fStallAngle;
	[Attribute("12", desc: "Width of the fall into the full stall [deg]", category: "Lift")]
	float m_fStallWidth;
	[Attribute("1.1", desc: "Lift of the fully stalled wing as a flat plate", category: "Lift")]
	float m_fFlatPlate;
	[Attribute("0.7", desc: "Lift slope well above Mach 1, as a share of the subsonic one", category: "Lift")]
	float m_fSupersonicLiftFactor;
	[Attribute("0.12", desc: "Added lift close to the ground, as a share", category: "Lift")]
	float m_fGroundEffect;

	[Attribute("0.018", desc: "Drag coefficient without lift", category: "Drag")]
	float m_fDragZero;
	[Attribute("0.12", desc: "Induced drag: CD += K * CL * CL", category: "Drag")]
	float m_fInducedDrag;
	[Attribute("0.9", desc: "Mach where wave drag begins", category: "Drag")]
	float m_fWaveDragStart;
	[Attribute("1.1", desc: "Mach where wave drag is largest", category: "Drag")]
	float m_fWaveDragPeak;
	[Attribute("0.035", desc: "Wave drag coefficient at the peak", category: "Drag")]
	float m_fWaveDrag;
	[Attribute("0.7", desc: "Wave drag well above the peak, as a share of the peak", category: "Drag")]
	float m_fWaveDragSupersonic;
	[Attribute("1.2", desc: "Added drag coefficient broadside to the air (stall, tumble)", category: "Drag")]
	float m_fDragSeparated;
	[Attribute("0.025", desc: "Added drag coefficient with the gear down", category: "Drag")]
	float m_fDragGear;
	[Attribute("0.06", desc: "Added drag coefficient with the airbrake out", category: "Drag")]
	float m_fDragAirbrake;
	[Attribute("0.8", desc: "Side force coefficient per radian of sideslip", category: "Drag")]
	float m_fSideForce;

	[Attribute("0", desc: "Added drag coefficient of the stores carried", category: "Drag")]
	float m_fDragStores;
	[Attribute("0", desc: "Ground spoilers: share of the lift lost with the airbrake out on the ground", category: "Drag")]
	float m_fSpoilerLiftLoss;

	[Attribute("0", desc: "Wings that sweep by themselves with the Mach number (F-14)", category: "Sweep")]
	bool m_bVariableSweep;
	[Attribute("0.6", desc: "Mach where the wings begin to sweep", category: "Sweep")]
	float m_fSweepStartMach;
	[Attribute("1.1", desc: "Mach where they are fully swept", category: "Sweep")]
	float m_fSweepEndMach;
	[Attribute("0.12", desc: "How fast they move, share of the whole way per second", category: "Sweep")]
	float m_fSweepRate;
	[Attribute("0.72", desc: "Swept: lift slope and flap lift times this", category: "Sweep")]
	float m_fSweptLift;
	[Attribute("1.9", desc: "Swept: induced drag times this", category: "Sweep")]
	float m_fSweptInducedDrag;
	[Attribute("0.6", desc: "Swept: wave drag times this", category: "Sweep")]
	float m_fSweptWaveDrag;

	[Attribute("0.35", desc: "Added lift coefficient with full flaps", category: "Flaps")]
	float m_fFlapLift;
	[Attribute("0.045", desc: "Added drag coefficient with full flaps", category: "Flaps")]
	float m_fFlapDrag;
	[Attribute("0", desc: "The flaps come down by themselves when slow, while the engine runs", category: "Flaps")]
	bool m_bAutoFlaps;
	[Attribute("240", desc: "Gear down: fully out at and below this indicated speed [kt]", category: "Flaps")]
	float m_fAutoFlapGearFull;
	[Attribute("370", desc: "Gear down: fully in at and above this [kt]", category: "Flaps")]
	float m_fAutoFlapGearNone;
	[Attribute("180", desc: "Gear up, in flight: fully out at and below this [kt]", category: "Flaps")]
	float m_fAutoFlapCleanFull;
	[Attribute("250", desc: "Gear up: fully in at and above this [kt]", category: "Flaps")]
	float m_fAutoFlapCleanNone;
}

//! Kinds of engine. Only the jet is there so far; a piston engine with a propeller is to come
enum ISA_FC_EEngineType
{
	JET
}

[BaseContainerProps()]
class ISA_FC_EngineData
{
	[Attribute("0", UIWidgets.ComboBox, "Kind of engine", "", ParamEnumArray.FromEnum(ISA_FC_EEngineType))]
	ISA_FC_EEngineType m_eType;
	[Attribute("1", desc: "Number of engines")]
	int m_iCount;

	[Attribute("76000", desc: "Static sea level thrust of one engine, military power [N]", category: "Thrust")]
	float m_fThrustMilitary;
	[Attribute("127000", desc: "Static sea level thrust of one engine, full afterburner [N]. 0: no afterburner", category: "Thrust")]
	float m_fThrustAfterburner;
	[Attribute("0.06", desc: "Thrust at idle as a share of military", category: "Thrust")]
	float m_fIdleThrust;
	[Attribute("0.8", desc: "Thrust falls with (air density / sea level) to this power", category: "Thrust")]
	float m_fDensityPower;
	[Attribute("-0.2", desc: "Military thrust: factor 1 + A*M + B*M*M, this is A", category: "Thrust")]
	float m_fRamMilitaryA;
	[Attribute("0.15", desc: "This is B", category: "Thrust")]
	float m_fRamMilitaryB;
	[Attribute("0.0", desc: "Afterburner thrust: the same A", category: "Thrust")]
	float m_fRamAfterburnerA;
	[Attribute("0.2", desc: "Afterburner thrust: the same B", category: "Thrust")]
	float m_fRamAfterburnerB;
	[Attribute("2.5", desc: "Thrust fades out above this Mach number", category: "Thrust")]
	float m_fThrustMachLimit;

	[Attribute("0", desc: "Thrust vectoring: largest nozzle deflection [deg], 0: fixed nozzles", category: "Vectoring")]
	float m_fVectorAngle;
	[Attribute("7", desc: "Distance of the nozzles behind the centre of gravity [m]", category: "Vectoring")]
	float m_fVectorArm;
	[Attribute("0", desc: "The nozzles also deflect sideways", category: "Vectoring")]
	bool m_bVectorYaw;
	[Attribute("0", desc: "Reverse thrust as a share of military: on the ground with the airbrake out, above taxi speed", category: "Vectoring")]
	float m_fReverseThrust;

	[Attribute("0.8", desc: "Throttle position of military power. Above it the afterburner lights", category: "Response")]
	float m_fAfterburnerDetent;
	[Attribute("0.25", desc: "Smallest afterburner stage, as a share", category: "Response")]
	float m_fAfterburnerLeast;
	[Attribute("0.8", desc: "Time constant of the afterburner [s]", category: "Response")]
	float m_fAfterburnerTime;
	[Attribute("0.65", desc: "RPM at idle, as a share of full", category: "Response")]
	float m_fIdleRpm;
	[Attribute("1.8", desc: "Time constant spooling up [s]", category: "Response")]
	float m_fSpoolUpTime;
	[Attribute("1.5", desc: "Time constant spooling down [s]", category: "Response")]
	float m_fSpoolDownTime;
	[Attribute("12", desc: "Time to start [s]", category: "Response")]
	float m_fStartTime;
	[Attribute("3", desc: "Of that, the time the starter spools up before the engine turns [s]", category: "Response")]
	float m_fJfsTime;
	[Attribute("5", desc: "Time constant of running down after shut off [s]", category: "Response")]
	float m_fShutdownTime;

	[Attribute("0.15", desc: "Fuel flow of one engine at idle [kg/s]", category: "Fuel")]
	float m_fFuelIdle;
	[Attribute("1.5", desc: "Fuel flow of one engine, military [kg/s]", category: "Fuel")]
	float m_fFuelMilitary;
	[Attribute("7", desc: "Fuel flow of one engine, full afterburner [kg/s]", category: "Fuel")]
	float m_fFuelAfterburner;
	[Attribute("1", desc: "All fuel flows times this. 0: endless fuel", category: "Fuel")]
	float m_fFuelScale;
}

[BaseContainerProps()]
class ISA_FC_ControlData
{
	[Attribute("0", desc: "Angle of attack where the load factor available begins to fall, 0: no such schedule [deg]", category: "Fly by wire")]
	float m_fAoaGStart;
	[Attribute("20.4", desc: "Knee of that schedule [deg]. At the angle of attack limit 1 g is left", category: "Fly by wire")]
	float m_fAoaGKnee;
	[Attribute("7.3", desc: "Load factor available at the knee", category: "Fly by wire")]
	float m_fKneeG;
	[Attribute("0", desc: "Gear down the stick orders pitch rate, blended with angle of attack above 11 degrees", category: "Fly by wire")]
	bool m_bLandingGains;
	[Attribute("15", desc: "Gear down: angle of attack the limiter holds [deg]", category: "Fly by wire")]
	float m_fGearAoa;
	[Attribute("13", desc: "Gear down, landing gains: angle of attack above which the nose is pushed down [deg]", category: "Fly by wire")]
	float m_fGearAoaKnee;
	[Attribute("17", desc: "Angle of attack limit with the stores switch at CAT III [deg]", category: "Fly by wire")]
	float m_fCat3Aoa;
	[Attribute("0.65", desc: "Roll rate at CAT III, as a share", category: "Fly by wire")]
	float m_fCat3Roll;
	[Attribute("1", desc: "Roll rate with the gear down, as a share", category: "Fly by wire")]
	float m_fGearRoll;
	[Attribute("0", desc: "Angle of attack where the pedals begin to lose the rudder, 0: never [deg]", category: "Fly by wire")]
	float m_fRudderFadeStart;
	[Attribute("26", desc: "And where they have lost it [deg]", category: "Fly by wire")]
	float m_fRudderFadeEnd;
	[Attribute("0", desc: "The rudder rolls her about the flight path, not the nose, so that rolling raises no sideslip", category: "Fly by wire")]
	bool m_bRollOnPath;
	[Attribute("1", desc: "Fly by wire: the stick orders load factor, with G and angle of attack limiters. Off: the stick orders pitch rate", category: "Law")]
	bool m_bFlyByWire;
	[Attribute("9", desc: "Largest load factor the stick can order", category: "Law")]
	float m_fMaxG;
	[Attribute("-3", desc: "Smallest load factor", category: "Law")]
	float m_fMinG;
	[Attribute("25", desc: "Angle of attack limiter [deg]", category: "Law")]
	float m_fMaxAoa;
	[Attribute("-8", desc: "Angle of attack limiter pushing [deg]", category: "Law")]
	float m_fMinAoa;
	[Attribute("3", desc: "Strength of the angle of attack limiter [1/s]", category: "Law")]
	float m_fAoaLimiterGain;
	[Attribute("0.5", desc: "How hard the law corrects the load factor", category: "Law")]
	float m_fGFeedback;
	[Attribute("1", desc: "Without fly by wire: the trim follows by itself so that level flight needs no stick", category: "Law")]
	bool m_bAutoTrim;
	[Attribute("2", desc: "Without fly by wire and without auto trim: angle of attack the nose seeks [deg]", category: "Law")]
	float m_fTrimAoa;

	[Attribute("1", desc: "Pitch and roll acceleration well above Mach 1, as a share", category: "Authority")]
	float m_fSupersonicControl;
	[Attribute("0", desc: "Load factor that breaks the airframe, 0: unbreakable. For aircraft without fly by wire", category: "Law")]
	float m_fBreakingG;

	[Attribute("40", desc: "Largest pitch rate [deg/s]", category: "Pitch")]
	float m_fMaxPitchRate;
	[Attribute("170", desc: "Largest pitch acceleration [deg/s2]", category: "Pitch")]
	float m_fMaxPitchAccel;
	[Attribute("0.25", desc: "Time constant of the pitch response [s]", category: "Pitch")]
	float m_fPitchTime;
	[Attribute("1.5", desc: "Natural pitch stability toward the airflow [1/s2]", category: "Pitch")]
	float m_fPitchStability;

	[Attribute("270", desc: "Largest roll rate [deg/s]", category: "Roll")]
	float m_fMaxRollRate;
	[Attribute("600", desc: "Largest roll acceleration [deg/s2]", category: "Roll")]
	float m_fMaxRollAccel;
	[Attribute("0.2", desc: "Time constant of the roll response [s]", category: "Roll")]
	float m_fRollTime;
	[Attribute("0.4", desc: "Roll rate at high angle of attack, as a share", category: "Roll")]
	float m_fHighAoaRoll;

	[Attribute("20", desc: "Largest yaw rate by the pedals [deg/s]", category: "Yaw")]
	float m_fMaxYawRate;
	[Attribute("60", desc: "Largest yaw acceleration [deg/s2]", category: "Yaw")]
	float m_fMaxYawAccel;
	[Attribute("0.4", desc: "Time constant of the yaw response [s]", category: "Yaw")]
	float m_fYawTime;
	[Attribute("3", desc: "Weathercock stability [1/s2]", category: "Yaw")]
	float m_fYawStability;

	[Attribute("8000", desc: "Dynamic pressure [Pa] where the control surfaces have their full effect. 8000 Pa is about 220 kt", category: "Authority")]
	float m_fFullControlPressure;
	[Attribute("0.8", desc: "Nose drop past the stall [rad/s2]", category: "Stall")]
	float m_fStallPitchDown;
	[Attribute("0.6", desc: "Wing drop past the stall [rad/s2]", category: "Stall")]
	float m_fStallRollDrop;

	[Attribute("2.5", desc: "How fast a key moves the stick out [1/s]", category: "Keyboard")]
	float m_fStickRate;
	[Attribute("4", desc: "How fast the stick comes back [1/s]", category: "Keyboard")]
	float m_fStickReturnRate;
	[Attribute("0.35", desc: "How fast the keys move the throttle [1/s]", category: "Keyboard")]
	float m_fThrottleRate;
	[Attribute("1", desc: "Expo of the gamepad stick: 1 linear, 2 softer in the middle", category: "Keyboard")]
	float m_fStickExpo;
}

[BaseContainerProps()]
class ISA_FC_Wheel
{
	[Attribute("0 0 0", desc: "Bottom of the tyre with the leg fully stretched [m]")]
	vector m_vPosition;
	[Attribute("0", desc: "Largest steering angle [deg], 0: not steered")]
	float m_fSteer;
	[Attribute("1", desc: "Has a brake")]
	bool m_bBrake;
}

[BaseContainerProps()]
class ISA_FC_Point
{
	[Attribute("0 0 0", desc: "[m]")]
	vector m_vPosition;
}

[BaseContainerProps()]
class ISA_FC_GearData
{
	[Attribute(desc: "Wheels. The nose or tail wheel and the mains share the weight by their distance from the centre of gravity")]
	ref array<ref ISA_FC_Wheel> m_aWheels;

	[Attribute("0.2", desc: "How far the legs give under the standing aircraft [m]", category: "Legs")]
	float m_fStaticCompression;
	[Attribute("0.5", desc: "Longest travel of a leg [m]", category: "Legs")]
	float m_fTravel;
	[Attribute("0.7", desc: "Damping ratio", category: "Legs")]
	float m_fDamping;
	[Attribute("5", desc: "Sink rate at touch down that breaks the aircraft [m/s]", category: "Legs")]
	float m_fMaxSinkRate;
	[Attribute("4", desc: "Time to raise or lower [s]", category: "Legs")]
	float m_fRetractTime;
	[Attribute("1", desc: "Retractable", category: "Legs")]
	bool m_bRetractable;

	[Attribute("0.025", desc: "Rolling friction", category: "Tyres")]
	float m_fRollingFriction;
	[Attribute("0.5", desc: "Friction of the full brake", category: "Tyres")]
	float m_fBrakeFriction;
	[Attribute("0.8", desc: "Side grip", category: "Tyres")]
	float m_fSideFriction;
	[Attribute("2.5", desc: "Stiffness of the grip [s/m]", category: "Tyres")]
	float m_fGripStiffness;
	[Attribute("60", desc: "Speed where the steering has faded [m/s]", category: "Tyres")]
	float m_fSteerFadeSpeed;
	[Attribute("0.1", desc: "Steering left at that speed, as a share", category: "Tyres")]
	float m_fSteerAtSpeed;
	[Attribute("0.35", desc: "The steering never asks for a tighter turn than this side load [g]", category: "Tyres")]
	float m_fSteerLoad;
	[Attribute("0.6", desc: "Share of the rolling moment of the side grip taken away, against tipping over in a turn", category: "Tyres")]
	float m_fTipResistance;
	[Attribute("4", desc: "How firmly the yaw rate is held to the steered turn on the ground [1/s], 0: tyres alone", category: "Tyres")]
	float m_fYawHold;

	float Wheelbase()
	{
		float front = m_aWheels[0].m_vPosition[2];
		float rear = front;
		foreach (ISA_FC_Wheel wheel : m_aWheels)
		{
			front = Math.Max(front, wheel.m_vPosition[2]);
			rear = Math.Min(rear, wheel.m_vPosition[2]);
		}
		return front - rear;
	}

	//! Shared by the tyre model and the visible fork. The result is in radians.
	float SteeringLimit(float degrees, float speed, float wheelbase)
	{
		float fade = Math.Lerp(1, m_fSteerAtSpeed, ISA_FC_Math.Share(speed, 5, m_fSteerFadeSpeed));
		float tightest = Math.Atan2(m_fSteerLoad * ISA_FC_Math.GRAVITY * wheelbase, Math.Max(1, speed * speed));
		return Math.Min(degrees * fade * Math.DEG2RAD, tightest);
	}
}

[BaseContainerProps()]
class ISA_FC_StructureData
{
	[Attribute(desc: "Points of the airframe that must not hit anything: nose, tail, wing tips, belly, fin")]
	ref array<ref ISA_FC_Point> m_aPoints;
	[Attribute("100", desc: "Damage it takes from weapons before it is lost")]
	float m_fHitPoints;
	[Attribute("5", desc: "Clean radar cross section seen from ahead [m2]")]
	float m_fRadarSection;
	[Attribute("0", desc: "Frontal section with every external station full [m2], zero keeps the clean value")]
	float m_fLoadedRadarSection;

	float FrontalSection(float externalShare)
	{
		if (m_fLoadedRadarSection <= 0)
			return m_fRadarSection;
		return Math.Lerp(m_fRadarSection, m_fLoadedRadarSection, externalShare);
	}

	[Attribute("3", desc: "Speed into the ground that destroys at a point of the airframe [m/s]")]
	float m_fCrashImpactSpeed;
	[Attribute("40", desc: "Speed along the ground that destroys a sliding airframe [m/s]")]
	float m_fCrashSlideSpeed;
	[Attribute("0.45", desc: "Friction of the sliding airframe")]
	float m_fSlideFriction;
	[Attribute(desc: "Spawned by the server where the aircraft is destroyed. Empty: nothing", uiwidget: UIWidgets.ResourceNamePicker, params: "et")]
	ResourceName m_sWreckEffect;
}

//! Stand-in shape drawn by script while the aircraft has no model of its own
[BaseContainerProps()]
class ISA_FC_PlaceholderData
{
	[Attribute("1", desc: "Draw the stand-in. Turn off for an airframe with a model")]
	bool m_bShow;
	[Attribute("{F86D3CB57194D585}Assets/Props/Industrial/CargoContainer_01/Data/CargoContainer_01_10ft_Olive.emat", UIWidgets.ResourcePickerThumbnail, params: "emat")]
	ResourceName m_sMaterial;
	[Attribute("15", desc: "Length [m]")]
	float m_fLength;
}

//! Head up display. A .conf may leave it out: then the values here count
[BaseContainerProps()]
class ISA_FC_HudData
{
	[Attribute("1", desc: "Has a head up display")]
	bool m_bShow = true;
	[Attribute("1", desc: "Size of all of it, as seen by the pilot")]
	float m_fScale = 1;
	[Attribute("13", desc: "Angle of attack on the approach: the middle of the bracket [deg]")]
	float m_fApproachAoa = 13;
}

enum ISA_FC_ESwitch
{
	TOGGLE,
	KNOB,
	BUTTON,
	HANDLE,
	GUARD
}

//! One thing in the cockpit that can be clicked. tools/f16_controls.py writes them
[BaseContainerProps()]
class ISA_FC_SwitchData
{
	[Attribute(desc: "What it does is told by this")]
	string m_sId;
	[Attribute("", desc: "Optional sound event suffix for a momentary audio preview button")]
	string m_sPreviewSound;
	[Attribute("0", desc: "The cockpit mesh already contains this control. Only add the input target.")]
	bool m_bEmbedded;
	[Attribute("0", desc: "Leave this control at its rest pose with no mouse or panel binding input")]
	bool m_bStaticOnly;
	[Attribute("0", desc: "Two-way rocker. Keep the selected value and return the cap to centre.")]
	bool m_bRocker;
	[Attribute("", desc: "Optional panel key text. Separate two lines with |")]
	string m_sKeyLabel;
	[Attribute("0 0 0", desc: "Left, top and side on the render target. Zero size hides the key.")]
	vector m_vKeyCell;
	[Attribute(desc: "Shown when pointed at")]
	string m_sName;
	[Attribute("0 0 0")]
	vector m_vPosition;
	[Attribute("0 1 0", desc: "Out of the surface it sits in")]
	vector m_vUp;
	[Attribute("0 0 1", desc: "Along the surface, the way a lever goes up")]
	vector m_vOn;
	[Attribute("0.012", desc: "[m]")]
	float m_fRadius;
	[Attribute("0", desc: "0 toggle, 1 knob, 2 button, 3 gear handle, 4 guarded switch")]
	int m_iKind;
	[Attribute("2")]
	int m_iPositions;
	[Attribute("0")]
	int m_iStart;
	[Attribute(desc: "What the places are called, from the first up, parted by |")]
	string m_sPlaces;
	[Attribute(desc: "Its own model, made round its pivot; empty: the cockpit's model of its kind", uiwidget: UIWidgets.ResourcePickerThumbnail, params: "et")]
	ResourceName m_sModel;
	[Attribute("0 0 0", desc: "Where its own model turns and slides")]
	vector m_vPivot;
	[Attribute("1 0 0", desc: "What it turns about and slides along")]
	vector m_vAxis;
	[Attribute("0", desc: "Uniform angle per step from the model's initial position [deg]")]
	float m_fDetentAngle;
	[Attribute(desc: "[deg] turn about the axis, by state")]
	ref array<float> m_aTurns;
	[Attribute(desc: "[m] slide along the axis, by state; a button's second is how far it goes in")]
	ref array<float> m_aSlides;
}

//! One turn (or slide) of an instrument's moving part, as FlightGear's animation of it
[BaseContainerProps()]
class ISA_FC_GaugeTerm
{
	[Attribute(desc: "What drives it, an ISA_FC_EGauge")]
	int m_iValue;
	[Attribute(desc: "Slides along the axis instead of turning about it")]
	bool m_bSlide;
	[Attribute("0 0 0", desc: "What it turns about, unmoved")]
	vector m_vCentre;
	[Attribute("1 0 0")]
	vector m_vAxis;
	[Attribute(desc: "Values, rising")]
	ref array<float> m_aIn;
	[Attribute(desc: "[deg] or [m] at those values")]
	ref array<float> m_aOut;
}

//! A needle, dial or drum of an instrument: its own model, made round its pivot
[BaseContainerProps()]
class ISA_FC_GaugeData
{
	[Attribute()]
	string m_sName;
	[Attribute(uiwidget: UIWidgets.ResourcePickerThumbnail, params: "et")]
	ResourceName m_sModel;
	[Attribute("0 0 0")]
	vector m_vPivot;
	[Attribute(desc: "Its turns, the first the outermost")]
	ref array<ref ISA_FC_GaugeTerm> m_aTerms;
}

//! Square cell in the shared 1024-unit cockpit layout. A screen mesh may sample it from either seat.
[BaseContainerProps()]
class ISA_FC_InstrumentData
{
	[Attribute("", desc: "Page name, e.g. FLIGHT, HEADING or ALTIMETER")]
	string m_sPage;
	[Attribute("", desc: "Optional fixed page in this cell for a passenger")]
	string m_sObserverPage;
	[Attribute("0", desc: "Selectable pilot display, 1 to 4. Zero uses the fixed page.")]
	int m_iDisplay;
	[Attribute("0", desc: "Selectable passenger display, 1 to 4. Zero uses the fixed page.")]
	int m_iObserverDisplay;
	[Attribute("0", desc: "Use the specified page with local brightness, contrast and power instead of a menu")]
	bool m_bFixedFormat;
	[Attribute("0", desc: "Green monochrome display for pilot (1), observer (2) or both (3)")]
	int m_iMonoSeats;
	[Attribute("0 0 256", desc: "Left, top and side of the square cell")]
	vector m_vCell;
	[Attribute("0", desc: "Start of the dial scale")]
	float m_fLow;
	[Attribute("100", desc: "End of the dial scale")]
	float m_fHigh;
	[Attribute("5", desc: "Major divisions of the dial")]
	int m_iDivisions;
	[Attribute("1", desc: "Reading per scale unit")]
	float m_fScale;
	[Attribute("0", desc: "Airspeed where the second scale starts. Zero selects a single scale.")]
	float m_fCrossover;
	[Attribute("0 0 0", desc: "Optional tape reference marks in display units")]
	vector m_vMarks;
	[Attribute("0", desc: "Optional highlighted tape reference in display units")]
	float m_fReference;
	[Attribute("", desc: "Optional scale caption")]
	string m_sCaption;
}

//! Pixel coordinates on a 1024-square sheet. A mask can combine several conditions.
[BaseContainerProps()]
class ISA_FC_LegendData
{
	[Attribute("0")]
	int m_iSignal;
	[Attribute("0 0 0", desc: "Left, top and width in pixels")]
	vector m_vWindow;
	[Attribute("0")]
	int m_iHeight;
	[Attribute("0 0 0", desc: "Optional alternate source left, top and width")]
	vector m_vSource;
	[Attribute("0")]
	int m_iSourceHeight;
}

//! A cockpit with live screens. The numbers are of the aircraft's own frame
[BaseContainerProps()]
class ISA_FC_CockpitData
{
	[Attribute("0", desc: "Stroke HUD and colour MFDs with a scaled flight display overlay")]
	bool m_bStrokeDisplays;
	[Attribute(desc: "Prefab with the faces of the screens", uiwidget: UIWidgets.ResourcePickerThumbnail, params: "et")]
	ResourceName m_sScreens;
	[Attribute(desc: "Optional cockpit annunciator sheet", uiwidget: UIWidgets.ResourcePickerThumbnail, params: "edds")]
	ResourceName m_sLampSheet;
	[Attribute(desc: "Windows on the annunciator sheet")]
	ref array<ref ISA_FC_LegendData> m_aLegends;
	[Attribute("", desc: "Optional passenger slot with local instrument displays")]
	string m_sObserverSlot;
	[Attribute("0 0 0", desc: "Observer eye in aircraft coordinates. Zero keeps the character camera.")]
	vector m_vObserverEye;
	[Attribute("0 0 0", desc: "Right upper panel lamp in aircraft coordinates, mirrored on the left. Zero uses the seat offset.")]
	vector m_vPanelLight;
	[Attribute("0 0 0", desc: "Observer upper panel lamp, mirrored as for the pilot.")]
	vector m_vObserverPanelLight;
	[Attribute("0.76", desc: "Centre lamp level for the material of the lower instrument panel.")]
	float m_fPanelLampLevel = 0.76;
	[Attribute(desc: "Optional pages on the cockpit render target. Empty keeps the existing cockpit layout.")]
	ref array<ref ISA_FC_InstrumentData> m_aInstruments;
	[Attribute(desc: "Layout with the render target the screens show", uiwidget: UIWidgets.ResourcePickerThumbnail, params: "layout")]
	ResourceName m_sLayout;
	[Attribute("0 0 0", desc: "Eye of the seated pilot")]
	vector m_vEye;
	[Attribute("0.12", desc: "Half width of the combining glass of the HUD [m]")]
	float m_fHudHalf;
	[Attribute("0", desc: "Height of its lower edge [m]")]
	float m_fHudBottom;
	[Attribute("0", desc: "Height of its upper edge [m]")]
	float m_fHudTop;
	[Attribute("0", desc: "How far ahead it stands [m]")]
	float m_fHudZ;
	[Attribute("0", desc: "How far ahead its lower edge is, where the glass leans; 0: at m_fHudZ [m]")]
	float m_fHudBottomZ;
	[Attribute("0", desc: "How far ahead its upper edge is; 0: at m_fHudZ [m]")]
	float m_fHudTopZ;
	[Attribute("0.8", desc: "Size of the HUD's layout on this glass")]
	float m_fHudScale;
	[Attribute(uiwidget: UIWidgets.ResourcePickerThumbnail, params: "et")]
	ResourceName m_sToggle;
	[Attribute(uiwidget: UIWidgets.ResourcePickerThumbnail, params: "et")]
	ResourceName m_sKnob;
	[Attribute(uiwidget: UIWidgets.ResourcePickerThumbnail, params: "et")]
	ResourceName m_sHandle;
	[Attribute(uiwidget: UIWidgets.ResourcePickerThumbnail, params: "et")]
	ResourceName m_sGuard;
	[Attribute()]
	ref array<ref ISA_FC_SwitchData> m_aSwitches;
	[Attribute(desc: "Optional local display controls for the passenger. Never sent to the pilot controller.")]
	ref array<ref ISA_FC_SwitchData> m_aObserverSwitches;
	[Attribute()]
	ref array<ref ISA_FC_GaugeData> m_aGauges;
}

[BaseContainerProps()]
class ISA_FC_HandsData
{
	[Attribute(desc: "Where the right wrist is when the hand holds the stick (aircraft space)")]
	vector m_vStick;
	[Attribute(desc: "Turn of the right hand, degrees")]
	vector m_vStickTurn;
	[Attribute(desc: "Where the left wrist is on the throttle, at the middle of its travel")]
	vector m_vThrottle;
	[Attribute(desc: "Turn of the left hand, degrees")]
	vector m_vThrottleTurn;
	[Attribute(desc: "The axle the throttle turns on")]
	vector m_vThrottleAxle;
	[Attribute("26", desc: "How far the throttle swings from idle to full, degrees")]
	float m_fThrottleSwing;
}

[BaseContainerProps()]
class ISA_FC_FxData
{
	[Attribute(desc: "Mouth of each nozzle")]
	ref array<ref ISA_FC_Point> m_aNozzles;
	[Attribute("4.8 1.9 -1.5", desc: "Right wing tip, where its vortex leaves")]
	vector m_vWingtip;
	[Attribute("1", desc: "Vapour over strakes at high load")]
	bool m_bStrakes;
	[Attribute("1 2.2 0.5", desc: "Right strake, middle of the vapour")]
	vector m_vStrake;
	[Attribute("0 1.9 -0.5", desc: "Middle of the fuselage where the transonic cloud stands")]
	vector m_vBody;
	[Attribute("8000", desc: "Contrails above this height [m]")]
	float m_fContrailHeight;
	[Attribute("680", desc: "Bingo call below this fuel [kg]")]
	float m_fBingoFuel;
	[Attribute("", UIWidgets.ResourcePickerThumbnail, desc: "Afterburner flame; empty for the core's own", params: "ptc")]
	ResourceName m_sFlame;
	[Attribute("", UIWidgets.ResourcePickerThumbnail, desc: "Shock diamonds in the afterburner plume; empty for the core's own", params: "ptc")]
	ResourceName m_sDiamonds;
}

[BaseContainerProps()]
class ISA_FC_LampData
{
	[Attribute("", desc: "NAV_RED, NAV_GREEN, NAV_WHITE, FORMATION, BEACON, LANDING or TAXI")]
	string m_sKind;
	[Attribute("0 0 0", desc: "Light position in the aircraft frame")]
	vector m_vPosition;
	[Attribute("1 1 1", desc: "RGB of a point light")]
	vector m_vColor;
	[Attribute("6", desc: "Light range in metres")]
	float m_fRadius;
	[Attribute("4")]
	float m_fIntensity;
	[Attribute("0 0 1", desc: "Spotlight direction in the aircraft frame")]
	vector m_vDirection;
	[Attribute("28", desc: "Spotlight cone in degrees")]
	float m_fCone;
}

[BaseContainerProps(configRoot: true)]
class ISA_FC_AircraftData
{
	[Attribute("", desc: "Stable addon identifier for instrument and light layouts, independent of display name")]
	string m_sPresentationId;
	[Attribute("Aircraft", desc: "Name on the HUD")]
	string m_sName;
	[Attribute()]
	ref ISA_FC_MassData m_Mass;
	[Attribute()]
	ref ISA_FC_AeroData m_Aero;
	[Attribute()]
	ref ISA_FC_EngineData m_Engine;
	[Attribute()]
	ref ISA_FC_ControlData m_Control;
	[Attribute()]
	ref ISA_FC_GearData m_Gear;
	[Attribute()]
	ref ISA_FC_StructureData m_Structure;
	[Attribute()]
	ref ISA_FC_PlaceholderData m_Placeholder;
	[Attribute()]
	ref ISA_FC_HudData m_Hud;
	[Attribute(desc: "Weapons and radar. Left out: an unarmed aircraft")]
	ref ISA_FC_CombatData m_Combat;
	[Attribute(desc: "Moving parts of the airframe, each a model of its own. See ISA_FC_Airframe")]
	ref array<ref ISA_FC_PartData> m_aParts;
	[Attribute(desc: "Cockpit with live screens. Left out: the instruments are drawn on the player's screen")]
	ref ISA_FC_CockpitData m_Cockpit;
	[Attribute(desc: "Where flames and vapour come from. Left out: guessed from the size")]
	ref ISA_FC_FxData m_Fx;
	[Attribute(desc: "Exterior lights. Omit or leave empty to keep the original layout.")]
	ref array<ref ISA_FC_LampData> m_aLights;
	[Attribute(desc: "What the pilot's hands hold. Left out: the hands stay as the seat's animation has them")]
	ref ISA_FC_HandsData m_Hands;

	//------------------------------------------------------------------------------------------------
	static ISA_FC_AircraftData Load(ResourceName path)
	{
		Resource resource = Resource.Load(path);
		if (!resource || !resource.IsValid())
			return null;
		ISA_FC_AircraftData data = ISA_FC_AircraftData.Cast(BaseContainerTools.CreateInstanceFromContainer(resource.GetResource().ToBaseContainer()));
		if (!data || !data.m_Mass || !data.m_Aero || !data.m_Engine || !data.m_Control || !data.m_Gear || !data.m_Structure || !data.m_Placeholder)
			return null;
		if (!data.m_Gear.m_aWheels)
			data.m_Gear.m_aWheels = new array<ref ISA_FC_Wheel>();
		if (!data.m_Structure.m_aPoints)
			data.m_Structure.m_aPoints = new array<ref ISA_FC_Point>();
		if (!data.m_Hud)
			data.m_Hud = new ISA_FC_HudData();
		if (!data.m_Fx)
		{
			data.m_Fx = new ISA_FC_FxData();
			vector middle = data.m_Mass.m_vCentreOfGravity;
			float size = data.m_Placeholder.m_fLength;
			data.m_Fx.m_vWingtip = Vector(data.m_Aero.m_fWingSpan * 0.5, middle[1], -1.5);
			data.m_Fx.m_vStrake = Vector(1.2, middle[1] + 0.4, 0.5);
			data.m_Fx.m_vBody = Vector(0, middle[1], -size * 0.03);
			data.m_Fx.m_bStrakes = false;
			data.m_Fx.m_fContrailHeight = 8000;
			data.m_Fx.m_fBingoFuel = data.m_Mass.m_fFuelCapacity * 0.2;
		}
		if (!data.m_Fx.m_aNozzles)
		{
			data.m_Fx.m_aNozzles = new array<ref ISA_FC_Point>();
			for (int n = 0; n < data.m_Engine.m_iCount; n++)
			{
				ISA_FC_Point mouth = new ISA_FC_Point();
				float side = (n - (data.m_Engine.m_iCount - 1) * 0.5) * 1.4;
				mouth.m_vPosition = Vector(side, data.m_Mass.m_vCentreOfGravity[1], -data.m_Placeholder.m_fLength * 0.42);
				data.m_Fx.m_aNozzles.Insert(mouth);
			}
		}
		if (data.m_Combat && !data.m_Combat.Prepare())
		{
			PrintFormat("[ISA_FC] armament of '%1' is incomplete, flying unarmed", path);
			data.m_Combat = null;
		}
		return data;
	}
}

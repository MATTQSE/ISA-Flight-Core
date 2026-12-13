//! The upfront controls: the keys of the integrated control panel, the dobber under it and the pages of the data
//! entry display, after the DCS F-16C guide. Five lines; the field between asterisks takes what is typed.
class ISA_FC_Ded
{
	protected static const float FEET = 3.28084;
	protected static const float KNOTS = 1.94384;
	protected static const float MILE = 1852;

	protected ISA_FC_Avionics m_Avionics;
	protected string m_sPage = "CNI";
	protected string m_sBefore = "CNI";     // where an override button goes back to
	protected int m_iField;
	protected string m_sTyped;
	protected int m_iEdit = 1;              // manual programme being edited
	protected bool m_bWind;
	protected int m_iCruise;                // 0 TOS, 1 RNG, 2 HOME
	protected vector m_vHere;
	protected int m_iSub;                   // the sub page of VIP, NAV, INS, VRP, OFP, HMCS and GPS, stepped by SEQ

	void ISA_FC_Ded(ISA_FC_Avionics avionics)
	{
		m_Avionics = avionics;
	}

	protected void Open(string page)
	{
		m_sPage = page;
		m_iField = 0;
		m_sTyped = "";
		m_iSub = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! A key of the control panel: the top row, the keypad, RCL, ENTR and the increment rocker
	void Key(string key, ISA_FC_State state)
	{
		m_vHere = m_Avionics.Here(state.m_vPosition);
		if (key == "COM1" || key == "COM2" || key == "IFF" || key == "LIST")
		{
			// pressed again: back to where it was
			if (m_sPage == key)
				Open(m_sBefore);
			else
			{
				m_sBefore = m_sPage;
				Open(key);
			}
			return;
		}
		if (key == "A-A" || key == "A-G" || key == "WX")
			return;
		// on the two menus RCL and ENTR also choose a page (after the FlightGear F-16, GPL-2.0)
		if (m_sPage == "LIST" && (key == "RCL" || key == "ENTR"))
		{
			if (key == "RCL")
				Open("INTG");
			else
				Open("DLNK");
			return;
		}
		if (m_sPage == "MISC" && key == "RCL")
		{
			Open("HMCS");
			return;
		}
		if (key == "RCL")
		{
			if (m_sTyped.Length() > 0)
				m_sTyped = m_sTyped.Substring(0, m_sTyped.Length() - 1);
			return;
		}
		if (key == "ENTR")
		{
			Enter();
			return;
		}
		if (key == "INC" || key == "DEC")
		{
			Step(key == "INC");
			return;
		}

		// a figure
		if (m_sPage == "CNI")
		{
			array<string> priority = {"", "ILS", "ALOW", "", "STPT", "CRUS", "TIME", "MARK", "FIX", "ACAL"};
			int number = key.ToInt();
			if (number >= 0 && number < priority.Count() && priority[number] != "")
				Open(priority[number]);
		}
		else if (m_sPage == "LIST")
		{
			array<string> list = {"MISC", "DEST", "BNGO", "VIP", "NAV", "MAN", "INS", "EWS", "MODE", "VRP"};
			int item = key.ToInt();
			if (item >= 0 && item < list.Count())
				Open(list[item]);
		}
		else if (m_sPage == "MISC")
		{
			array<string> misc = {"HARM", "CORR", "MAGV", "OFP", "INSM", "LASR", "GPS", "DRNG", "BULL", "WPT"};
			int entry = key.ToInt();
			if (entry >= 0 && entry < misc.Count())
				Open(misc[entry]);
		}
		// on the two mode fields of the laser page the M-SEL key changes over
		else if (m_sPage == "LASR" && (m_iField == 2 || m_iField == 3))
		{
			if (key == "0" && m_iField == 2)
				ISA_FC_Laser.s_bTrainAg = !ISA_FC_Laser.s_bTrainAg;
			else if (key == "0")
				ISA_FC_Laser.s_bTrainAa = !ISA_FC_Laser.s_bTrainAa;
		}
		else if (Fields() > 0 && (m_sTyped.Length() < 6 || (m_sPage == "STPT" && m_iField == 1 && m_sTyped.Length() < 10)))
			m_sTyped += key;
	}

	//! The dobber: left returns, right sequences, up and down move the asterisks
	void Dobber(string way)
	{
		if (way == "RTN")
		{
			Open("CNI");
			return;
		}
		if (way == "SEQ")
		{
			if (m_sPage == "CNI")
				m_bWind = !m_bWind;
			else if (m_sPage == "CRUS")
				m_iCruise = (m_iCruise + 1) % 3;
			else if (m_sPage == "CMDS")
				Open("CHAFF");
			else if (m_sPage == "CHAFF")
				Open("FLARE");
			else if (m_sPage == "FLARE")
				Open("EWS");
			else if (m_sPage == "EWS")
				Open("CMDS");
			else
			{
				int subs = SubPages();
				if (subs > 1)
					m_iSub = (m_iSub + 1) % subs;
			}
			return;
		}
		int fields = Fields();
		if (fields == 0)
			return;
		int move = 1;
		if (way == "UP")
			move = -1;
		m_iField = (m_iField + move + fields) % fields;
		m_sTyped = "";
	}

	protected int SubPages()
	{
		switch (m_sPage)
		{
			case "VIP": return 2;
			case "NAV": return 2;
			case "INS": return 2;
			case "VRP": return 2;
			case "OFP": return 4;
			case "HMCS": return 2;
			case "GPS": return 2;
		}
		return 1;
	}

	protected int Fields()
	{
		switch (m_sPage)
		{
			case "ILS": return 3;
			case "LASR": return 5;
			case "ALOW": return 2;
			case "STPT": return 3;
			case "BNGO": return 1;
			case "CMDS": return 2;
			case "CHAFF": return 4;
			case "FLARE": return 4;
			case "COM1": return 1;
			case "COM2": return 1;
		}
		return 0;
	}

	protected void Step(bool up)
	{
		int way = 1;
		if (!up)
			way = -1;
		if (m_sPage == "TIME")
		{
			if (up)
				m_Avionics.m_bHackRunning = !m_Avionics.m_bHackRunning;
			else
			{
				m_Avionics.m_bHackRunning = false;
				m_Avionics.m_fHack = 0;
			}
		}
		else if (m_sPage == "CHAFF" || m_sPage == "FLARE")
			m_iEdit = (m_iEdit - 1 + way + 4) % 4 + 1;
		else if (m_sPage == "COM1")
			m_Avionics.m_iUhf = (m_Avionics.m_iUhf - 1 + way + 20) % 20 + 1;
		else if (m_sPage == "COM2")
			m_Avionics.m_iVhf = (m_Avionics.m_iVhf - 1 + way + 20) % 20 + 1;
		else
			m_Avionics.StepPoint(way);
	}

	protected void Enter()
	{
		if (m_sPage == "MARK")
		{
			m_Avionics.Mark(m_vHere);
			return;
		}
		if (m_sTyped == "")
			return;
		int value = m_sTyped.ToInt();
		switch (m_sPage)
		{
			case "ILS":
				// the channel, where nought changes the band; the frequency without its point; the course
				if (m_iField == 0 && value == 0)
					m_Avionics.m_bTacanY = !m_Avionics.m_bTacanY;
				else if (m_iField == 0 && value <= 126)
					m_Avionics.m_iTacan = value;
				else if (m_iField == 1 && value >= 10810 && value <= 11195)
					m_Avionics.m_iIls = value;
				else if (m_iField == 2 && value <= 360)
					m_Avionics.m_iCourse = value % 360;
				break;
			case "ALOW":
				if (m_iField == 0)
					m_Avionics.m_iCaraLow = value;
				else
					m_Avionics.m_iFloor = value;
				break;
			case "BNGO":
				m_Avionics.m_iBingo = value;
				break;
			case "LASR":
				// what cannot be a code stays typed, to be recalled
				if (m_iField <= 1 && !ISA_FC_Laser.IsCode(value))
					return;
				if (m_iField == 0)
					ISA_FC_Laser.s_iTgpCode = value;
				else if (m_iField == 1)
					ISA_FC_Laser.s_iLstCode = value;
				else if (m_iField == 4 && value >= 0 && value <= 176)
					ISA_FC_Laser.s_iLaserTime = value;
				break;
			case "STPT":
				vector at = m_Avionics.Point();
				if (m_iField == 0)
				{
					if (value > 0 && value < ISA_FC_Avionics.POINTS)
						m_Avionics.m_iPoint = value;
				}
				else
				{
					// the map's grid as one number, 2 to 10 figures, east half then north half (10 km to 1 m), to
					// the middle of its square; the height in feet
					if (m_iField == 1)
					{
						int half = m_sTyped.Length() / 2;
						if (half * 2 != m_sTyped.Length())
							return;
						int square = Math.Pow(10, 5 - half);
						at[0] = m_sTyped.Substring(0, half).ToInt() * square + square / 2;
						at[2] = m_sTyped.Substring(half, half).ToInt() * square + square / 2;
					}
					else
						at[1] = value / FEET;
					m_Avionics.m_aPoints[m_Avionics.m_iPoint] = at;
				}
				break;
			case "COM1": m_Avionics.m_iUhf = Math.ClampInt(value, 1, 20); break;
			case "COM2": m_Avionics.m_iVhf = Math.ClampInt(value, 1, 20); break;
			case "CMDS":
				// the set must be standing by for its numbers to be changed
				if (m_Avionics.m_iCmds != ISA_FC_Avionics.CMDS_STBY)
					break;
				if (m_iField == 0)
					m_Avionics.m_iBingoChaff = value;
				else
					m_Avionics.m_iBingoFlare = value;
				break;
			case "CHAFF":
			case "FLARE":
				Programme(value);
				break;
		}
		m_sTyped = "";
	}

	//! Intervals are typed in hundredths of a second
	protected void Programme(int value)
	{
		if (m_Avionics.m_iCmds != ISA_FC_Avionics.CMDS_STBY)
			return;
		ISA_FC_Program program = m_Avionics.m_aPrograms[m_iEdit - 1];
		bool chaff = m_sPage == "CHAFF";
		float seconds = value * 0.01;
		int count = Math.ClampInt(value, 0, 99);
		if (chaff && m_iField == 0)
			program.m_iChaffBurst = count;
		else if (chaff && m_iField == 1)
			program.m_fChaffGap = Math.Clamp(seconds, 0.02, 10);
		else if (chaff && m_iField == 2)
			program.m_iChaffSalvos = count;
		else if (chaff)
			program.m_fChaffRest = Math.Clamp(seconds, 0.5, 150);
		else if (m_iField == 0)
			program.m_iFlareBurst = count;
		else if (m_iField == 1)
			program.m_fFlareGap = Math.Clamp(seconds, 0.02, 10);
		else if (m_iField == 2)
			program.m_iFlareSalvos = count;
		else
			program.m_fFlareRest = Math.Clamp(seconds, 0.5, 150);
	}

	//------------------------------------------------------------------------------------------------
	protected string Field(int index, string value)
	{
		if (index != m_iField)
			return value;
		if (m_sTyped != "")
			return "*" + m_sTyped + "_*";
		return "*" + value + "*";
	}

	//! text set to the right of a field this wide
	static string Pad(string text, int width)
	{
		string padded = text;
		while (padded.Length() < width)
			padded = " " + padded;
		return padded;
	}

	static string Clock(int seconds)
	{
		int hours = seconds / 3600;
		int minutes = (seconds / 60) % 60;
		int rest = seconds % 60;
		return hours.ToString(2) + ":" + minutes.ToString(2) + ":" + rest.ToString(2);
	}

	protected int TimeOfDay()
	{
		ChimeraWorld world = GetGame().GetWorld();
		if (world)
		{
			TimeAndWeatherManagerEntity manager = world.GetTimeAndWeatherManager();
			if (manager)
			{
				int h;
				int m;
				int s;
				manager.GetHoursMinutesSeconds(h, m, s);
				return h * 3600 + m * 60 + s;
			}
		}
		return GetGame().GetWorld().GetWorldTime() * 0.001;
	}

	//------------------------------------------------------------------------------------------------
	//! The five lines of the display
	void Lines(ISA_FC_State state, float sea, notnull array<string> lines)
	{
		lines.Clear();
		m_vHere = m_Avionics.Here(state.m_vPosition);
		int point = m_Avionics.m_iPoint;
		vector at = m_Avionics.Point();
		vector way = at - m_Avionics.Here(state.m_vPosition);
		way[1] = 0;
		float miles = way.Length() / MILE;
		float toward = 0;
		if (way.LengthSq() > 1)
			toward = ISA_FC_Math.Heading(way);
		int bearing = Math.Round(toward);
		bearing = bearing % 360;
		vector ground = state.m_vVelocity;
		ground[1] = 0;
		float knots = ground.Length() * KNOTS;
		int fuel = Math.Round(m_Avionics.m_fTotal);
		string clock = Clock(TimeOfDay());
		string tag = "  " + point.ToString();
		string distance = miles.ToString(-1, 1);
		ISA_FC_Program program;
		int east = at[0];
		int north = at[2];
		int feet = Math.Round(at[1] * FEET - sea * FEET);

		switch (m_sPage)
		{
			case "CNI":
				// the CNI page, 24 columns: UHF and the steerpoint, VHF and the time, the IFF modes and TACAN
				string tacanBand = "X";
				if (m_Avionics.m_bTacanY)
					tacanBand = "Y";
				lines.Insert(" UHF " + Pad(m_Avionics.m_iUhf.ToString(), 6) + "   STPT ^" + Pad(point.ToString(), 3));
				if (m_bWind)
					lines.Insert("               WIND ---");
				else
					lines.Insert("");
				lines.Insert(" VHF " + Pad(m_Avionics.m_iVhf.ToString(), 6) + "   " + clock);
				if (m_Avionics.m_fHack > 0)
					lines.Insert("              " + Clock(m_Avionics.m_fHack));
				else
					lines.Insert("");
				lines.Insert(" M1 34CS 7000    T" + Pad(m_Avionics.m_iTacan.ToString() + tacanBand, 4));
				break;
			case "LIST":
				lines.Insert("           LIST" + tag);
				lines.Insert(" 1DEST 2BNGO 3VIP RINTG");
				lines.Insert(" 4NAV  5MAN  6INS EDLNK");
				lines.Insert(" 7EWS  8MODE 9VRP 0MISC");
				break;
			case "ILS":
				string band = "X";
				if (m_Avionics.m_bTacanY)
					band = "Y";
				int whole = m_Avionics.m_iIls / 100;
				int part = m_Avionics.m_iIls % 100;
				lines.Insert("TCN  T/R    ILS  ON");
				lines.Insert("");
				lines.Insert("CHAN " + Field(0, m_Avionics.m_iTacan.ToString()) + band + "  FRQ "
					+ Field(1, whole.ToString() + "." + part.ToString(2)));
				lines.Insert("CRS  " + Field(2, m_Avionics.m_iCourse.ToString(3)));
				lines.Insert(string.Format("BRG %1   %2 NM", bearing.ToString(3), distance));
				break;
			case "INS":
				array<string> knobs = {"OFF", "STOR HDG", "NORM", "NAV", "CAL", "INFLT", "ATT"};
				// INS  time in minutes / accuracy code, and RDY: steady when usable, flashing at full accuracy
				int tenths = m_Avionics.m_fAlign / 6;
				string minutes = (tenths / 10).ToString(2) + "." + (tenths % 10).ToString();
				string ready = "";
				bool blink = Math.Mod(ISA_FC_Sensor.Now(), 0.8) < 0.45;
				if (m_Avionics.m_bInsReady && (!m_Avionics.m_bInsFull || blink))
					ready = "RDY";
				string code = m_Avionics.m_iInsStatus.ToString(2);
				if (m_Avionics.m_iInsKnob == 0)
				{
					minutes = "--.-";
					code = "--";
				}
				if (m_iSub == 1)
				{
					int compass = (int)Math.Round(ISA_FC_Math.Heading(state.m_vForward)) % 360;
					lines.Insert("    INS INFLT ALIGN" + tag);
					lines.Insert("");
					lines.Insert(" COMPASS HDG   *" + compass.ToString(3) + "*");
					lines.Insert("MODE " + knobs[m_Avionics.m_iInsKnob]);
					break;
				}
				int salt = Math.Round((state.m_vPosition[1] - sea) * FEET);
				int heading = (int)Math.Round(ISA_FC_Math.Heading(state.m_vForward)) % 360;
				lines.Insert("  INS   " + minutes + "/" + code + " " + ready + tag);
				lines.Insert(string.Format("  E    %1", (int)m_vHere[0]));
				lines.Insert(string.Format("  N    %1", (int)m_vHere[2]));
				lines.Insert(string.Format("  SALT  %1FT", salt));
				lines.Insert(string.Format("THDG %1     G/S %2", heading.ToString(3), Math.Round(knots)));
				break;
			case "ALOW":
				lines.Insert("      ALOW" + tag);
				lines.Insert("");
				lines.Insert("CARA ALOW " + Field(0, m_Avionics.m_iCaraLow.ToString()) + " FT");
				lines.Insert("MSL FLOOR " + Field(1, m_Avionics.m_iFloor.ToString()) + " FT");
				break;
			case "STPT":
				lines.Insert("      STPT " + Field(0, point.ToString()) + "  MAN");
				lines.Insert("GRID " + Field(1, east.ToString(5) + north.ToString(5)));
				lines.Insert("ELEV " + Field(2, feet.ToString()) + " FT");
				lines.Insert(string.Format("BRG %1   %2 NM", bearing.ToString(3), distance));
				break;
			case "CRUS":
				int eta = 0;
				if (knots > 50)
					eta = miles / knots * 3600;
				int flow = Math.Round(m_Avionics.m_fFlow);
				if (m_iCruise == 0)
				{
					lines.Insert("      CRUS TOS" + tag);
					lines.Insert("SYSTEM " + clock);
					lines.Insert("ETA    " + Clock(TimeOfDay() + eta));
					int speed = Math.Round(knots);
					lines.Insert(string.Format("GS     %1 KT", speed));
				}
				else
				{
					int home = point;
					if (m_iCruise == 2)
					{
						home = 1;
						way = m_Avionics.m_aPoints[1] - m_Avionics.Here(state.m_vPosition);
						way[1] = 0;
						miles = way.Length() / MILE;
					}
					string title = "      CRUS RNG";
					if (m_iCruise == 2)
						title = "      CRUS HOME";
					int left = fuel;
					if (knots > 50)
						left = Math.Max(0, fuel - flow * miles / knots);
					lines.Insert(string.Format("%1  %2", title, home));
					lines.Insert(string.Format("FUEL  %1 LB", fuel));
					lines.Insert(string.Format("AT PT %1 LB", left));
					lines.Insert(string.Format("FF    %1 LB/H", flow));
				}
				break;
			case "TIME":
				lines.Insert("      TIME" + tag);
				lines.Insert("");
				lines.Insert("SYSTEM " + clock);
				lines.Insert("HACK   " + Clock(m_Avionics.m_fHack));
				break;
			case "MARK":
				int next = m_Avionics.m_iNextMark;
				int hereEast = state.m_vPosition[0];
				int hereNorth = state.m_vPosition[2];
				lines.Insert(string.Format("      MARK OFLY  %1", next));
				lines.Insert(string.Format("E    %1", hereEast));
				lines.Insert(string.Format("N    %1", hereNorth));
				break;
			case "FIX":
				lines.Insert("      FIX" + tag);
				lines.Insert("OFLY");
				break;
			case "ACAL":
				int msl = Math.Round((state.m_vPosition[1] - sea) * FEET);
				lines.Insert("      ACAL" + tag);
				lines.Insert(string.Format("ALT  %1 FT", msl));
				break;
			case "BNGO":
				lines.Insert("      BINGO" + tag);
				lines.Insert("");
				lines.Insert("SET   " + Field(0, m_Avionics.m_iBingo.ToString()) + " LB");
				lines.Insert(string.Format("TOTAL %1 LB", fuel));
				break;
			case "CMDS":
				lines.Insert("      CMDS BINGO");
				lines.Insert("CH " + Field(0, m_Avionics.m_iBingoChaff.ToString()));
				lines.Insert("FL " + Field(1, m_Avionics.m_iBingoFlare.ToString()));
				lines.Insert("FDBK ON  REQCTR ON");
				break;
			case "CHAFF":
			case "FLARE":
				program = m_Avionics.m_aPrograms[m_iEdit - 1];
				int burst = program.m_iChaffBurst;
				int salvos = program.m_iChaffSalvos;
				float gap = program.m_fChaffGap;
				float rest = program.m_fChaffRest;
				if (m_sPage == "FLARE")
				{
					burst = program.m_iFlareBurst;
					salvos = program.m_iFlareSalvos;
					gap = program.m_fFlareGap;
					rest = program.m_fFlareRest;
				}
				lines.Insert(string.Format("   CMDS %1  PGM %2", m_sPage, m_iEdit));
				lines.Insert("BQ " + Field(0, burst.ToString()));
				lines.Insert("BI " + Field(1, gap.ToString(-1, 2)));
				lines.Insert("SQ " + Field(2, salvos.ToString()));
				lines.Insert("SI " + Field(3, rest.ToString(-1, 2)));
				break;
			case "MISC":
				lines.Insert("           MISC" + tag);
				lines.Insert(" 1CORR 2MAGV 3OFP RHMCS");
				lines.Insert(" 4INSM 5LASR 6GPS");
				lines.Insert(" 7DRNG 8BULL 9WPT 0HARM");
				break;
			default:
				MorePages(state, lines, tag, east, north, feet, bearing, distance, clock, knots);
				break;
			case "LASR":
				string ag = "CMBT";
				if (ISA_FC_Laser.s_bTrainAg)
					ag = "TRNG";
				string aa = "CMBT";
				if (ISA_FC_Laser.s_bTrainAa)
					aa = "TRNG";
				lines.Insert("      LASER" + tag);
				lines.Insert("TGP CODE " + Field(0, ISA_FC_Laser.s_iTgpCode.ToString()));
				lines.Insert("LST CODE " + Field(1, ISA_FC_Laser.s_iLstCode.ToString()));
				lines.Insert("A-G:" + Field(2, ag) + " A-A:" + Field(3, aa));
				lines.Insert("LASER ST TIME " + Field(4, ISA_FC_Laser.s_iLaserTime.ToString()) + " SEC");
				break;
			case "MODE":
				lines.Insert("      MODE");
				lines.Insert("");
				lines.Insert("    NAV");
				break;
			case "COM1":
				lines.Insert("      UHF");
				lines.Insert("");
				lines.Insert("PRE " + Field(0, m_Avionics.m_iUhf.ToString()));
				break;
			case "COM2":
				lines.Insert("      VHF");
				lines.Insert("");
				lines.Insert("PRE " + Field(0, m_Avionics.m_iVhf.ToString()));
				break;
			case "IFF":
				lines.Insert("      IFF ON");
				lines.Insert("M1  73   M2  5100");
				lines.Insert("M3  6400");
				lines.Insert("M4  A    MC  ON");
				break;
		}
		while (lines.Count() < 5)
			lines.Insert("");
	}

	//------------------------------------------------------------------------------------------------
	//! The pages of LIST and MISC that only show, laid out after the FlightGear F-16's DED (GPL-2.0)
	protected void MorePages(ISA_FC_State state, notnull array<string> lines, string tag, int east, int north, int feet,
		int bearing, string distance, string clock, float knots)
	{
		int track = 0;
		vector ground = state.m_vVelocity;
		ground[1] = 0;
		if (ground.LengthSq() > 1)
			track = (int)Math.Round(ISA_FC_Math.Heading(ground)) % 360;
		switch (m_sPage)
		{
			case "DEST":
				lines.Insert("         DEST  DIR" + tag);
				lines.Insert(string.Format("      E    %1", east));
				lines.Insert(string.Format("      N    %1", north));
				lines.Insert(string.Format("     ELEV  %1FT", feet));
				lines.Insert("      TOS  --:--:--");
				break;
			case "VIP":
			case "VRP":
				// between the steerpoint and the fire control's designated target: VIP from the steerpoint to the
				// target, VRP from the target to the steerpoint
				array<string> heads = {"VIP-TO-TGT", "VIP-TO-PUP", "TGT-TO-VRP", "TGT-TO-PUP"};
				int at = m_iSub;
				string name = "VIP";
				if (m_sPage == "VRP")
				{
					at += 2;
					name = "TGT";
				}
				lines.Insert("      *" + heads[at] + "*");
				lines.Insert("      " + name + tag);
				if (!m_Avionics.m_bDesignated)
				{
					lines.Insert("     TBRG    ---");
					lines.Insert("      RNG    --- NM");
					lines.Insert("     ELEV    ---FT");
					break;
				}
				vector from = m_Avionics.Point();
				vector to = m_Avionics.m_vDesignated;
				if (m_sPage == "VRP")
				{
					from = m_Avionics.m_vDesignated;
					to = m_Avionics.Point();
				}
				vector leg = to - from;
				leg[1] = 0;
				int legBearing = 0;
				if (leg.LengthSq() > 1)
					legBearing = (int)Math.Round(ISA_FC_Math.Heading(leg)) % 360;
				int targetFeet = Math.Round(m_Avionics.m_vDesignated[1] * FEET);
				lines.Insert(string.Format("     TBRG    %1", legBearing.ToString(3)));
				lines.Insert("      RNG    " + (leg.Length() / MILE).ToString(-1, 1) + " NM");
				lines.Insert(string.Format("     ELEV    %1FT", targetFeet));
				break;
			case "NAV":
				if (m_iSub == 0)
				{
					string accuracy = "LOW";
					if (m_Avionics.m_bInsFull)
						accuracy = "HIGH";
					else if (m_Avionics.m_bNav)
						accuracy = "MED";
					lines.Insert("     NAV STATUS" + tag);
					lines.Insert(" SYS ACCUR    " + accuracy);
					lines.Insert(" GPS ACCUR    HIGH");
					lines.Insert(" MSN DUR      30 DAYS");
					lines.Insert(" KEY VALID");
				}
				else
				{
					lines.Insert("    NAV COMMANDS" + tag);
					lines.Insert("");
					lines.Insert("FILTER MODES  AUTO");
					lines.Insert("     RESET   GPS");
					lines.Insert("   ZEROIZE   GPS");
				}
				break;
			case "MAN":
				lines.Insert("      MAN" + tag);
				lines.Insert("WSPAN   35FT");
				lines.Insert("      MBAL");
				lines.Insert("RNG   0FT");
				lines.Insert("TOF   0.0SEC");
				break;
			case "EWS":
				string mode = "OFF ";
				if (m_Avionics.m_iCmds == ISA_FC_Avionics.CMDS_MAN)
					mode = "MAN ";
				else if (m_Avionics.m_iCmds == ISA_FC_Avionics.CMDS_SEMI)
					mode = "SEMI";
				else if (m_Avionics.m_iCmds == ISA_FC_Avionics.CMDS_AUTO)
					mode = "AUTO";
				lines.Insert("       EWS CONTROLS" + tag);
				lines.Insert(string.Format(" CH %1     REQJAM   OFF", m_Avionics.m_iChaffCount.ToString(3)));
				lines.Insert(string.Format(" FL %1     FDBK      ON", m_Avionics.m_iFlareCount.ToString(3)));
				lines.Insert(" MODE " + mode + "  REQCTR    ON");
				lines.Insert("            BINGO     ON");
				break;
			case "INTG":
				// the answer of the radar's held target, from the sides of the factions
				array<string> answers = {"UNKNOWN", "FRIEND", "HOSTILE"};
				lines.Insert("      INTG" + tag);
				lines.Insert(" M1  73   M2  5100");
				lines.Insert(" M3  6400 M4  A");
				if (m_Avionics.m_iIff < 0)
					lines.Insert(" TGT  NO TGT");
				else
					lines.Insert(" TGT  " + answers[m_Avionics.m_iIff]);
				break;
			case "DLNK":
				// the friendly aircraft the server shares (ISA_FC_Contacts): number, bearing, range, height
				array<ISA_FC_Target> friends = {};
				foreach (ISA_FC_Target contact : ISA_FC_Contacts.s_aTargets)
				{
					if ((contact.m_iFlags & ISA_FC_Target.FRIEND) != 0 && (contact.m_iFlags & ISA_FC_Target.AIR) != 0)
						friends.Insert(contact);
				}
				if (friends.IsEmpty())
				{
					lines.Insert("        DLNK" + tag);
					lines.Insert("  NO DLINK DATA");
					break;
				}
				lines.Insert(string.Format("    DLNK  %1 FRIENDS", friends.Count()) + tag);
				for (int n = 0; n < 4 && n < friends.Count(); n++)
				{
					vector toFriend = friends[n].m_vPosition - state.m_vPosition;
					int friendFeet = Math.Round(friends[n].m_vPosition[1] * FEET / 1000);
					toFriend[1] = 0;
					int friendBearing = 0;
					if (toFriend.LengthSq() > 1)
						friendBearing = (int)Math.Round(ISA_FC_Math.Heading(toFriend)) % 360;
					int number = n + 1;
					lines.Insert(string.Format("#%1 %2 %3NM %4K", number.ToString(2), friendBearing.ToString(3),
						Math.Round(toFriend.Length() / MILE), friendFeet));
				}
				break;
			case "CORR":
				lines.Insert("          CORR" + tag);
				break;
			case "MAGV":
				lines.Insert("       MAGV  AUTO" + tag);
				lines.Insert("");
				lines.Insert("         E 0.0");
				break;
			case "OFP":
				if (m_iSub == 0)
				{
					lines.Insert("         OFP1" + tag);
					lines.Insert("  UFC  P07A   FCR  7010");
					lines.Insert("  MFD  P07A   FCC  P07B");
					lines.Insert("  SMS  P07A   DTE  P010");
					lines.Insert("  FDR  P30A   HUD  002E");
				}
				else if (m_iSub == 1)
				{
					lines.Insert("         OFP2" + tag);
					lines.Insert("  GPS  P07B   IFF  P03A");
					lines.Insert("  HK3  P07A   TGP  P07A");
					lines.Insert("  HK7  P07A  BLKR  P07B");
					lines.Insert(" FLCS  7072   NVP  P07A");
				}
				else if (m_iSub == 2)
				{
					lines.Insert("         OFP3" + tag);
					lines.Insert("  RWR  P07A  IECM  P07A");
					lines.Insert("  EID  P07B   MDF  M074");
					lines.Insert(" CMDS  P040  DLNK  P07B");
				}
				else
				{
					lines.Insert("        DTC MISC");
					lines.Insert("");
					lines.Insert("  A/C TAIL  *ISA*");
					lines.Insert("  WPN DATA");
					lines.Insert("  RDR DATA");
				}
				break;
			case "INSM":
				lines.Insert("          INSM");
				lines.Insert("");
				lines.Insert("        *      *");
				break;
			case "GPS":
				if (m_iSub == 0)
				{
					lines.Insert(" GPS INIT1   DSPL/ENTR");
					lines.Insert("      TIME   " + clock);
					lines.Insert("  MM/DD/YY   --/--/--");
					lines.Insert(string.Format("       G/S   %1KTS", Math.Round(knots)));
					lines.Insert("      MTRK   " + track.ToString(3));
				}
				else
				{
					lines.Insert(" GPS INIT2   DSPL/ENTR");
					lines.Insert("");
					lines.Insert(string.Format("       E     %1", (int)m_vHere[0]));
					lines.Insert(string.Format("       N     %1", (int)m_vHere[2]));
					lines.Insert(string.Format("       ALT   %1FT", Math.Round((state.m_vPosition[1]) * FEET)));
				}
				break;
			case "DRNG":
				lines.Insert("          DRNG" + tag);
				lines.Insert("");
				lines.Insert("    X      FT     LNG");
				lines.Insert("    Y      FT     LFT");
				break;
			case "BULL":
				lines.Insert("       BULLSEYE");
				lines.Insert("       BULL 1");
				break;
			case "WPT":
				lines.Insert("           WPT");
				break;
			case "HMCS":
				if (m_iSub == 0)
				{
					lines.Insert("      HMCS DISPLAY" + tag);
					lines.Insert("  HUD BLNK");
					lines.Insert("  CKPT BLNK");
					lines.Insert("  DECLUTTER  LVL1");
				}
				else
				{
					lines.Insert("       HMCS ALIGN" + tag);
					lines.Insert("  COURSE    UPLKRST");
					lines.Insert("  AZ/EL");
					lines.Insert("  ROLL");
					lines.Insert("  UPLK");
				}
				break;
			case "HARM":
				// the threats the receiver knows stand in for the table
				array<string> table = {};
				foreach (ISA_FC_Threat threat : ISA_FC_Threats.s_aThreats)
				{
					if (table.Count() < 5 && !table.Contains(threat.m_sSymbol))
						table.Insert(threat.m_sSymbol);
				}
				while (table.Count() < 5)
					table.Insert("");
				lines.Insert(" HARM TBL1      T1 " + table[0]);
				lines.Insert("                T2 " + table[1]);
				lines.Insert("                T3 " + table[2]);
				lines.Insert("                T4 " + table[3]);
				lines.Insert(" SEQ=MN1        T5 " + table[4]);
				break;
			case "FACK":
				lines.Insert("       F-ACK" + tag);
				lines.Insert("");
				for (int f = 0; f < 3 && f < m_Avionics.m_aListed.Count(); f++)
				{
					lines.Insert(" " + m_Avionics.m_aListed[f]);
				}
				break;
		}
	}
}

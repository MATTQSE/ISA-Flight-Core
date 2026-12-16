//! Local editing buffer. The pilot binds the aircraft's navigation data. The other seat has its own copy.
class ISA_FC_FlightKeypad
{
	ref ISA_FC_Avionics m_Nav;
	vector m_vPosition;
	int m_iField;
	string m_sEntry;
	bool m_bShift;
	bool m_bError;
	bool m_bSummary;
	bool m_bArrival;
	int m_iSpeed = 1;
	bool m_bEnabled = true;
	bool m_bMain;
	int m_iBrightness = 9;

	void ISA_FC_FlightKeypad()
	{
		m_Nav = new ISA_FC_Avionics(vector.Zero, 1500);
	}

	bool Active()
	{
		return m_bEnabled && m_bMain;
	}

	void Select(int field)
	{
		m_iField = field;
		m_sEntry = "";
		m_bError = false;
	}

	void Power(bool main)
	{
		m_bMain = main;
		if (!Active())
		{
			Select(0);
			m_bSummary = false;
			m_bShift = false;
		}
	}

	string Value(int field, int elapsed)
	{
		int minutes = elapsed / 60;
		int seconds = elapsed % 60;
		int inches = m_Nav.m_iBaro / 100;
		int fraction = m_Nav.m_iBaro % 100;
		int frequency = m_Nav.m_iIls / 100;
		int channel = m_Nav.m_iIls % 100;
		switch (field)
		{
			case 0: return m_Nav.m_iHeadingBug.ToString(3);
			case 1: return m_Nav.m_iCourse.ToString(3);
			case 2: return inches.ToString() + "." + fraction.ToString(2);
			case 3: return m_Nav.m_iBingo.ToString();
			case 4: return m_Nav.m_iPoint.ToString(2);
			case 5: return m_Nav.m_iUhf.ToString(2);
			case 6: return m_Nav.m_iVhf.ToString(2);
			case 7: return frequency.ToString() + "." + channel.ToString(2);
			case 8: return minutes.ToString(2) + ":" + seconds.ToString(2);
		}
		if (m_bError) return "ERR";
		if (!m_sEntry.IsEmpty()) return m_sEntry;
		if (m_bShift) return "SHF";
		return "ENTER";
	}

	//! Convert decimal input using digits only. No binary float rounding at a hundredth.
	protected int Number()
	{
		if (m_sEntry.IsEmpty() || m_sEntry == ".")
			return -1;
		int point = m_sEntry.IndexOf(".");
		bool fixedPoint = m_iField == 2 || m_iField == 7;
		if (point < 0)
		{
			int number = m_sEntry.ToInt();
			if ((m_iField == 2 && number < 100) || (m_iField == 7 && number < 200))
				return number * 100;
			return number;
		}
		if (!fixedPoint || point == 0 || m_sEntry.Length() - point > 3)
			return -1;
		string whole = m_sEntry.Substring(0, point);
		string tail = m_sEntry.Substring(point + 1, m_sEntry.Length() - point - 1) + "00";
		return whole.ToInt() * 100 + tail.Substring(0, 2).ToInt();
	}

	void Commit()
	{
		int n = Number();
		m_bError = true;
		if (n < 0)
			return;
		switch (m_iField)
		{
			case 0:
				if (n > 360) return;
				m_Nav.m_iHeadingBug = n % 360;
				break;
			case 1:
				if (n > 360) return;
				m_Nav.m_iCourse = n % 360;
				break;
			case 2:
				if (n < 2500 || n > 3200) return;
				m_Nav.m_iBaro = n;
				break;
			case 3:
				if (n > 20000) return;
				m_Nav.m_iBingo = n;
				break;
			case 4:
				if (n < 1 || n >= m_Nav.m_aPoints.Count() || m_Nav.m_aPoints[n] == vector.Zero) return;
				m_Nav.m_iPoint = n;
				break;
			case 5:
			case 6:
				if (n < 1 || n > 20) return;
				if (m_iField == 5) m_Nav.m_iUhf = n;
				else m_Nav.m_iVhf = n;
				break;
			case 7:
				if (n < 10800 || n > 11195 || n % 5 != 0) return;
				m_Nav.m_iIls = n;
				break;
			default: return;
		}
		Select(m_iField);
	}

	void Press(string key)
	{
		if (!Active() || key.IsEmpty())
			return;
		if (key.Length() == 2 && key.IndexOf("S") == 0)
		{
			int row = key.Substring(1, 1).ToInt();
			if (m_bSummary)
			{
				if (row == 1) m_bArrival = !m_bArrival;
				if (row == 2 || row == 3)
				{
					int source = 4 - row;
					if (m_iSpeed == source) m_iSpeed = 0;
					else m_iSpeed = source;
				}
				if (row == 5 && !m_sEntry.IsEmpty())
				{
					m_iField = 4;
					Commit();
				}
				return;
			}
			if (row == 9) Commit();
			else if (row < 8) Select(row);
			return;
		}
		m_bError = false;
		if (key == "COM1" || key == "COM2" || key == "MARK" || key == "IP")
			m_bSummary = false;
		switch (key)
		{
			case "COM1": Select(5); break;
			case "COM2": Select(6); break;
			case "MARK":
				m_Nav.Mark(m_vPosition);
				Select(4);
				break;
			case "IP":
				if (m_Nav.m_iHsi == 0) m_Nav.m_iHsi = 1;
				else m_Nav.m_iHsi = 0;
				Select(7);
				break;
			case "SHF": m_bShift = !m_bShift; break;
			case "CLR":
				if (m_bShift || m_sEntry.Length() < 2) m_sEntry = "";
				else m_sEntry = m_sEntry.Substring(0, m_sEntry.Length() - 1);
				break;
			case "MENU":
				if (m_bSummary) m_bSummary = false;
				else Select((m_iField + 1) % 8);
				break;
			case "DATA":
				if (m_sEntry.IsEmpty()) m_bSummary = !m_bSummary;
				else Commit();
				break;
			case "DOT":
				if (m_sEntry.IndexOf(".") == -1 && m_sEntry.Length() < 6) m_sEntry += ".";
				break;
			default:
				if (key.Length() == 1 && "0123456789".IndexOf(key) >= 0 && m_sEntry.Length() < 6)
					m_sEntry += key;
		}
	}
}

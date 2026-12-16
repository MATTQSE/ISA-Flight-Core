//! Monospaced line lettering in physical canvas pixels. Coordinates are pairs on a 6 x 9 grid,
//! with a 9-unit advance. Decode once, then reuse the drawing commands for each frame.
class ISA_FC_DisplayText
{
	protected static ref map<string, ref array<ref array<float>>> s_Glyphs;
	protected ref array<ref LineDrawCommand> m_aPens = {};
	protected int m_iUsed;

	protected static void Define(string letter, string paths)
	{
		array<ref array<float>> glyph = {};
		array<string> strokes = {};
		paths.Split(" ", strokes, false);
		foreach (string path : strokes)
		{
			array<float> points = {};
			for (int i = 0; i < path.Length(); i++)
				points.Insert(path.Get(i).ToInt());
			string curves = "0235689BCDGJOPQRSU@?()";
			if (points.Count() > 4 && curves.Contains(letter))
				RoundCorners(points);
			glyph.Insert(points);
		}
		s_Glyphs.Set(letter, glyph);
	}

	//! Cut each curved corner once at load time. The endpoints of open strokes stay fixed.
	protected static void RoundCorners(array<float> points)
	{
		int end = points.Count() - 2;
		bool closed = points[0] == points[end] && points[1] == points[end + 1];
		array<float> path = {};
		for (int i = 0; i <= end; i += 2)
		{
			if (!closed && (i == 0 || i == end))
			{
				path.Insert(points[i]);
				path.Insert(points[i + 1]);
				continue;
			}
			int prev = (i + end - 2) % end;
			int next = i + 2;
			path.Insert(0.8 * points[i] + 0.2 * points[prev]);
			path.Insert(0.8 * points[i + 1] + 0.2 * points[prev + 1]);
			if (i == end)
				break;
			path.Insert(0.8 * points[i] + 0.2 * points[next]);
			path.Insert(0.8 * points[i + 1] + 0.2 * points[next + 1]);
		}
		points.Copy(path);
	}

	void ISA_FC_DisplayText()
	{
		if (s_Glyphs)
			return;
		s_Glyphs = new map<string, ref array<ref array<float>>>();
		Define("0", "20405162675849291807021120");
		Define("1", "123039 1959");
		Define("2", "021120405162635425070969");
		Define("3", "021120405162635434 445465675849291807");
		Define("4", "59500565");
		Define("5", "600004445566675849291807");
		Define("6", "402011020718294958676655452505");
		Define("7", "006029");
		Define("8", "244454636251402011020314240506071829495867665544");
		Define("9", "2958676251402011020314244463");
		Define("A", "0902112040516269 0565");
		Define("B", "090040516263544404 44556667584909");
		Define("C", "625140201102071829495867");
		Define("D", "090030516267583909");
		Define("E", "60000969 0454");
		Define("F", "600009 0454");
		Define("G", "6251402011020718294958676535");
		Define("H", "0009 6069 0464");
		Define("I", "1050 3039 1959");
		Define("J", "60675849291807");
		Define("K", "0009 6006 2469");
		Define("L", "000969");
		Define("M", "0900356069");
		Define("N", "09006960");
		Define("O", "20405162675849291807021120");
		Define("P", "090040516263544404");
		Define("Q", "20405162675849291807021120 3669");
		Define("R", "090040516263544404 3469");
		Define("S", "625140201102031424455566675849291807");
		Define("T", "0060 3039");
		Define("U", "0007182949586760");
		Define("V", "003960");
		Define("W", "0019345960");
		Define("X", "0069 0960");
		Define("Y", "003460 3439");
		Define("Z", "00600969");
		Define(".", "3839");
		Define(",", "3729");
		Define(":", "3233 3637");
		Define("-", "0464");
		Define("+", "0464 3137");
		Define("/", "0960");
		Define("*", "1257 5217 3138");
		Define("_", "0969");
		Define("<", "610468");
		Define(">", "016408");
		Define("^", "033063");
		Define("=", "0363 0666");
		Define("(", "502112172859");
		Define(")", "104152574819");
		Define("[", "50202959");
		Define("]", "10404919");
		Define("%", "0960 0020220200 4767694947");
		Define("#", "2029 4049 0363 0666");
		Define("!", "3036 3839");
		Define("?", "02112040516263543536 3839");
		Define("'", "3032");
		Define("|", "3039");
		Define("\"", "2022 4042");
		Define("@", "203041423323121120"); // degree sign
	}

	static float Width(int count, float size)
	{
		return (count * 9 - 3) * size * 0.7 / 9;
	}

	void Begin()
	{
		m_iUsed = 0;
	}

	bool Draw(array<ref CanvasWidgetCommand> commands, float x, float y, string text, float align, float size,
		int colour, float outline = 0, int backing = 0)
	{
		text.ToUpper();
		text.Replace("°", "@");
		int count = text.Length();
		for (int n = 0; n < count; n++)
		{
			string ch = text.Get(n);
			if (ch != " " && !s_Glyphs.Contains(ch))
				return false; // use a normal text widget for the entire unsupported string
		}

		float unit = size * 0.7 / 9;
		float left = x - Width(count, size) * align;
		float top = y - size * 0.35;
		float width = Math.Max(Math.Min(1.25, size * 0.115), size * 0.082);
		for (int i = 0; i < count; i++)
		{
			if (text.Get(i) == " ")
				continue;
			float start = left + i * 9 * unit;
			foreach (array<float> stroke : s_Glyphs.Get(text.Get(i)))
			{
				if (m_iUsed == m_aPens.Count())
				{
					LineDrawCommand pen = new LineDrawCommand();
					pen.m_Vertices = {};
					m_aPens.Insert(pen);
				}
				LineDrawCommand line = m_aPens[m_iUsed];
				m_iUsed++;
				line.m_iColor = colour;
				line.m_fWidth = width;
				line.m_fOutlineWidth = outline;
				line.m_iOutlineColor = backing;
				line.m_Vertices.Clear();
				for (int j = 0; j < stroke.Count(); j += 2)
				{
					line.m_Vertices.Insert(start + stroke[j] * unit);
					line.m_Vertices.Insert(top + stroke[j + 1] * unit);
				}
				commands.Insert(line);
			}
		}
		return true;
	}
}
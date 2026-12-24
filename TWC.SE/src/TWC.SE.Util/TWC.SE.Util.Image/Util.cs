using System;
using System.Collections.Generic;
using System.Text;

namespace TWC.SE.Util.Image;

public class Util
{
	public struct RGB_Color
	{
		public byte R;

		public byte G;

		public byte B;
	}

	private static char[] colorDelim = new char[4] { ':', '|', '$', ';' };

	public static int ParseColorList(string colorString, out List<RGB_Color> colorList)
	{
		colorList = new List<RGB_Color>();
		string[] array = colorString.Split(colorDelim);
		string[] array2 = array;
		foreach (string text in array2)
		{
			string text2 = text;
			while (text2.Length > 0)
			{
				if (!text2.Contains(","))
				{
					return 1;
				}
				if (text2.IndexOf(',') == text2.LastIndexOf(','))
				{
					return 1;
				}
				int num = text2.IndexOf(',');
				int num2 = text2.LastIndexOf(',');
				RGB_Color item = new RGB_Color
				{
					R = Convert.ToByte(text2.Substring(0, text2.IndexOf(','))),
					G = Convert.ToByte(text2.Substring(num + 1, text2.Length - num2 - 1)),
					B = Convert.ToByte(text2.Substring(num2 + 1))
				};
				colorList.Add(item);
				text2 = text2.Substring(text2.Length);
			}
		}
		return 0;
	}

	public static int GetFirstIndex(string str, string regex)
	{
		char[] array = regex.ToCharArray();
		char[] array2 = str.ToCharArray();
		StringBuilder stringBuilder = new StringBuilder();
		for (int i = 0; i < array2.Length; i++)
		{
			for (int j = 0; j < array.Length; j++)
			{
				if (array2[i] != array[j])
				{
					stringBuilder.Append(array2[i]);
					continue;
				}
				return i;
			}
		}
		return array2.Length;
	}
}

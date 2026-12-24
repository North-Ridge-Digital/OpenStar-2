using TWC.Tsii;

namespace TWC.I2.Common
{
	public static class VtcHelper
	{
		public static string VtcToString(VideoTimeCode vtc)
		{
			return $"{vtc.hour:00}:{vtc.minute:00}:{vtc.second:00}.{vtc.frame:00}";
		}
	}
}

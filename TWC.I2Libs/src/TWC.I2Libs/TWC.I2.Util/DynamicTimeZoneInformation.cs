using System.Runtime.InteropServices;

namespace TWC.I2.Util
{
	[StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
	public struct DynamicTimeZoneInformation
	{
		public int bias;

		[MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)]
		public string standardName;

		public SYSTEMTIME standardDate;

		public int standardBias;

		[MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)]
		public string daylightName;

		public SYSTEMTIME daylightDate;

		public int daylightBias;

		[MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)]
		public string timeZoneKeyName;

		public bool dynamicDaylightTimeDisabled;
	}
}

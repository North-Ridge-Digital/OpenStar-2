using System.Runtime.InteropServices;

namespace TWC.I2.Util
{
	[StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
	public struct REG_TZI_FORMAT
	{
		public int bias;

		public int standardBias;

		public int daylightBias;

		public SYSTEMTIME standardDate;

		public SYSTEMTIME daylightDate;
	}
}

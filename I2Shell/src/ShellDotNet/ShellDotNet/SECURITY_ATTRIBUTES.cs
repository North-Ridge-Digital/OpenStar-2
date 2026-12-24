using System.Runtime.InteropServices;

namespace ShellDotNet
{
	[StructLayout(LayoutKind.Sequential)]
	public class SECURITY_ATTRIBUTES
	{
		public int nLength;

		public unsafe byte* lpSecurityDescriptor;

		public int bInheritHandle;
	}
}

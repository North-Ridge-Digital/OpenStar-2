using System.Windows.Forms;
using System;

namespace I2AutoShell
{
	internal static class Program
	{
		[STAThread]
		private static void Main()
		{
			Application.EnableVisualStyles();
			Application.SetCompatibleTextRenderingDefault(defaultValue: false);
			Application.Run(new I2AutoShellForm());
		}
	}
}

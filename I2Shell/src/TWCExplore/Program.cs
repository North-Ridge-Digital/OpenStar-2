using System.Windows.Forms;
using System;

namespace IExplore
{
	internal static class Program
	{
		[STAThread]
		private static void Main(string[] args)
		{
			Application.EnableVisualStyles();
			Application.SetCompatibleTextRenderingDefault(defaultValue: false);
			Application.Run(new IExplore(args));
		}
	}
}

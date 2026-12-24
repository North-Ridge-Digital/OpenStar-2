using System.Windows.Forms;
using System;
using IExplore;

namespace ShellDotNet
{
	internal class Program
	{
		[STAThread]
		private static void Main(string[] args)
		{
			Application.EnableVisualStyles();
			Application.SetCompatibleTextRenderingDefault(defaultValue: false);
			if (args == null || args.Length == 0)
			{
				Application.Run(new Form1());
			}
			else
			{
				Application.Run(new global::IExplore.IExplore(args));
			}
		}
	}
}

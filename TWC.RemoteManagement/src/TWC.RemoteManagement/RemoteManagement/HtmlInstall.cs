using System.Collections;
using System.ComponentModel;
using System.Configuration.Install;
using System.IO;
using TWC.SE.Util;

namespace InstallUtils
{
	[RunInstaller(true)]
	public class HtmlInstall : Installer
	{
		public override void Install(IDictionary state)
		{
			base.Install(state);
			string targetDir = base.Context.Parameters["TARGETDIR"];
			if (targetDir == null)
			{
				throw new InstallException("TARGETDIR not specified");
			}
			string unzipPath = Path.Combine(targetDir, "Html");
			string zipFile = Path.Combine(unzipPath, "html.zip");
			SETools.Unzip(unzipPath, zipFile);
		}
	}
}

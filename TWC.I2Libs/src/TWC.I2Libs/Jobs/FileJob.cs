using System.IO;
using TWC.I2.JobFactory;
using TWC.Util.Logging;

namespace TWC.I2.Jobs
{
	public abstract class FileJob : Job
	{
		private bool disposeFile;

		[JobFactoryParameter("Path of the file to process.")]
		public string File { get; set; }

		public FileJob()
			: this(disposeFile: true)
		{
		}

		public FileJob(bool disposeFile)
		{
			this.disposeFile = disposeFile;
		}

		protected void DeleteFile()
		{
			string fname = File;
			File = null;
			if (!string.IsNullOrEmpty(fname))
			{
				if (disposeFile)
				{
					Log.Debug("disposing of file '{0}'", fname);
					System.IO.File.Delete(fname);
				}
				else
				{
					Log.Debug("NOT disposing of file '{0}'", fname);
				}
			}
		}

		protected override void DisposeManaged()
		{
			DeleteFile();
			base.DisposeManaged();
		}
	}
}

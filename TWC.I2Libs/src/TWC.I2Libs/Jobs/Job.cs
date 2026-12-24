using System.IO;
using System.Text;
using System.Xml;
using TWC.Util.JobProcessor.Jobs;
using TWC.Util.JobProcessor;

namespace TWC.I2.Jobs
{
	public abstract class Job : PropertyParamsJob
	{
		private string workReq;

		private string outFile;

		public string _OutFile
		{
			get
			{
				return outFile;
			}
			set
			{
				outFile = value;
			}
		}

		public string WorkRequest => workReq;

		public override void Init(JobContext context)
		{
			base.Init(context);
			workReq = context.WorkRequest;
			SetAttribute("WorkRequest", workReq);
		}

		protected void SetResult(bool success)
		{
			if (outFile == null)
			{
				return;
			}
			using StreamWriter file = new StreamWriter(outFile, append: false, Encoding.ASCII);
			file.WriteLine(success.ToString());
		}

		protected void SetResult(XmlDocument doc)
		{
			if (outFile == null)
			{
				return;
			}
			using XmlTextWriter w = new XmlTextWriter(outFile, Encoding.UTF8);
			w.Formatting = Formatting.Indented;
			doc.WriteTo(w);
		}
	}
}

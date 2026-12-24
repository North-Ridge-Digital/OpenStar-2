using TWC.Util;

namespace TWC.I2.RenderController.Viz
{
	public class VizTimedCommand
	{

		public VizTimedCommand(DateTimeFrames time, string cmd)
		{
			id = null;
			executeTime = time;
			this.cmd = cmd;
		}

		public VizTimedCommand(string id, DateTimeFrames time, string cmd)
		{
			this.id = id;
			executeTime = time;
			this.cmd = cmd;
		}
		private string id;

		private readonly DateTimeFrames executeTime;

		private readonly string cmd;

		public string Id
		{
			get
			{
				return id;
			}
			set
			{
				id = value;
			}
		}

		public DateTimeFrames ExecuteTime => executeTime;

		public string Cmd => cmd;

		public override string ToString()
		{
			return id + " " + executeTime.ToString() + " : " + cmd;
		}
	}
}


namespace TWC.I2.RenderController.Viz
{
	internal class VizI2AutoLayout
	{

		public VizI2AutoLayout(string path, int layoutFrame)
		{
			this.path = path;
			this.layoutFrame = layoutFrame;
		}

		public object Clone()
		{
			return (VizI2AutoLayout)MemberwiseClone();
		}
		private string path;

		private int layoutFrame;

		public string Path => path;

		public int LayoutFrame => layoutFrame;
	}
}

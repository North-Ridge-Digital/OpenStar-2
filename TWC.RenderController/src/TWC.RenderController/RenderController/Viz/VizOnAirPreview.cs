using System.Drawing;
using System.Windows.Forms;
using TWC.I2.Util;

namespace TWC.I2.RenderController.Viz
{
	internal class VizOnAirPreview : NativeWindow
	{

		public VizOnAirPreview()
		{
			CreateHandle(new CreateParams
			{
				Caption = "VizOnAirPreview",
				Width = Width,
				Height = Height,
				Style = -1879048192,
				X = 0,
				Y = 0
			});
			using Graphics g = Graphics.FromHwnd(base.Handle);
			g.Clear(Color.Blue);
		}
		public int Width => Config.RenderPreviewWidth;

		public int Height => Config.RenderPreviewHeight;

		protected override void WndProc(ref Message m)
		{
			base.WndProc(ref m);
		}
	}
}

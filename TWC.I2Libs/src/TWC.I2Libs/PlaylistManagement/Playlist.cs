using System.Collections.Generic;

namespace TWC.I2.PlaylistManagement
{
	public class Playlist
	{
		private string windowName;

		private string transition;

		private bool repeat;

		private List<Product> products = new List<Product>();

		public string WindowName
		{
			get
			{
				return windowName;
			}
			set
			{
				windowName = value;
			}
		}

		public string Transition
		{
			get
			{
				return transition;
			}
			set
			{
				transition = value;
			}
		}

		public bool Repeat
		{
			get
			{
				return repeat;
			}
			set
			{
				repeat = value;
			}
		}

		public List<Product> Products => products;
	}
}

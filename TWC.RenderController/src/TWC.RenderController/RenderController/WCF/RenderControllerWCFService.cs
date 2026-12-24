using TWC.I2.WCF;
using TWC.Util.Logging;

namespace TWC.I2.RenderController.WCF
{
	public class RenderControllerWCFService : IRenderController
	{
		public void ProcessDoc(string xmlFile)
		{
			Log.Debug("Enqueueing render control document {0}", xmlFile);
			lock (RenderControl.Locker)
			{
				if (RenderControl.Instance != null)
				{
					RenderControl.Instance.EnqueueDoc(xmlFile);
				}
			}
		}

		public bool PlaylistActive(string id)
		{
			lock (RenderControl.Locker)
			{
				if (RenderControl.Instance != null)
				{
					return RenderControl.Instance.PlaylistActive(id);
				}
			}
			return false;
		}
	}
}

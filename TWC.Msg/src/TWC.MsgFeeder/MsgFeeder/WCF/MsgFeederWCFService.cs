using System.ServiceModel.Syndication;
using TWC.I2.WCF;
using TWC.Util.Logging;

namespace TWC.I2.MsgFeeder.WCF
{
	public class MsgFeederWCFService : IMsgFeeder
	{
		public Atom10FeedFormatter GetFeed(string feedType)
		{
			Log.Debug("MsgFeeder.GetFeed: {0}", feedType);
			return MsgFeederApp.Instance.GetFeed(feedType);
		}
	}
}

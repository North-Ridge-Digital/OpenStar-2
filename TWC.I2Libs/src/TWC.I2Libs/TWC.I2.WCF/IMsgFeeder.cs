using System.ServiceModel.Syndication;
using System.ServiceModel.Web;
using System.ServiceModel;

namespace TWC.I2.WCF
{
	[ServiceContract]
	public interface IMsgFeeder
	{
		[OperationContract]
		[WebGet]
		Atom10FeedFormatter GetFeed(string feedType);
	}
}

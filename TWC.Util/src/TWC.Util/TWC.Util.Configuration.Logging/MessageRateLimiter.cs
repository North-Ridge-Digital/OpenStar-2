using System;
using System.ComponentModel;
using System.Xml.Serialization;
using TWC.Util.Logging;

namespace TWC.Util.Configuration.Logging;

[Description("Message Rate Limiter Configuration Object.")]
public class MessageRateLimiter
{
	[Description("Number of message events to average over.")]
	[XmlAttribute]
	public uint AveragingSpan = 5u;

	[XmlAttribute]
	[Description("Maximum Average Frequency of Events (specified as a period in seconds).")]
	public double MaxFrequency = 60.0;

	protected internal IMessageRateLimiter Make()
	{
		uint averagingSpan = AveragingSpan;
		TimeSpan cutOffFreq = TimeSpan.FromSeconds(MaxFrequency);
		return new TWC.Util.Logging.MessageRateLimiter(averagingSpan, cutOffFreq);
	}
}

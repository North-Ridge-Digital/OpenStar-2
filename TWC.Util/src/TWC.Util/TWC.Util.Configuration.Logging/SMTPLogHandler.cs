using System.Collections.Generic;
using System.ComponentModel;
using System.Xml.Serialization;
using TWC.Util.Logging;

namespace TWC.Util.Configuration.Logging;

[Description("Sends log entry as an email.")]
public class SMTPLogHandler : LogHandler
{
	[Description("List of email recipient addresses.")]
	public List<string> MailingList;

	[XmlElement("UserName")]
	[Description("User name used to construct From Address for emails.")]
	public string User;

	[XmlElement("SmtpServerAddress")]
	[Description("SMTP Server name. Authentication and authorization are assumed to be open on this server.")]
	public string Server;

	[Description("SMTP Server port.")]
	[XmlElement("SmtpServerPort")]
	public int Port = 25;

	[Description("Message Rate Limiter.")]
	public MessageRateLimiter MessageRateLimiter;

	[Description("Email Subject line")]
	public string Subject;

	[Description("Email Preamble (The text preceding the Log Message)")]
	public string Preamble;

	public override Log.IHandler Make()
	{
		IMessageRateLimiter msgRateLimiter = null;
		if (MessageRateLimiter != null)
		{
			msgRateLimiter = MessageRateLimiter.Make();
		}
		return Make(new TWC.Util.Logging.SMTPLogHandler(MailingList, User, Server, Port, Subject, string.IsNullOrEmpty(Preamble) ? null : Preamble, msgRateLimiter));
	}
}

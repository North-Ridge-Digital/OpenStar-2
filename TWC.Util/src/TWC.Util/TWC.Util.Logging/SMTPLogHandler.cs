using System;
using System.Collections.Generic;
using System.Net;
using System.Net.Mail;
using System.Xml;

namespace TWC.Util.Logging;

public class SMTPLogHandler : AbstractLogHandler
{
	protected const string defaultSubject = "Host Logging Reported on [Host]";

	protected const string defaultPreamble = "";

	protected const int defaultMaxRetries = 2;

	private List<string> mailingList;

	private string from;

	private string server;

	private int port;

	private static string hostName = Dns.GetHostEntry("localhost").HostName;

	private string subject;

	private string preamble;

	private IMessageRateLimiter msgRateLimiter;

	private bool msgsAreNotBlocked;

	public string Subject
	{
		get
		{
			return subject;
		}
		set
		{
			subject = ReplaceTokens((!string.IsNullOrEmpty(value)) ? value : "Host Logging Reported on [Host]");
		}
	}

	public string Preamble
	{
		get
		{
			return preamble;
		}
		set
		{
			preamble = ReplaceTokens((value != null) ? value : "");
		}
	}

	public SMTPLogHandler(List<string> mailingList, string user, string server, int port, string subject = "Host Logging Reported on [Host]", string preamble = "", IMessageRateLimiter msgRateLimiter = null)
	{
		if (mailingList == null || mailingList.Count == 0)
		{
			throw new ArgumentException("must have at least one email address", "mailingList");
		}
		if (string.IsNullOrEmpty(user))
		{
			throw new ArgumentNullException("user");
		}
		if (string.IsNullOrEmpty(server))
		{
			throw new ArgumentNullException("server");
		}
		if (port <= 0)
		{
			throw new ArgumentOutOfRangeException("port", "Must contain a proper socket port ");
		}
		this.mailingList = mailingList;
		from = $"{user}@{hostName}";
		this.server = server;
		this.port = port;
		Subject = subject;
		Preamble = preamble;
		this.msgRateLimiter = msgRateLimiter;
		msgsAreNotBlocked = true;
	}

	public override void Write(XmlDocument doc)
	{
		if (msgRateLimiter != null)
		{
			bool flag = msgRateLimiter.UpdateAndCheck();
			if (msgsAreNotBlocked ^ flag)
			{
				SendBlockingOrUnblockingLogMsg(!flag);
				msgsAreNotBlocked = flag;
			}
		}
		if (msgsAreNotBlocked)
		{
			SendMail(doc);
		}
	}

	private string ReplaceTokens(string s)
	{
		return s.Replace("[Host]", hostName);
	}

	protected virtual void SendBlockingOrUnblockingLogMsg(bool block)
	{
		XmlDocument xmlDocument = new XmlDocument();
		xmlDocument.AppendChild(xmlDocument.CreateElement("info"));
		xmlDocument.DocumentElement.InnerText = (block ? "Begining to block log messages due to the high frequency of incoming log messages" : "Ending block of log messages due to message frequency returning to lower levels");
		SendMail(xmlDocument);
	}

	protected virtual void SendMail(XmlDocument doc)
	{
		using SmtpClient smtpClient = new SmtpClient(server, port);
		MailMessage msg = new MailMessage();
		try
		{
			mailingList.ForEach(delegate(string addr)
			{
				msg.To.Add(addr);
			});
			msg.From = new MailAddress(from);
			msg.Subject = subject;
			msg.Body = preamble + doc.OuterXml;
			smtpClient.Send(msg);
		}
		finally
		{
			if (msg != null)
			{
				((IDisposable)msg).Dispose();
			}
		}
	}
}

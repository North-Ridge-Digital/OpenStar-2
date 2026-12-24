using System.IO;
using System.Net;
using System.Text.RegularExpressions;
using System.Text;
using System.Xml;
using System;
using TWC.I2.Util.DataAccess;
using TWC.I2.Util;
using TWC.Util.JobProcessor;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.Jobs
{
	public abstract class CommandJob : FileJob
	{
		public string CommandId { get; set; }

		public override void Run(JobContext context)
		{
			base.Run(context);
			if (!string.IsNullOrEmpty(CommandId))
			{
				Log.Info("Execute command '{0}'", CommandId);
			}
		}

		protected void CompleteCommand(bool success, XmlDocument response)
		{
			if (!string.IsNullOrEmpty(CommandId))
			{
				if (!success)
				{
					Log.Info("Command '{0}' Executed With Errors", CommandId);
				}
				else
				{
					Log.Info("Command '{0}' Executed Successfully", CommandId);
				}
				SendResponse(success, response);
			}
		}

		private void SendResponse(bool success, XmlDocument response)
		{
			DataAccessLayer dal = new DataAccessLayer();
			XmlDocument systemRecord = dal.Get("system", "system");
			string headendId = XmlUtil.GetNodeValue(systemRecord.SelectSingleNode("system/headendId"));
			try
			{
				XmlDocument commandConfig = new XmlDocument();
				commandConfig.Load(Path.Combine(Config.ManagedConfigRoot, "CommandConfig.xml"));
				string url = XmlUtil.GetNodeValue(commandConfig.SelectSingleNode("CommandConfig/ResponseURL"));
				url = Regex.Replace(url, "(?:{headendId}|{commandId}|{result})", delegate(Match match)
				{
					string result = string.Empty;
					switch (match.ToString())
					{
					case "{headendId}":
						result = headendId;
						break;
					case "{commandId}":
						result = CommandId;
						break;
					case "{result}":
						result = success.ToString().ToLower();
						break;
					}
					return result;
				});
				HttpWebRequest request = (HttpWebRequest)WebRequest.Create(url);
				request.Method = "POST";
				request.ContentType = "text/plain";
				byte[] payload = Encoding.UTF8.GetBytes((response != null) ? response.OuterXml : string.Empty);
				Stream postData = request.GetRequestStream();
				postData.Write(payload, 0, payload.Length);
				postData.Close();
				request.GetResponse();
			}
			catch (Exception ex)
			{
				Log.Error("Error sending response for command '{0}'\n{1}", CommandId, ex.ToString());
			}
		}
	}
}

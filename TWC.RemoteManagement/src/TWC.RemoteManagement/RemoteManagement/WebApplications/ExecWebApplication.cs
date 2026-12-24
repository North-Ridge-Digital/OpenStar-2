using System.Collections.Generic;
using System.Collections.Specialized;
using System.IO;
using System.ServiceModel;
using System.Text.RegularExpressions;
using System.Text;
using System.Xml;
using System;
using TWC.I2.JobFactory;
using TWC.I2.Util;
using TWC.I2.WCF;
using TWC.SE.Util.Web;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.RemoteManagement.WebApplications
{
	internal class ExecWebApplication : IApplication
	{

		public bool CanHandleRequest(Request request)
		{
			foreach (Regex filter in filters)
			{
				if (filter.IsMatch(request.AbsolutePath))
				{
					return true;
				}
			}
			return false;
		}

		private static XmlDocument GetJobInfo(string filter, JobSecurityLevel security)
		{
			List<string> assemblyList = new List<string>();
			assemblyList.Add(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "TWC.Executioner.exe"));
			assemblyList.Add(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "TWC.I2FSharpLib.dll"));
			return JobFactoryReflection.Document(assemblyList, filter, security);
		}

		protected string GenerateWorkRequestToken(string workRequest)
		{
			Random random = new Random(Guid.NewGuid().GetHashCode());
			StringBuilder sb = new StringBuilder(32);
			for (int i = 0; i < 32; i++)
			{
				sb.Append(chars[random.Next(chars.Length - 1)]);
			}
			string token = sb.ToString();
			lock (token2WorkRequest)
			{
				if (!token2WorkRequest.ContainsKey(token))
				{
					token2WorkRequest.Add(token, workRequest);
					return token;
				}
			}
			return GenerateWorkRequestToken(workRequest);
		}

		protected void RemoveWorkRequestToken(string token)
		{
			lock (token2WorkRequest)
			{
				token2WorkRequest.Remove(token);
			}
		}

		protected string LookupWorkRequest(string token)
		{
			lock (token2WorkRequest)
			{
				if (token2WorkRequest.ContainsKey(token))
				{
					return token2WorkRequest[token];
				}
			}
			return null;
		}

		protected string ExecuteRequest(Request request, bool async)
		{
			using ChannelFactory<IExecutioner> factory = new ChannelFactory<IExecutioner>(new NetTcpBinding(), new EndpointAddress(new Uri(Config.Executioner.RemotingUri)));
			IExecutioner executioner = factory.CreateChannel();
			string tempFile = Toolbox.GetTempFileName(Config.VolatileRoot, "exec");
			try
			{
				request.Parameters.Add("_OutFile", tempFile);
				StringBuilder sb = new StringBuilder();
				sb.AppendFormat("{0}(", request.AbsolutePath.Substring(6));
				bool first = true;
				string[] allKeys = request.Parameters.AllKeys;
				foreach (string param in allKeys)
				{
					if (request.Parameters[param].Length != 0)
					{
						if (first)
						{
							sb.AppendFormat("{0}={1}", param, request.Parameters[param]);
							first = false;
						}
						else
						{
							sb.AppendFormat(",{0}={1}", param, request.Parameters[param]);
						}
					}
				}
				sb.AppendFormat(")");
				if (async)
				{
					executioner.ExecuteAsync(sb.ToString());
					return sb.ToString();
				}
				executioner.Execute(sb.ToString());
				return tempFile;
			}
			catch (Exception)
			{
				File.Delete(tempFile);
				throw;
			}
		}

		private XmlNode GetJobStatus(string token)
		{
			if (string.IsNullOrEmpty(token))
			{
				throw new ArgumentNullException();
			}
			string workRequest = LookupWorkRequest(token);
			if (string.IsNullOrEmpty(workRequest))
			{
				throw new ArgumentNullException();
			}
			Request r = new Request();
			r.AbsolutePath = "/exec/getQueueStatus";
			r.Parameters = new NameValueCollection();
			string statusOutFile = ExecuteRequest(r, async: false);
			try
			{
				XmlDocument status = new XmlDocument();
				status.Load(statusOutFile);
				Log.Debug("Looking for workRequest: {0} in statusOutFile {1}", workRequest, statusOutFile);
				XmlNode foo = status.SelectSingleNode("/Queues/Queue/Job[@workRequest='" + workRequest + "']");
				Log.Debug(foo.ToString());
				return foo;
			}
			catch (Exception ex)
			{
				Log.Error(ex.ToString());
				return null;
			}
			finally
			{
				Log.Debug("Need to delete statusOutFile {0}", statusOutFile);
			}
		}

		protected Response HandleStatusRequest(string token, bool firstTime)
		{
			try
			{
				XmlDocument result = new XmlDocument();
				XmlNode jobNode = GetJobStatus(token);
				if (jobNode == null)
				{
					XmlElement root = result.CreateElement("WorkRequest");
					root.SetAttribute("wait", "0");
					root.SetAttribute("token", token);
					root.SetAttribute("inFront", "0");
					result.AppendChild(root);
				}
				else
				{
					int countInFront = 0;
					for (XmlNode inFront = jobNode.PreviousSibling; inFront != null; inFront = inFront.PreviousSibling)
					{
						countInFront++;
					}
					XmlElement root2 = result.CreateElement("WorkRequest");
					root2.SetAttribute("wait", firstTime ? "1" : "2");
					root2.SetAttribute("token", token);
					root2.SetAttribute("inFront", countInFront.ToString());
					result.AppendChild(root2);
				}
				return Response.returnString(result.InnerXml, MediaType.Xml);
			}
			catch (Exception)
			{
				RemoveWorkRequestToken(token);
				throw;
			}
		}

		protected Response HandleCancelRequest(string token)
		{
			try
			{
				XmlNode jobNode = GetJobStatus(token);
				if (jobNode == null)
				{
					return HandleFinishedWorkRequest(token);
				}
				string jobId = jobNode.Attributes["id"].Value;
				NameValueCollection parameters = new NameValueCollection();
				parameters.Add("JobToCancelId", jobId);
				Request r = new Request();
				r.AbsolutePath = "/exec/cancelJob";
				r.Parameters = parameters;
				string newWorkRequest = ExecuteRequest(r, async: true);
				string newToken = GenerateWorkRequestToken(newWorkRequest);
				return HandleStatusRequest(newToken, firstTime: true);
			}
			finally
			{
				RemoveWorkRequestToken(token);
			}
		}

		public Response HandleFinishedWorkRequest(string token)
		{
			string workRequest = LookupWorkRequest(token);
			if (string.IsNullOrEmpty(workRequest))
			{
				return Response.Error;
			}
			Match match = workRequestEx.Match(workRequest);
			if (!match.Success)
			{
				return Response.Error;
			}
			string tempFile = match.Groups[2].Value;
			try
			{
				try
				{
					XmlDocument doc = new XmlDocument();
					doc.Load(tempFile);
					return Response.returnFile(tempFile, MediaType.Xml);
				}
				catch (Exception)
				{
				}
				return Response.returnFile(tempFile);
			}
			finally
			{
				RemoveWorkRequestToken(token);
				File.Delete(tempFile);
			}
		}

		public Response HandleRequest(Request request)
		{
			if (!CanHandleRequest(request))
			{
				return null;
			}
			if (request.AbsolutePath == "/exec/$help")
			{
				return Response.returnString(GetJobInfo(null, JobSecurityLevel.Admin).InnerXml, MediaType.Xml);
			}
			if (request.AbsolutePath == "/exec/$result")
			{
				return HandleFinishedWorkRequest(request.Parameters["token"]);
			}
			if (request.AbsolutePath == "/exec/$status")
			{
				return HandleStatusRequest(request.Parameters["token"], firstTime: false);
			}
			if (request.AbsolutePath == "/exec/$cancel")
			{
				return HandleCancelRequest(request.Parameters["token"]);
			}
			string workRequest = ExecuteRequest(request, async: true);
			string token = GenerateWorkRequestToken(workRequest);
			return HandleStatusRequest(token, firstTime: true);
		}
		private readonly Regex workRequestEx = new Regex("([^(]+)\\(.*_OutFile=([^)]+)\\)");

		private readonly string chars = "abcdefghijklmnopqrstuvwxyz0123456789";

		private readonly List<Regex> filters;

		private Dictionary<string, string> token2WorkRequest = new Dictionary<string, string>();

		public ExecWebApplication(JobSecurityLevel securityLevel)
		{
			filters = new List<Regex>();
			filters.Add(new Regex("^/exec/\\$status/?$"));
			filters.Add(new Regex("^/exec/\\$cancel/?$"));
			filters.Add(new Regex("^/exec/\\$result/?$"));
			XmlDocument jobs = GetJobInfo(null, securityLevel);
			foreach (XmlElement e in jobs.SelectNodes("//job/workRequest"))
			{
				filters.Add(new Regex("^/exec/(" + e.GetAttribute("name") + ")$"));
			}
		}
	}
}

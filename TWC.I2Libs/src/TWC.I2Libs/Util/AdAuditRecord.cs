using System.Globalization;
using System.Xml;
using System;
using TWC.I2.Util.DataAccess;
using TWC.SE.Util.BackChannelEvents;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.Util
{
	public static class AdAuditRecord
	{
		public static bool LogEvent(string playlistId, bool success, string error)
		{
			bool goodId = false;
			try
			{
				DataAccessLayer dal = new DataAccessLayer();
				XmlDocument AdAuditRecord = dal.Get("AdAudit", playlistId);
				goodId = AdAuditRecord != null;
				if (goodId)
				{
					string headendId = XmlUtil.GetNodeValue(AdAuditRecord.SelectSingleNode("AdAudit/HeadendId"));
					string tagInstanceId = XmlUtil.GetNodeValue(AdAuditRecord.SelectSingleNode("AdAudit/TagInstanceId"));
					string adDecisionId = XmlUtil.GetNodeValue(AdAuditRecord.SelectSingleNode("AdAudit/AdDecisionId"));
					string mediaNumber = XmlUtil.GetNodeValue(AdAuditRecord.SelectSingleNode("AdAudit/MediaNumber"));
					string loadStatus = XmlUtil.GetNodeValue(AdAuditRecord.SelectSingleNode("AdAudit/Error"));
					string playlistRunDateTime = XmlUtil.GetNodeValue(AdAuditRecord.SelectSingleNode("AdAudit/PlaylistRunDateTime"));
					string ibossDateTime = DateTime.ParseExact(playlistRunDateTime, "yyyyMMddHHmmssff", CultureInfo.InvariantCulture).ToString("MM/dd/yyyy hh:mm:ss.ff tt");
					if (success)
					{
						loadStatus = "";
					}
					else if (error.Length > 0)
					{
						loadStatus = error;
					}
					EventLogger.LogEvent(new PlaylistAdEvent(playlistId, success, headendId, tagInstanceId, ibossDateTime, adDecisionId, mediaNumber, loadStatus));
				}
			}
			catch (Exception ex)
			{
				Log.Error("AdAuditRecord.logEvent: Error logging Ad event for playlist {0}. Reason: {1}", playlistId, ex);
			}
			return goodId;
		}

		public static bool IsACopySplit(string playlistId)
		{
			bool isAGoodCopySplit = false;
			using (DataAccessLayer dal = new DataAccessLayer())
			{
				XmlDocument AdAuditRecord = dal.Get("AdAudit", playlistId);
				if (AdAuditRecord != null)
				{
					string type = XmlUtil.GetNodeValue(AdAuditRecord.SelectSingleNode("AdAudit/Type"));
					if (type != null)
					{
						isAGoodCopySplit = type.Contains("Copy Split");
					}
				}
			}
			return isAGoodCopySplit;
		}
	}
}

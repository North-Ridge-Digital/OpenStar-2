using System;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public class PlaylistAdEvent : AppEvent
{
	private string playlistId;

	private bool success;

	private string headendId;

	private string tagInstanceId;

	private string playlistRunDateTime;

	private string adDecisionId;

	private string mediaNumber;

	private string error;

	public PlaylistAdEvent(string playlistId, bool success, string headendId, string tagInstanceId, string runDateTime, string adDecisionId, string mediaNumber, string error)
		: base("playlist-ad-event")
	{
		this.playlistId = playlistId;
		this.success = success;
		this.headendId = headendId;
		this.tagInstanceId = tagInstanceId;
		playlistRunDateTime = runDateTime;
		this.adDecisionId = adDecisionId;
		this.mediaNumber = mediaNumber;
		this.error = error;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			AppendAttribute("playlistId", playlistId);
			AppendAttribute("success", Convert.ToString(success));
			AppendAttribute("headendId", headendId);
			AppendAttribute("tagInstanceId", tagInstanceId);
			AppendAttribute("adDecisionId", adDecisionId);
			AppendAttribute("mediaNumber", mediaNumber);
			AppendAttribute("playlistRunDateTime", playlistRunDateTime);
			AppendAttribute("error", error);
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging event: " + ex);
		}
		return base.EventData;
	}
}

namespace TWC.SE.Util.BackChannelEvents;

public class PlaylistWindowGenBeginEvent : PlaylistWindowEvent
{
	public PlaylistWindowGenBeginEvent(string window, string theme)
		: base("playlist-window-gen-begin", window, theme)
	{
	}
}

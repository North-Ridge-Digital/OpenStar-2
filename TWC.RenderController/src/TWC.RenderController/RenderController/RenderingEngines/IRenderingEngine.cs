using System.Runtime.Serialization;
using System;
using TWC.Util;

namespace TWC.I2.RenderController.RenderingEngines
{
	internal class EngineConnectionException : Exception
	{
		private const string lostConnectionMsg = "The connection to the rendering engine is invalid.";

		public EngineConnectionException()
			: base("The connection to the rendering engine is invalid.")
		{
		}

		public EngineConnectionException(string additionalMessage)
			: base(string.Format("{0} - {1}", "The connection to the rendering engine is invalid.", additionalMessage))
		{
		}

		public EngineConnectionException(string additionalMessage, Exception e)
			: base(string.Format("{0} - {1}", "The connection to the rendering engine is invalid.", additionalMessage), e)
		{
		}

		public EngineConnectionException(SerializationInfo si, StreamingContext sc)
			: base(si, sc)
		{
		}
	}

	public interface IRenderingEngine
	{
		string Name { get; }

		ulong ConnectionSessionId { get; }

		void ForceConnect();

		void LoadPlaylist(Playlist p);

		void RunPlaylist(Playlist p, DateTimeFrames startTime, long startDelay);

		void CancelPlaylist(Playlist p);

		void CancelPlaylist(Playlist p, DateTimeFrames startTime);

		void UnloadPlaylist(Playlist p);

		bool IsUpdateAllowed(Playlist p1, Playlist p2);

		Playlist PlaylistFactory(string playlistId, long duration, ulong sessionId);

		Window WindowFactory(string windowId, string transition, string scrollWindow, bool immediateReplace);

		Scene SceneFactory(string sceneId, string path, string displayName, string displayBucket, string displayIcon, bool hideInTransition);

		DataReference DataReferenceFactory(string name, string type, string key, string template);
	}
}

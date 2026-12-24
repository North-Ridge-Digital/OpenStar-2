using System.Collections.Generic;
using TWC.I2.Util;
using TWC.Util;

namespace TWC.I2.RenderController.RenderingEngines
{
	public abstract class Window
	{
		protected List<SceneRef>.Enumerator nextToRun = default(List<SceneRef>.Enumerator);

		protected RenderControllerTimer preRollTimer;

		private string id;

		private string scrollWindow;

		private bool allLoaded;

		private Dictionary<string, Scene> sceneMap = new Dictionary<string, Scene>();

		private List<SceneRef> sceneSequence = new List<SceneRef>();

		private Dictionary<string, long> sceneDurationMap = new Dictionary<string, long>();

		private Dictionary<string, int> sceneIndexMap = new Dictionary<string, int>();

		private int sceneLoadPreRoll = Config.SceneLoadPreRoll;

		private string transition = string.Empty;

		private bool immediateReplace = true;

		private Playlist parentPlaylist;

		private DateTimeFrames endTime;

		public string Id => id;

		public string ScrollWindow => scrollWindow;

		public bool AllLoaded
		{
			get
			{
				return allLoaded;
			}
			set
			{
				allLoaded = value;
			}
		}

		public List<SceneRef> SceneSequence
		{
			get
			{
				return sceneSequence;
			}
			set
			{
				sceneSequence = value;
				int i = 0;
				foreach (SceneRef s in sceneSequence)
				{
					sceneDurationMap.Add(s.Id, s.Duration);
					sceneIndexMap.Add(s.Id, i);
					i++;
				}
			}
		}

		public Dictionary<string, long> SceneDurationMap
		{
			get
			{
				return sceneDurationMap;
			}
			set
			{
				sceneDurationMap = value;
			}
		}

		public Dictionary<string, int> SceneIndexMap
		{
			get
			{
				return sceneIndexMap;
			}
			set
			{
				sceneIndexMap = value;
			}
		}

		public string Transition
		{
			get
			{
				return transition;
			}
			set
			{
				transition = value;
			}
		}

		public int SceneLoadPreRoll
		{
			get
			{
				return sceneLoadPreRoll;
			}
			set
			{
				sceneLoadPreRoll = value;
			}
		}

		public Playlist ParentPlaylist
		{
			get
			{
				return parentPlaylist;
			}
			set
			{
				parentPlaylist = value;
			}
		}

		public bool ImmediateReplace => immediateReplace;

		public ulong ConnectionSessionId => parentPlaylist.ConnectionSessionId;

		public DateTimeFrames EndTime
		{
			get
			{
				return endTime;
			}
			set
			{
				endTime = value;
			}
		}

		public abstract void Load();

		public abstract void Run(DateTimeFrames startTime, long startDelay);

		public abstract void Update(DateTimeFrames startTime, Window w);

		public abstract void Unload();

		public abstract void Clear();

		public abstract void Clear(DateTimeFrames cmdTime);

		public abstract void CancelPendingClear();

		public abstract void Reset();

		public virtual void AddScene(Scene s)
		{
			sceneMap.Add(s.Id, s);
			s.ParentWindow = this;
		}

		public virtual Scene GetScene(string id)
		{
			return sceneMap[id];
		}

		public void ClearCallbackTimer()
		{
			if (preRollTimer != null)
			{
				preRollTimer.Stop();
				preRollTimer = null;
			}
		}

		public Window(string id, string transition, string scrollWindow, bool immediateReplace)
		{
			this.id = id;
			this.scrollWindow = scrollWindow;
			this.transition = transition;
			this.immediateReplace = immediateReplace;
		}
	}
}

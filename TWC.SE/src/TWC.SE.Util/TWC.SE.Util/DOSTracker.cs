using System;
using System.Collections.Generic;
using TWC.Util.Logging;

namespace TWC.SE.Util;

public class DOSTracker<T>
{
	private int requestLimit;

	private TimeSpan delay;

	private Dictionary<T, DateTime> timeout = new Dictionary<T, DateTime>();

	private Dictionary<T, LinkedList<DateTime>> users = new Dictionary<T, LinkedList<DateTime>>();

	public DOSTracker(int requestLimit, TimeSpan delay)
	{
		this.requestLimit = requestLimit;
		this.delay = delay;
	}

	public bool CanHandleRequest(T user)
	{
		if (!users.ContainsKey(user))
		{
			users.Add(user, new LinkedList<DateTime>());
		}
		LinkedList<DateTime> linkedList = users[user];
		if (linkedList.Count == requestLimit)
		{
			linkedList.RemoveLast();
		}
		linkedList.AddFirst(DateTime.UtcNow);
		if (timeout.ContainsKey(user))
		{
			if (timeout[user].CompareTo(DateTime.UtcNow) >= 0)
			{
				return false;
			}
			Log.Debug("Letting user '{0}' out of DOS timeout.", user.ToString());
			timeout.Remove(user);
		}
		if (linkedList.Count == requestLimit)
		{
			TimeSpan timeSpan = DateTime.UtcNow - linkedList.Last.Value;
			Log.Debug("User '{0}' diff: '{1}'.", user.ToString(), timeSpan.TotalSeconds);
			if (timeSpan.TotalSeconds < 1.0)
			{
				Log.Debug("Putting user '{0}' in a DOS timeout.", user.ToString());
				timeout.Add(user, DateTime.UtcNow + delay);
				return false;
			}
		}
		return true;
	}
}

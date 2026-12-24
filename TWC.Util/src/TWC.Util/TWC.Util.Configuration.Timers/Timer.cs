using System;
using TWC.Util.Timers;

namespace TWC.Util.Configuration.Timers;

public abstract class Timer : ICloneable
{
	public virtual object Clone()
	{
		return MemberwiseClone();
	}

	public abstract AbstractTimer Make();
}

using System;

namespace TWC.Util.Logging;

public interface IMessageRateLimiter
{
	DateTime? LastWrite { get; set; }

	TimeSpan CutOffFreq { get; set; }

	void Reset();

	void AddEvent();

	void AddEvent(DateTime eventTime);

	bool AtCutOffFreq();

	bool UpdateAndCheck();
}

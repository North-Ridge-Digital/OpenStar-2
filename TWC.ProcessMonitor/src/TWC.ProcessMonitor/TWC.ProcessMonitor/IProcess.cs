using System;

namespace TWC.ProcessMonitor;

public interface IProcess
{
	int StartupMode { get; set; }

	bool Running { get; }

	string Name { get; set; }

	TimeSpan Uptime { get; }

	string RemotingAddress { get; set; }

	event EventHandler Exited;

	void Start();

	void Stop();

	void Kill();

	bool Attach();
}

using System;

namespace TWC.Util.StateMachine;

public class State
{
	private readonly string name;

	public string Name => name;

	public event System.EventHandler EnterEvent;

	public event System.EventHandler ExitEvent;

	public State(string name)
	{
		this.name = name;
	}

	public void Enter()
	{
		this.EnterEvent?.Invoke(this, null);
	}

	public void Exit()
	{
		System.EventHandler exitEvent = this.ExitEvent;
		if (this.ExitEvent != null)
		{
			exitEvent(this, null);
		}
	}
}

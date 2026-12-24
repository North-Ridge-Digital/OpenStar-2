using System;

namespace TWC.Util.StateMachine;

public class TransitionEventArgs : EventArgs
{
	public readonly object StatefulObject;

	public readonly State InitialState;

	public readonly string Trigger;

	public readonly State FinalState;

	internal TransitionEventArgs(object obj, State initialState, string trigger, State finalState)
	{
		StatefulObject = obj;
		InitialState = initialState;
		Trigger = trigger;
		FinalState = finalState;
	}
}

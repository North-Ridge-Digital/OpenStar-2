using System;

namespace TWC.Util.StateMachine;

public struct Transition
{
	public readonly State InitialState;

	public readonly string Trigger;

	public readonly State FinalState;

	public readonly EventHandler<TransitionEventArgs> TransitionAction;

	public Transition(State initialState, string trigger, State finalState, EventHandler<TransitionEventArgs> action)
	{
		InitialState = initialState;
		Trigger = trigger;
		FinalState = finalState;
		TransitionAction = action;
	}

	public override int GetHashCode()
	{
		return GetHashCode(InitialState, Trigger);
	}

	public static int GetHashCode(State initialState, string trigger)
	{
		return $"{initialState.Name}{trigger}".GetHashCode();
	}
}

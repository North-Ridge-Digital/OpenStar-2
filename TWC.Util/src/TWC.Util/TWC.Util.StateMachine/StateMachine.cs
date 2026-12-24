using System;

namespace TWC.Util.StateMachine;

public class StateMachine : IStateful
{
	private TransitionTable transitionTable = new TransitionTable();

	private State currentState;

	public TransitionTable Transitions
	{
		get
		{
			return transitionTable;
		}
		set
		{
			transitionTable = value;
		}
	}

	public State CurrentState
	{
		get
		{
			return currentState;
		}
		set
		{
			if (currentState != null)
			{
				ExitCurrentState(currentState, this);
			}
			EnterNewState(value, this);
		}
	}

	public event Action<State> PreEnter;

	public event Action<State> PostEnter;

	public event Action<State> PreTransition;

	public event Action<State> PostTransition;

	public event Action<State> PreExit;

	public event Action<State> PostExit;

	public event EventHandler<TransitionEventArgs> NoTransition;

	public void ProcessEvent(string trigger)
	{
		State initialState = CurrentState;
		ProcessEvent(initialState, trigger, this);
	}

	public void ProcessEvent(string trigger, IStateful obj)
	{
		State initialState = obj.CurrentState;
		ProcessEvent(initialState, trigger, obj);
	}

	private void ProcessEvent(State initialState, string trigger, IStateful obj)
	{
		int hashCode = Transition.GetHashCode(initialState, trigger);
		if (!transitionTable.Contains(hashCode))
		{
			if (this.NoTransition != null)
			{
				this.NoTransition(this, new TransitionEventArgs(obj, initialState, trigger, initialState));
			}
		}
		else
		{
			ExitCurrentState(initialState, obj);
			Transition elem = transitionTable[hashCode];
			ExecuteTransitionAction(elem, new TransitionEventArgs(obj, initialState, trigger, elem.FinalState));
			EnterNewState(elem.FinalState, obj);
		}
	}

	private void ExitCurrentState(State initialState, IStateful obj)
	{
		if (this.PreExit != null)
		{
			this.PreExit(initialState);
		}
		initialState.Exit();
		if (obj == this)
		{
			currentState = null;
		}
		else
		{
			obj.CurrentState = null;
		}
		if (this.PostExit != null)
		{
			this.PostExit(initialState);
		}
	}

	private void ExecuteTransitionAction(Transition elem, TransitionEventArgs e)
	{
		if (elem.TransitionAction != null)
		{
			if (this.PreTransition != null)
			{
				this.PreTransition(elem.FinalState);
			}
			elem.TransitionAction(elem.FinalState, e);
			if (this.PostTransition != null)
			{
				this.PostTransition(elem.FinalState);
			}
		}
	}

	private void EnterNewState(State newState, IStateful obj)
	{
		if (this.PreEnter != null)
		{
			this.PreEnter(newState);
		}
		newState.Enter();
		if (obj == this)
		{
			currentState = newState;
		}
		else
		{
			obj.CurrentState = newState;
		}
		if (this.PostEnter != null)
		{
			this.PostEnter(newState);
		}
	}
}

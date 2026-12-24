using System;
using System.Collections.ObjectModel;

namespace TWC.Util.StateMachine;

public class TransitionTable : KeyedCollection<int, Transition>
{
	protected override int GetKeyForItem(Transition item)
	{
		return item.GetHashCode();
	}

	public void Add(State initialState, string trigger, State finalState, EventHandler<TransitionEventArgs> action)
	{
		Add(new Transition(initialState, trigger, finalState, action));
	}

	public void Remove(State initialState, string trigger)
	{
		int hashCode = Transition.GetHashCode(initialState, trigger);
		Remove(hashCode);
	}
}

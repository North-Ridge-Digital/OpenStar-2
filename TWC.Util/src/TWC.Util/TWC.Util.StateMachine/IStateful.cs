namespace TWC.Util.StateMachine;

public interface IStateful
{
	State CurrentState { get; set; }
}

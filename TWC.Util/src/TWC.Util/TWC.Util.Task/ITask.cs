namespace TWC.Util.Task;

public interface ITask : IDescribable
{
	event TaskEvent Started;

	event TaskEvent Stopped;

	event ExceptionEvent Exception;

	void Start();

	void Stop();
}

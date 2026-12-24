namespace TWC.Util.Performance.Lite;

public interface IMovingAverage<T, C> where T : struct where C : ICalculator<T>, new()
{
	double DblAverage { get; }

	T Average { get; }

	void AddSample(T val);

	void ClearSamples();

	void InitializeSamples(T val);
}

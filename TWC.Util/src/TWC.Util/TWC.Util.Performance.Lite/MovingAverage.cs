using System;

namespace TWC.Util.Performance.Lite;

public class MovingAverage<T, C> : IMovingAverage<T, C> where T : struct where C : ICalculator<T>, new()
{
	private C calc = new C();

	protected CircularArray<T> samples;

	protected T total;

	public double DblAverage
	{
		get
		{
			if (samples.Count == 0)
			{
				throw new ApplicationException("Number of samples is 0.");
			}
			ref C reference = ref calc;
			T a = total;
			return reference.TToDouble(a) / (double)samples.Count;
		}
	}

	public T Average
	{
		get
		{
			if (samples.Count == 0)
			{
				throw new ApplicationException("Number of samples is 0.");
			}
			ref C reference = ref calc;
			T a = total;
			ref C reference2 = ref calc;
			int count = samples.Count;
			T b = reference2.IntToT(count);
			return reference.Divide(a, b);
		}
	}

	public MovingAverage(uint nbrSamples)
	{
		samples = new CircularArray<T>(nbrSamples);
		total = calc.Zero();
	}

	public void AddSample(T val)
	{
		if (samples.IsFull)
		{
			ref C reference = ref calc;
			T a = total;
			T leastRecent = samples.LeastRecent;
			total = reference.Subtract(a, leastRecent);
		}
		samples.Add(val);
		ref C reference2 = ref calc;
		T a2 = total;
		total = reference2.Add(a2, val);
	}

	public void ClearSamples()
	{
		total = calc.Zero();
		samples.Clear();
	}

	public void InitializeSamples(T v)
	{
		samples.SetAll(v);
		ref C reference = ref calc;
		ref C reference2 = ref calc;
		int length = samples.Length;
		T b = reference2.IntToT(length);
		total = reference.Multiply(v, b);
	}
}

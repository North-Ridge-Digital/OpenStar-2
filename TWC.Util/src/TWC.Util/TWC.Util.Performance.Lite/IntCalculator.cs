namespace TWC.Util.Performance.Lite;

public class IntCalculator : ICalculator<int>
{
	public int Zero()
	{
		return 0;
	}

	public int Add(int a, int b)
	{
		return a + b;
	}

	public int Subtract(int a, int b)
	{
		return a - b;
	}

	public int Divide(int a, int b)
	{
		return a / b;
	}

	public int Multiply(int a, int b)
	{
		return a * b;
	}

	public int UintToT(uint a)
	{
		return (int)a;
	}

	public int IntToT(int a)
	{
		return a;
	}

	public int FloatToT(float a)
	{
		return (int)a;
	}

	public int DoubleToT(double a)
	{
		return (int)a;
	}

	public double TToDouble(int a)
	{
		return a;
	}
}

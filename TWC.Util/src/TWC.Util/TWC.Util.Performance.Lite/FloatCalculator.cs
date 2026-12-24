namespace TWC.Util.Performance.Lite;

public class FloatCalculator : ICalculator<float>
{
	public float Zero()
	{
		return 0f;
	}

	public float Add(float a, float b)
	{
		return a + b;
	}

	public float Subtract(float a, float b)
	{
		return a - b;
	}

	public float Divide(float a, float b)
	{
		return a / b;
	}

	public float Multiply(float a, float b)
	{
		return a * b;
	}

	public float UintToT(uint a)
	{
		return a;
	}

	public float IntToT(int a)
	{
		return a;
	}

	public float FloatToT(float a)
	{
		return a;
	}

	public float DoubleToT(double a)
	{
		return (float)a;
	}

	public double TToDouble(float a)
	{
		return a;
	}
}

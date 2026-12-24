namespace TWC.Util.Performance.Lite;

public class doubleCalculator : ICalculator<double>
{
	public double Zero()
	{
		return 0.0;
	}

	public double Add(double a, double b)
	{
		return a + b;
	}

	public double Subtract(double a, double b)
	{
		return a - b;
	}

	public double Divide(double a, double b)
	{
		return a / b;
	}

	public double Multiply(double a, double b)
	{
		return a * b;
	}

	public double UintToT(uint a)
	{
		return a;
	}

	public double IntToT(int a)
	{
		return a;
	}

	public double FloatToT(float a)
	{
		return a;
	}

	public double DoubleToT(double a)
	{
		return a;
	}

	public double TToDouble(double a)
	{
		return a;
	}
}

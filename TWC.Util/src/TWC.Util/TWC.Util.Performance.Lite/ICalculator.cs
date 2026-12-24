namespace TWC.Util.Performance.Lite;

public interface ICalculator<T>
{
	T Zero();

	T Add(T a, T b);

	T Subtract(T a, T b);

	T Divide(T a, T b);

	T Multiply(T a, T b);

	T UintToT(uint a);

	T IntToT(int a);

	T FloatToT(float a);

	T DoubleToT(double a);

	double TToDouble(T a);
}

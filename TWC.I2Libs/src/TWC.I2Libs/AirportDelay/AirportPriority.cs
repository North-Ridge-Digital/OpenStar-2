
namespace TWC.I2.AirportDelay
{
	public class AirportPriority
	{

		public AirportPriority(int priority, string iata, string airportNm)
		{
			priorityNumber = priority;
			airportCode = iata;
			airportName = airportNm;
		}
		private int priorityNumber;

		private string airportCode;

		private string airportName;

		public int Priority
		{
			get
			{
				return priorityNumber;
			}
			set
			{
				priorityNumber = value;
			}
		}

		public string AirportCode
		{
			get
			{
				return airportCode;
			}
			set
			{
				airportCode = value;
			}
		}

		public string AirportName
		{
			get
			{
				return airportName;
			}
			set
			{
				airportName = value;
			}
		}
	}
}

using System.Collections.Generic;
using System;

namespace TWC.I2.Util
{
	public class MoonPhase
	{
		public double Phase;

		public DateTime Date;

		public MoonPhase(double p, DateTime d)
		{
			Phase = p;
			Date = d;
		}
	}

	public static class MoonPhaseProcessor
	{
		private static int todaysJulianDate = 0;

		public static List<MoonPhase> CalcPhases(DateTime date, int findNext)
		{
			List<MoonPhase> phases = CalcMoonPhases(date, findNext);
			if (phases != null)
			{
				DateTime monthAgoDate = date.AddMonths(-1);
				List<MoonPhase> listMoonPhases = CalcMoonPhases(monthAgoDate, 8);
				double phaseValue = -1.0;
				int idx = 0;
				foreach (MoonPhase phase in listMoonPhases)
				{
					if (date.Date <= phase.Date.Date)
					{
						phaseValue = GetPhaseValue(phase.Phase, bAfter: false);
						break;
					}
					if (idx < listMoonPhases.Count && date.Date > phase.Date.Date && date.Date < listMoonPhases[idx + 1].Date.Date)
					{
						phaseValue = GetPhaseValue(phase.Phase, bAfter: true);
						break;
					}
					idx++;
				}
				phases.Add(new MoonPhase(phaseValue, date));
				return phases;
			}
			return null;
		}

		private static List<MoonPhase> CalcMoonPhases(DateTime date, int findNext)
		{
			todaysJulianDate = DatetoJD(new int[5] { date.Year, date.Month, date.Day, date.Hour, date.Minute });
			int LUNATION_OFFSET = 953;
			int START_LUNATION = 978;
			int END_LUNATION = 1422;
			Dictionary<int, DateTime> event_date = new Dictionary<int, DateTime>(4);
			List<MoonPhase> phases = new List<MoonPhase>();
			for (int lun = START_LUNATION; lun < END_LUNATION; lun++)
			{
				for (int phi = 0; phi < 4; phi++)
				{
					double JDE = MoonPhaseByLunation(lun - LUNATION_OFFSET, phi);
					event_date[phi] = JDtoDate(JDE);
					if (ObtainCurrentPhases(phi, event_date[phi]))
					{
						phases.Add(new MoonPhase(phi, event_date[phi]));
						if (phases.Count >= findNext)
						{
							return phases;
						}
					}
				}
			}
			return null;
		}

		private static double ToRad(double degrees)
		{
			degrees %= 360.0;
			return degrees * 0.0174532925199433;
		}

		private static DateTime JDtoDate(double jd)
		{
			int[] array = new int[9];
			int[] event_date = array;
			jd += 0.5;
			int z = TrInt(jd);
			double f = jd - (double)z;
			int a = 0;
			if (z < 2299161)
			{
				a = z;
			}
			else
			{
				int a2 = TrInt(((double)z - 1867216.25) / 36524.25);
				a = z + 1 + a2 - TrInt(a2 / 4);
			}
			int b = a + 1524;
			int c = TrInt(((double)b - 122.1) / 365.25);
			int d = TrInt(365.25 * (double)c);
			int e = TrInt((double)(b - d) / 30.6001);
			double day = (double)(b - d - TrInt(30.6001 * (double)e)) + f;
			if (e < 14)
			{
				event_date[1] = e - 1;
			}
			else
			{
				event_date[1] = e - 13;
			}
			if (event_date[1] > 2)
			{
				event_date[0] = c - 4716;
			}
			else
			{
				event_date[0] = c - 4715;
			}
			event_date[2] = TrInt(day);
			day -= (double)event_date[2];
			day *= 24.0;
			event_date[3] = TrInt(day);
			day -= (double)event_date[3];
			day *= 60.0;
			event_date[4] = TrInt(day);
			day -= (double)event_date[4];
			day *= 60.0;
			event_date[5] = TrInt(day);
			event_date[8] = -1;
			return new DateTime(event_date[0], event_date[1], event_date[2], event_date[3], event_date[4], event_date[5]);
		}

		private static int DatetoJD(int[] event_date)
		{
			int y = event_date[0];
			int m = event_date[1];
			int d = event_date[2];
			double h = Convert.ToDouble(event_date[3]);
			h += (double)event_date[4] / 60.0;
			return TrInt((double)(367 * y - TrInt(7 * (y + TrInt((m + 9) / 12)) / 4) + TrInt(275 * m / 9) + d) + 1721013.5 + h / 24.0 + 1.0);
		}

		private static double Sin(double a)
		{
			return Math.Sin(a);
		}

		private static double Cos(double a)
		{
			return Math.Cos(a);
		}

		private static int TrInt(double i)
		{
			return Convert.ToInt32(Math.Truncate(i));
		}

		private static double CalcMoonPhase(double k, int phi)
		{
			double T = k / 1236.85;
			double JDE = 2451550.09765 + 29.530588853 * k;
			double E = 1.0 + T * (-0.002516 + -7.4E-06 * T);
			double M = 2.5534 + 29.10535669 * k + T * T * (-2.18E-05 + -1.1E-07 * T);
			double M2 = 201.5643 + 385.81693528 * k + T * T * (0.0107438 + T * (1.239E-05 + -5.8E-08 * T));
			double F = 160.7108 + 390.67050274 * k + T * T * (-0.0016341 * T * (-2.27E-06 + 1.1E-08 * T));
			double O = 124.7746 - 1.5637558 * k + T * T * (0.0020691 + 2.15E-06 * T);
			double[] A = new double[15]
			{
				0.0,
				299.77 + 0.107408 * k - 0.009173 * T * T,
				251.88 + 0.016321 * k,
				251.83 + 26.651886 * k,
				349.42 + 36.412478 * k,
				84.66 + 18.206239 * k,
				141.74 + 53.303771 * k,
				207.14 + 2.453732 * k,
				154.84 + 7.30686 * k,
				34.52 + 27.261239 * k,
				207.19 + 0.121824 * k,
				291.34 + 1.844379 * k,
				161.72 + 24.198154 * k,
				239.56 + 25.513099 * k,
				331.55 + 3.592518 * k
			};
			M = ToRad(M);
			M2 = ToRad(M2);
			F = ToRad(F);
			O = ToRad(O);
			for (int i = 0; i < 15; i++)
			{
				A[i] = ToRad(A[i]);
			}
			switch (phi)
			{
			case 0:
				JDE = JDE - 0.4072 * Sin(M2) + 0.17241 * E * Sin(M) + 0.01608 * Sin(2.0 * M2) + 0.01039 * Sin(2.0 * F) + 0.00739 * E * Sin(M2 - M) - 0.00514 * E * Sin(M2 + M) + 0.00208 * E * E * Sin(2.0 * M) - 0.00111 * Sin(M2 - 2.0 * F) - 0.00057 * Sin(M2 + 2.0 * F) + 0.00056 * E * Sin(2.0 * M2 + M) - 0.00042 * Sin(3.0 * M2) + 0.00042 * E * Sin(M + 2.0 * F) + 0.00038 * E * Sin(M - 2.0 * F) - 0.00024 * E * Sin(2.0 * M2 - M) - 0.00017 * Sin(O) - 7E-05 * Sin(M2 + 2.0 * M) + 4E-05 * Sin(2.0 * M2 - 2.0 * F) + 4E-05 * Sin(3.0 * M) + 3E-05 * Sin(M2 + M - 2.0 * F) + 3E-05 * Sin(2.0 * M2 + 2.0 * F) - 3E-05 * Sin(M2 + M + 2.0 * F) + 3E-05 * Sin(M2 - M + 2.0 * F) - 2E-05 * Sin(M2 - M - 2.0 * F) - 2E-05 * Sin(3.0 * M2 + M) + 2E-05 * Sin(4.0 * M2);
				break;
			case 2:
				JDE = JDE - 0.40614 * Sin(M2) + 0.17302 * E * Sin(M) + 0.01614 * Sin(2.0 * M2) + 0.01043 * Sin(2.0 * F) + 0.00734 * E * Sin(M2 - M) - 0.00515 * E * Sin(M2 + M) + 0.00209 * E * E * Sin(2.0 * M) - 0.00111 * Sin(M2 - 2.0 * F) - 0.00057 * Sin(M2 + 2.0 * F) + 0.00056 * E * Sin(2.0 * M2 + M) - 0.00042 * Sin(3.0 * M2) + 0.00042 * E * Sin(M + 2.0 * F) + 0.00038 * E * Sin(M - 2.0 * F) - 0.00024 * E * Sin(2.0 * M2 - M) - 0.00017 * Sin(O) - 7E-05 * Sin(M2 + 2.0 * M) + 4E-05 * Sin(2.0 * M2 - 2.0 * F) + 4E-05 * Sin(3.0 * M) + 3E-05 * Sin(M2 + M - 2.0 * F) + 3E-05 * Sin(2.0 * M2 + 2.0 * F) - 3E-05 * Sin(M2 + M + 2.0 * F) + 3E-05 * Sin(M2 - M + 2.0 * F) - 2E-05 * Sin(M2 - M - 2.0 * F) - 2E-05 * Sin(3.0 * M2 + M) + 2E-05 * Sin(4.0 * M2);
				break;
			case 1:
			case 3:
			{
				JDE = JDE - 0.62801 * Sin(M2) + 0.17172 * E * Sin(M) - 0.01183 * E * Sin(M2 + M) + 0.00862 * Sin(2.0 * M2) + 0.00804 * Sin(2.0 * F) + 0.00454 * E * Sin(M2 - M) + 0.00204 * E * E * Sin(2.0 * M) - 0.0018 * Sin(M2 - 2.0 * F) - 0.0007 * Sin(M2 + 2.0 * F) - 0.0004 * Sin(3.0 * M2) - 0.00034 * E * Sin(2.0 * M2 - M) + 0.00032 * E * Sin(M + 2.0 * F) + 0.00032 * E * Sin(M - 2.0 * F) - 0.00028 * E * E * Sin(M2 + 2.0 * M) + 0.00027 * E * Sin(2.0 * M2 + M) - 0.00017 * Sin(O) - 5E-05 * Sin(M2 - M - 2.0 * F) + 4E-05 * Sin(2.0 * M2 + 2.0 * F) - 4E-05 * Sin(M2 + M + 2.0 * F) + 4E-05 * Sin(M2 - 2.0 * M) + 3E-05 * Sin(M2 + M - 2.0 * F) + 3E-05 * Sin(3.0 * M) + 2E-05 * Sin(2.0 * M2 - 2.0 * F) + 2E-05 * Sin(M2 - M + 2.0 * F) - 2E-05 * Sin(3.0 * M2 + M);
				double W = 0.00306 - 0.00038 * E * Cos(M) + 0.00026 * Cos(M2) - 2E-05 * Cos(M2 - M) + 2E-05 * Cos(M2 + M) + 2E-05 * Cos(2.0 * F);
				if (phi == 3)
				{
					W = 0.0 - W;
					JDE += W;
				}
				JDE = JDE + 0.000325 * Sin(A[1]) + 0.000165 * Sin(A[2]) + 0.000164 * Sin(A[3]) + 0.000126 * Sin(A[4]) + 0.00011 * Sin(A[5]) + 6.2E-05 * Sin(A[6]) + 6E-05 * Sin(A[7]) + 5.6E-05 * Sin(A[8]) + 4.7E-05 * Sin(A[9]) + 4.2E-05 * Sin(A[10]) + 4E-05 * Sin(A[11]) + 3.7E-05 * Sin(A[12]) + 3.5E-05 * Sin(A[13]) + 2.3E-05 * Sin(A[14]);
				break;
			}
			}
			return JDE;
		}

		private static double MoonPhaseByLunation(int lun, int phi)
		{
			double k = (double)lun + (double)phi / 4.0;
			return CalcMoonPhase(k, phi);
		}

		private static bool ObtainCurrentPhases(int phi, DateTime phaseTime)
		{
			double phaseJD = DatetoJD(new int[5] { phaseTime.Year, phaseTime.Month, phaseTime.Day, phaseTime.Hour, phaseTime.Minute });
			if (phaseJD - (double)todaysJulianDate >= 0.0)
			{
				return true;
			}
			return false;
		}

		private static double GetPhaseValue(double phaseNum, bool bAfter)
		{
			double phaseValue = -1.0;
			double[] phaseValues = new double[8] { 0.0, 0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5 };
			int idx = (int)phaseNum * 2;
			if (bAfter)
			{
				idx++;
			}
			if (idx < phaseValues.Length)
			{
				phaseValue = phaseValues[idx];
			}
			return phaseValue;
		}
	}
}

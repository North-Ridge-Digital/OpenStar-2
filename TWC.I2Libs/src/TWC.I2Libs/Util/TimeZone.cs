using System.ComponentModel;
using System.Runtime.InteropServices;
using System.Text.RegularExpressions;
using System;
using Microsoft.Win32;
using TWC.SE.Util.BackChannelEvents;
using TWC.SE.Util;
using TWC.Util.Logging;

namespace TWC.I2.Util
{
	public static class TimeZoneControl
	{

		[DllImport("user32.dll", CharSet = CharSet.Auto, SetLastError = true)]
		public static extern IntPtr SendMessageTimeout(IntPtr windowHandle, uint Msg, IntPtr wParam, IntPtr lParam, SendMessageTimeoutFlags flags, uint timeout, out IntPtr result);

		[DllImport("user32.dll", CharSet = CharSet.Auto, SetLastError = true)]
		public static extern bool SendNotifyMessage(IntPtr hWnd, uint msg, IntPtr wParam, IntPtr lParam);

		[DllImport("user32.dll", CharSet = CharSet.Auto, SetLastError = true)]
		public static extern uint RegisterWindowMessage(string message);

		public static bool SetTimeZone(string newTimeZoneStr)
		{
			OperatingSystem osInfo = Environment.OSVersion;
			if (osInfo.Version.Major > 5)
			{
				return SetDynamicTimeZone(newTimeZoneStr);
			}
			return SetPreVistaTimeZone(newTimeZoneStr);
		}

		public static bool SetPreVistaTimeZone(string newTimeZoneStr)
		{
			try
			{
				TimeZoneInfo.ClearCachedData();
				TimeZoneInformation newTimeZoneInformation = GetTimeZoneInformationFromString(newTimeZoneStr);
				TimeZoneInformation currentTimeZoneInformation = GetCurrentTimeZoneInformation();
				if (newTimeZoneInformation.Equals(currentTimeZoneInformation))
				{
					return false;
				}
				GetLocalAndUniversalSystemTime(newTimeZoneInformation, out var universalSystemTime, out var localSystemTime);
				if (!SetTimeZoneInformation(ref newTimeZoneInformation))
				{
					throw new Win32Exception();
				}
				SetRegistryForDstCheckBox(newTimeZoneInformation.daylightDate.month);
				SETools.SetSystemTime(ref universalSystemTime);
				SETools.SetLocalTime(ref localSystemTime);
				SendMessageTimeout();
				EventLogger.LogEvent(new IdentityChangeEvent("timeZone", currentTimeZoneInformation.standardName, newTimeZoneStr));
			}
			catch (TimeZoneNotFoundException ex)
			{
				Log.Error("Passed in timezone not found {0}, Exception: {1}", newTimeZoneStr, ex.ToString());
				return false;
			}
			catch (InvalidTimeZoneException ex2)
			{
				Log.Error("Unable to retrieve the {0} time zone. Exception {1}", newTimeZoneStr, ex2);
				return false;
			}
			catch (Exception ex3)
			{
				Log.Error("Unable to change the {0} time zone. Exception {1}", newTimeZoneStr, ex3);
				return false;
			}
			return true;
		}

		public static TimeZoneInformation GetTimeZoneInformationFromString(string timeZone)
		{
			if (Regex.IsMatch(timeZone, "^[^\\|]*\\|[^\\|]*\\|[^\\|]*\\|[^\\|]*\\|[^\\|]*\\|[^\\|]*\\|[^\\|]*$"))
			{
				return DecodeCustomTimeZoneStringAsTimeZoneInformation(timeZone);
			}
			return DecodeStandardTimeZoneStringAsTimeZoneInformation(timeZone);
		}

		public static TimeZoneInformation GetCurrentTimeZoneInformation()
		{
			GetTimeZoneInformation(out var tzi);
			return tzi;
		}

		private static void SetRegistryForDstCheckBox(int daylightMonth)
		{
			if (daylightMonth == 0)
			{
				Registry.SetValue("HKEY_LOCAL_MACHINE\\SYSTEM\\CurrentControlSet\\Control\\TimeZoneInformation", "DisableAutoDaylightTimeSet", 1);
			}
			else
			{
				Registry.SetValue("HKEY_LOCAL_MACHINE\\SYSTEM\\CurrentControlSet\\Control\\TimeZoneInformation", "DisableAutoDaylightTimeSet", 0);
			}
		}

		public static TimeZoneInformation DecodeStandardTimeZoneStringAsTimeZoneInformation(string name)
		{
			TimeZoneInformation tzi = default(TimeZoneInformation);
			RegistryKey timeZoneKeys = Registry.LocalMachine.OpenSubKey("SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Time Zones");
			bool success = false;
			string[] subKeyNames = timeZoneKeys.GetSubKeyNames();
			foreach (string zonekey in subKeyNames)
			{
				if (string.Compare(zonekey, name, ignoreCase: false) == 0)
				{
					RegistryKey myZone = timeZoneKeys.OpenSubKey(zonekey);
					byte[] b = (byte[])myZone.GetValue("TZI");
					REG_TZI_FORMAT regTzi = MarshalTziByteArrayToRegTimeZone(b);
					tzi.bias = regTzi.bias;
					tzi.daylightBias = regTzi.daylightBias;
					tzi.daylightDate = regTzi.daylightDate;
					tzi.daylightName = (string)myZone.GetValue("Dlt");
					tzi.standardBias = regTzi.standardBias;
					tzi.standardDate = regTzi.standardDate;
					tzi.standardName = (string)myZone.GetValue("Std");
					success = true;
					break;
				}
			}
			if (!success)
			{
				throw new NotSupportedTimeZoneException($"The received value \"{name}\" is not a supported TimeZone");
			}
			return tzi;
		}

		public static TimeZoneInformation DecodeCustomTimeZoneStringAsTimeZoneInformation(string encodedTZ)
		{
			string[] parts = encodedTZ.Split('|');
			if (parts.Length != 7)
			{
				throw new FormatException($"Encoded Time Zone String is not in the correct format {encodedTZ}");
			}
			return new TimeZoneInformation
			{
				bias = Convert.ToInt32(parts[0]),
				daylightBias = ((!string.IsNullOrEmpty(parts[1])) ? Convert.ToInt32(parts[1]) : 0),
				daylightDate = (string.IsNullOrEmpty(parts[2]) ? DecodeSystemDate("0:0:0:0:0:0:0:0") : DecodeSystemDate(parts[2])),
				daylightName = parts[3],
				standardBias = ((!string.IsNullOrEmpty(parts[4])) ? Convert.ToInt32(parts[4]) : 0),
				standardDate = (string.IsNullOrEmpty(parts[5]) ? DecodeSystemDate("0:0:0:0:0:0:0:0") : DecodeSystemDate(parts[5])),
				standardName = parts[6]
			};
		}

		public static bool SetDynamicTimeZone(string newTimeZoneStr)
		{
			try
			{
				TimeZoneInfo.ClearCachedData();
				DynamicTimeZoneInformation newDynamicTimeZoneInformation = GetDynamicTimeZoneFromString(newTimeZoneStr);
				TimeZoneInformation newTimeZoneInformation = GetTimeZoneInformationFromString(newTimeZoneStr);
				DynamicTimeZoneInformation oldTimeZone = GetDynamicTimeZone();
				if (newDynamicTimeZoneInformation.Equals(oldTimeZone))
				{
					return false;
				}
				GetLocalAndUniversalSystemTime(newTimeZoneInformation, out var universalSystemTime, out var localSystemTime);
				TokenPrivileges.EnablePrivilege("SeTimeZonePrivilege");
				bool success = SetDynamicTimeZoneInformation(ref newDynamicTimeZoneInformation);
				TokenPrivileges.DisablePrivilege("SeTimeZonePrivilege");
				if (!success)
				{
					throw new Win32Exception();
				}
				SETools.SetSystemTime(ref universalSystemTime);
				SETools.SetLocalTime(ref localSystemTime);
				SendMessageTimeout();
			}
			catch (TimeZoneNotFoundException ex)
			{
				Log.Error("Passed in timezone not found {0}, Exception: {1}", newTimeZoneStr, ex.ToString());
				return false;
			}
			catch (InvalidTimeZoneException ex2)
			{
				Log.Error("Unable to retrieve the {0} time zone. Exception {1}", newTimeZoneStr, ex2);
				return false;
			}
			catch (Exception ex3)
			{
				Log.Error("Unable to change the {0} time zone. Exception {1}", newTimeZoneStr, ex3);
			}
			return true;
		}

		public static DynamicTimeZoneInformation GetDynamicTimeZoneFromString(string timeZone)
		{
			if (Regex.IsMatch(timeZone, "^[^\\|]*\\|[^\\|]*\\|[^\\|]*\\|[^\\|]*\\|[^\\|]*\\|[^\\|]*\\|[^\\|]*$"))
			{
				return DecodeCustomStringAsDynamicTimeZoneInfo(timeZone);
			}
			return DecodeStandardTimeZoneStringAsDynamicTimeZoneInfo(timeZone);
		}

		public static DynamicTimeZoneInformation GetDynamicTimeZone()
		{
			GetDynamicTimeZoneInformation(out var tzi);
			return tzi;
		}

		public static DynamicTimeZoneInformation DecodeStandardTimeZoneStringAsDynamicTimeZoneInfo(string name)
		{
			TimeZoneInfo tzi = TimeZoneInfo.FindSystemTimeZoneById(name);
			DynamicTimeZoneInformation cpy = new DynamicTimeZoneInformation
			{
				bias = (int)(-1.0 * tzi.BaseUtcOffset.TotalMinutes)
			};
			TimeZoneInfo.AdjustmentRule[] rules = tzi.GetAdjustmentRules();
			if (tzi.SupportsDaylightSavingTime && rules.Length > 0)
			{
				cpy.daylightName = tzi.DaylightName;
				cpy.daylightBias = (int)(-1.0 * rules[0].DaylightDelta.TotalMinutes);
				cpy.dynamicDaylightTimeDisabled = false;
				TimeZoneInfo.AdjustmentRule[] array = rules;
				foreach (TimeZoneInfo.AdjustmentRule rule in array)
				{
					if (DateTime.Now >= rule.DateStart && DateTime.Now <= rule.DateEnd)
					{
						cpy.daylightDate = TransitionTimeToSystemTime(rule.DaylightTransitionStart, rule.DateStart.Year);
						cpy.standardDate = TransitionTimeToSystemTime(rule.DaylightTransitionEnd, rule.DateEnd.Year);
						break;
					}
				}
			}
			else
			{
				cpy.daylightName = "";
				cpy.dynamicDaylightTimeDisabled = true;
			}
			cpy.standardName = tzi.StandardName;
			cpy.timeZoneKeyName = tzi.StandardName;
			return cpy;
		}

		public static DynamicTimeZoneInformation DecodeCustomStringAsDynamicTimeZoneInfo(string encodedTZ)
		{
			string[] parts = encodedTZ.Split('|');
			if (parts.Length != 7)
			{
				throw new FormatException($"Encoded Time Zone String is not in the correct format {encodedTZ}");
			}
			DynamicTimeZoneInformation dynamicTzi = default(DynamicTimeZoneInformation);
			dynamicTzi.bias = Convert.ToInt32(parts[0]);
			dynamicTzi.daylightBias = ((!string.IsNullOrEmpty(parts[1])) ? Convert.ToInt32(parts[1]) : 0);
			dynamicTzi.daylightDate = (string.IsNullOrEmpty(parts[2]) ? DecodeSystemDate("0:0:0:0:0:0:0:0") : DecodeSystemDate(parts[2]));
			dynamicTzi.daylightName = parts[3];
			dynamicTzi.standardBias = ((!string.IsNullOrEmpty(parts[4])) ? Convert.ToInt32(parts[4]) : 0);
			dynamicTzi.standardDate = (string.IsNullOrEmpty(parts[5]) ? DecodeSystemDate("0:0:0:0:0:0:0:0") : DecodeSystemDate(parts[5]));
			dynamicTzi.standardName = parts[6];
			dynamicTzi.timeZoneKeyName = dynamicTzi.standardName;
			dynamicTzi.dynamicDaylightTimeDisabled = true;
			return dynamicTzi;
		}
		[Flags]
		public enum SendMessageTimeoutFlags : uint
		{
			SMTO_NORMAL = 0u,
			SMTO_BLOCK = 1u,
			SMTO_ABORTIFHUNG = 2u,
			SMTO_NOTIMEOUTIFNOTHUNG = 8u
		}

		private static IntPtr HWND_BROADCAST = (IntPtr)(-1);

		[DllImport("kernel32.dll", CharSet = CharSet.Auto)]
		private static extern int GetTimeZoneInformation(out TimeZoneInformation lpTimeZoneInformation);

		[DllImport("kernel32.dll", CharSet = CharSet.Auto, SetLastError = true)]
		private static extern bool SetTimeZoneInformation([In] ref TimeZoneInformation lpTimeZoneInformation);

		[DllImport("kernel32.dll", CharSet = CharSet.Auto, SetLastError = true)]
		private static extern int GetDynamicTimeZoneInformation(out DynamicTimeZoneInformation lpTimeZoneInformation);

		[DllImport("kernel32.dll", CharSet = CharSet.Auto)]
		private static extern bool SetDynamicTimeZoneInformation([In] ref DynamicTimeZoneInformation lpTimeZoneInformation);

		[DllImport("kernel32.dll", CharSet = CharSet.Auto, SetLastError = true)]
		private static extern bool SystemTimeToTzSpecificLocalTime(IntPtr lpTimeZoneInformation, [In] ref SETools.LOCALTIME lpUniversalTime, out SETools.LOCALTIME lpLocalTime);

		[DllImport("user32.dll", CharSet = CharSet.Auto, SetLastError = true)]
		private static extern IntPtr SendMessageTimeout(IntPtr hWnd, uint Msg, UIntPtr wParam, IntPtr lParam, SendMessageTimeoutFlags fuFlags, uint uTimeout, out UIntPtr lpdwResult);

		private static void SendMessageTimeout()
		{
			uint lMsg = RegisterWindowMessage("WM_SETTINGCHANGE");
			IntPtr broadcast = HWND_BROADCAST;
			IntPtr lRes = IntPtr.Zero;
			SendMessageTimeout(broadcast, lMsg, IntPtr.Zero, IntPtr.Zero, SendMessageTimeoutFlags.SMTO_ABORTIFHUNG, 1000u, out lRes);
		}

		private static void GetLocalAndUniversalSystemTime(TimeZoneInformation tmz, out SETools.LOCALTIME universalSystemTime, out SETools.LOCALTIME localSystemTime)
		{
			SETools.GetSystemTime(out universalSystemTime);
			IntPtr tmzPtr = IntPtr.Zero;
			try
			{
				int size = Marshal.SizeOf(typeof(TimeZoneInformation));
				tmzPtr = Marshal.AllocHGlobal(size);
				Marshal.StructureToPtr((object)tmz, tmzPtr, fDeleteOld: true);
				if (!SystemTimeToTzSpecificLocalTime(tmzPtr, ref universalSystemTime, out localSystemTime))
				{
					throw new Win32Exception();
				}
			}
			finally
			{
				Marshal.FreeHGlobal(tmzPtr);
			}
		}

		private static REG_TZI_FORMAT MarshalTziByteArrayToRegTimeZone(byte[] bytes)
		{
			IntPtr buffer = Marshal.AllocHGlobal(Marshal.SizeOf(typeof(REG_TZI_FORMAT)));
			REG_TZI_FORMAT tzi = default(REG_TZI_FORMAT);
			try
			{
				Marshal.Copy(bytes, 0, buffer, Marshal.SizeOf(typeof(REG_TZI_FORMAT)));
				return (REG_TZI_FORMAT)Marshal.PtrToStructure(buffer, typeof(REG_TZI_FORMAT));
			}
			finally
			{
				Marshal.FreeHGlobal(buffer);
			}
		}

		private static SYSTEMTIME DecodeSystemDate(string encodedDt)
		{
			string[] parts = encodedDt.Split(':');
			if (parts.Length != 8)
			{
				throw new FormatException($"Encoded SystemDate is not in the correct format {encodedDt}");
			}
			return new SYSTEMTIME
			{
				day = Convert.ToInt16(parts[0]),
				dayOfWeek = Convert.ToInt16(parts[1]),
				hour = Convert.ToInt16(parts[2]),
				milliseconds = Convert.ToInt16(parts[3]),
				minute = Convert.ToInt16(parts[4]),
				month = Convert.ToInt16(parts[5]),
				second = Convert.ToInt16(parts[6]),
				year = Convert.ToInt16(parts[7])
			};
		}

		private static SYSTEMTIME TransitionTimeToSystemTime(TimeZoneInfo.TransitionTime tt, int year)
		{
			SYSTEMTIME st = new SYSTEMTIME
			{
				month = (short)tt.Month
			};
			if (tt.IsFixedDateRule)
			{
				st.year = (short)year;
				st.day = (short)tt.Day;
			}
			else
			{
				st.year = 0;
				st.day = (short)tt.Week;
				st.dayOfWeek = (short)tt.DayOfWeek;
			}
			st.hour = (short)tt.TimeOfDay.Hour;
			st.minute = (short)tt.TimeOfDay.Minute;
			st.second = (short)tt.TimeOfDay.Second;
			st.milliseconds = (short)tt.TimeOfDay.Millisecond;
			return st;
		}
	}

	public class NotSupportedTimeZoneException : NotSupportedException
	{
		public NotSupportedTimeZoneException(string msg)
			: base(msg)
		{
		}
	}
}

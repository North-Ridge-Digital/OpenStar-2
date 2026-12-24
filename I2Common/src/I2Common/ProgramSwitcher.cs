using System;
using TWC.I2.Util;
using TWC.Tsii;
using TWC.Util.Logging;

namespace TWC.I2.Common
{
	public static class ProgramSwitcher
	{
		public enum SwitchProgramResults
		{
			SwitchProgramRc_OK = 0,
			SwitchProgramRc_NotNeeded = -1,
			SwitchProgramRc_BadPgm = 1,
			SwitchProgramRc_Timeout = 2,
			SwitchProgramRc_Error = 3
		}

		public static SwitchProgramResults lastProgramSwitchStatus = SwitchProgramResults.SwitchProgramRc_NotNeeded;

		private static int currentProgram = 0;

		private static int currentNielsenId = 0;

		private static SwitchProgramFlags flags = SwitchProgramFlags.SwitchProgramFlag_Broadcast | SwitchProgramFlags.SwitchProgramFlag_Nielsen;

		private static string I2TypeName;

		public static int CurrentProgram => currentProgram;

		public static string GetSwitchProgramResult()
		{
			return lastProgramSwitchStatus switch
			{
				SwitchProgramResults.SwitchProgramRc_OK => "Ok.", 
				SwitchProgramResults.SwitchProgramRc_NotNeeded => "Program already active", 
				SwitchProgramResults.SwitchProgramRc_BadPgm => "Program not found", 
				SwitchProgramResults.SwitchProgramRc_Timeout => "RPC timeout", 
				SwitchProgramResults.SwitchProgramRc_Error => "Other failure", 
				_ => "Unknown failure", 
			};
		}

		private static string SetI2TypeName(Config.HeadendProvisionEnum I2Type)
		{
			I2TypeName = "NOCARD";
			switch (I2Type)
			{
			case Config.HeadendProvisionEnum.I2HD:
				I2TypeName = "I2HD";
				break;
			case Config.HeadendProvisionEnum.I2JR:
				I2TypeName = "I2JR";
				break;
			case Config.HeadendProvisionEnum.I2XD:
				I2TypeName = "I2XD";
				break;
			}
			return I2TypeName;
		}

		public static SwitchProgramResults SwitchProgram(int nielsenId, int programId)
		{
			SwitchProgramResults rc;
			try
			{
				Board.setPlatform(SetI2TypeName(Config.Platform));
				Board board = new Board(Permissions.Control);
				VideoTimeCode tc = default(VideoTimeCode);
				DateTime startTime = DateTime.UtcNow + TimeSpan.FromMilliseconds(1000.0);
				tc.hour = (byte)startTime.Hour;
				tc.minute = (byte)startTime.Minute;
				tc.second = (byte)startTime.Second;
				Log.Info("SwitchProgram for {0}: nielsen id {1}, program id {2} - occurs in 1 sec", I2TypeName, nielsenId, programId);
				using (Switcher switcher = new Switcher(board, Permissions.Control))
				{
					rc = (SwitchProgramResults)switcher.SwitchProgram(flags, tc, nielsenId, programId);
				}
				if (rc == SwitchProgramResults.SwitchProgramRc_OK)
				{
					currentProgram = programId;
					currentNielsenId = nielsenId;
				}
			}
			catch (Exception ex)
			{
				Log.Error("SwitchProgram exception: {0}", ex.ToString());
				rc = SwitchProgramResults.SwitchProgramRc_Error;
			}
			lastProgramSwitchStatus = rc;
			return rc;
		}
	}
}

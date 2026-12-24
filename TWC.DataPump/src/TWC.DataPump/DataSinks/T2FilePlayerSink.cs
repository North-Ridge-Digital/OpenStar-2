using System.IO;
using System.Text;
using TWC.I2.Common;
using TWC.I2.Util;
using TWC.Tsii;
using TWC.Util.Logging;

namespace TWC.I2.DataPump.DataSinks
{
	internal class T2FilePlayerSink : IDataSink
	{
		public void Setup()
		{
		}

		public void Teardown()
		{
		}

		public void WriteData(ulong id, byte[] data)
		{
			string fileName = Encoding.Unicode.GetString(data);
			FilePlayerFmt fmt = Config.DefaultFileFormat;
			FilePlayerEnc enc = Config.DefaultFileEncoding;
			int prg = Config.DefaultProgram;
			if (fmt == FilePlayerFmt.FilePlayerFmt_Default)
			{
				fmt = FilePlayerFmt.FilePlayerFmt_Hd;
			}
			if (enc == FilePlayerEnc.FilePlayerEnc_Default)
			{
				enc = FilePlayerEnc.FilePlayerEnc_Mpeg2;
			}
			if (prg < 0)
			{
				prg = 1;
			}
			if (!File.Exists(fileName))
			{
				Log.Error("File does not exist:" + fileName);
				return;
			}
			Log.Info("Loading file {0}, fmt = {1}, enc = {2}, prg = {3}, id = {4}", fileName, fmt, enc, prg, id);
			using SafeBoard board = new SafeBoard();
			using FilePlayer filePlayer = new FilePlayer(board);
			filePlayer.loadFile(fileName, fmt, enc, prg, FilePlayerFlags.FilePlayerFlag_UseId, (uint)id);
		}
	}
}

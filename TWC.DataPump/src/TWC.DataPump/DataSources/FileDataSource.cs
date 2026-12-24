using System.IO;
using System.Text;
using System;
using TWC.I2.Common;
using TWC.Util.Logging;

namespace TWC.I2.DataPump.DataSources
{
	public class FileDataSource : IDataSource
	{
		public const int DefaultBlockSize = 32768;

		private const int TransportStreamPacketSize = 188;

		private const byte TransportStreamFileSignature1 = 71;

		private const byte TransportStreamFileSignature2 = 16;

		private const ushort PreparedMarker = 32768;

		private const int EndingNullPackets = 0;

		private const ushort PaddingPacketPid = 8191;

		private static readonly ushort[] FlowControlProgramIds = new ushort[2] { 481, 482 };

		private int blockSize;

		private byte[] chunk;

		private Stream fs;

		private int paddingPacketsNeeded;

		private bool copySentBytesToFile;

		private Stream debuggingFile;

		public int BlockSize
		{
			get
			{
				if (blockSize == 0)
				{
					blockSize = 32768;
				}
				return blockSize;
			}
			set
			{
				if (value != blockSize)
				{
					if (value < 1)
					{
						throw new ArgumentException("The BlockSize cannot be less than 1.");
					}
					blockSize = value;
					chunk = null;
				}
			}
		}

		public string Filename { get; private set; }

		public ulong Id { get; private set; }

		public Data ReadData()
		{
			byte[] retval = null;
			ulong retid = 0uL;
			try
			{
				while (retval == null)
				{
					WaitForFile();
					if (SafeBoard.UseFilePlayer)
					{
						retval = Encoding.Unicode.GetBytes(Filename);
						retid = Id;
						ResetFile();
						continue;
					}
					byte[] safeChunk = chunk ?? (chunk = new byte[BlockSize]);
					int maxRead = safeChunk.Length;
					int numRead = 0;
					if (fs == null)
					{
						fs = File.OpenRead(Filename);
						numRead = fs.Read(safeChunk, 0, 188);
						Log.Debug("read file chunk, max size = {0}, offset = {1}, actual bytes = {2}", 188, 0, numRead);
						if (numRead <= 0)
						{
							Log.Debug("Prematurely done processing file {0}", Filename);
							ResetFile();
							continue;
						}
						if (FileNeedsFlowControl(Filename, safeChunk, 0, numRead))
						{
							int offset = 0;
							ushort[] flowControlProgramIds = FlowControlProgramIds;
							foreach (ushort pid in flowControlProgramIds)
							{
								BuildNullTransportPackets(safeChunk, offset, 1, (ushort)(pid | 0x8000));
								offset += 188;
							}
							numRead = offset;
							paddingPacketsNeeded = 0;
							fs.Seek(0L, SeekOrigin.Begin);
						}
						else
						{
							paddingPacketsNeeded = 0;
						}
					}
					numRead += fs.Read(safeChunk, numRead, maxRead - numRead);
					Log.Debug("read file chunk, max size = {0}, offset = {1}, actual bytes = {2}", maxRead - numRead, numRead, numRead);
					if (numRead > 0)
					{
						retval = new byte[numRead];
						Array.Copy(safeChunk, retval, numRead);
					}
					else if (paddingPacketsNeeded > 0)
					{
						retval = new byte[paddingPacketsNeeded * 188];
						BuildNullTransportPackets(retval, 0, paddingPacketsNeeded, 8191);
						paddingPacketsNeeded = 0;
					}
					else
					{
						Log.Debug("Done processing file {0}", Filename);
						ResetFile();
					}
					if (!copySentBytesToFile || retval == null)
					{
						continue;
					}
					try
					{
						if (debuggingFile == null)
						{
							string debuggingFilename = "C:\\TEMP\\" + Path.GetFileNameWithoutExtension(Filename) + "_P1" + Path.GetExtension(Filename);
							debuggingFile = File.Create(debuggingFilename);
							Log.Debug("Dumping to {0}", debuggingFilename);
						}
						if (debuggingFile != null)
						{
							debuggingFile.Write(retval, 0, retval.Length);
						}
					}
					catch (Exception ex)
					{
						Log.Debug("Error writing to debugging file: ", ex.Message);
					}
				}
			}
			catch (Exception ex2)
			{
				retval = null;
				Log.Error("Error processing file {0}: {1}", Filename, ex2.Message);
				ResetFile();
			}
			if (retval != null)
			{
				return new Data(retid, retval);
			}
			return null;
		}

		public void Setup()
		{
		}

		public void Teardown()
		{
			ResetFile();
		}

		private void WaitForFile()
		{
			if (fs != null)
			{
				return;
			}
			Log.Info("waiting for source file");
			DataPumpApp.FileNameEntry entry = DataPumpApp.WaitForFile();
			Filename = entry.FileName;
			Id = entry.Id;
			Log.Info("processing source file: {0}", Filename);
			if (!Filename.Contains("|"))
			{
				Log.Debug("full path is \"{0}\"", Path.GetFullPath(Filename));
				string updateFile = Filename + ".temp";
				if (File.Exists(updateFile))
				{
					Log.Debug("Moving temp file {0} to destination {1}", updateFile, Filename);
					File.Delete(Filename);
					File.Move(updateFile, Filename);
				}
			}
		}

		public void ResetFile()
		{
			if (fs != null)
			{
				fs.Close();
				fs.Dispose();
			}
			fs = null;
			Filename = string.Empty;
			if (debuggingFile != null)
			{
				debuggingFile.Close();
				debuggingFile.Dispose();
				debuggingFile = null;
			}
		}

		private static bool FileNeedsFlowControl(string filename, byte[] buffer, int offset, int length)
		{
			if (length < 188 || buffer[offset] != 71)
			{
				Log.Warning("File " + filename + " is not a transport stream");
				return false;
			}
			ushort pid = GetTransportPacketPid(buffer, offset);
			if ((pid & 0x8000) != 0)
			{
				Log.Info("File {0} already has flow-control packets", filename);
				return false;
			}
			Log.Info("File {0} needs flow-control packets", filename);
			return true;
		}

		private static void BuildNullTransportPackets(byte[] packet, int packetOffset, int count, ushort pid)
		{
			while (count-- > 0)
			{
				packet[packetOffset++] = 71;
				packet[packetOffset++] = (byte)(pid >> 8);
				packet[packetOffset++] = (byte)(pid & 0xFF);
				packet[packetOffset++] = 16;
				for (int i = 4; i < 188; i++)
				{
					packet[packetOffset++] = byte.MaxValue;
				}
			}
		}

		private static ushort GetTransportPacketPid(byte[] packet, int packetOffset)
		{
			ushort msb = packet[packetOffset + 1];
			ushort lsb = packet[packetOffset + 2];
			return (ushort)((msb << 8) | lsb);
		}
	}
}

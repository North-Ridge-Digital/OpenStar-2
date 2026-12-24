using System;
using System.IO;
using ICSharpCode.SharpZipLib.Zip;

namespace TWC.SE.Util.Zip;

public class ZipFileDataSource : IStaticDataSource
{
	private class ZipEntyStream : Stream
	{
		private Stream zipStream;

		private long length;

		private long pos;

		public override bool CanRead => true;

		public override bool CanSeek => false;

		public override bool CanWrite => false;

		public override long Length => length;

		public override long Position
		{
			get
			{
				return pos;
			}
			set
			{
				throw new Exception("The method or operation is not implemented.");
			}
		}

		public ZipEntyStream(ZipFile zipFile, ZipEntry e)
		{
			pos = 0L;
			length = e.Size;
			zipStream = zipFile.GetInputStream(e);
		}

		public override void Flush()
		{
			throw new Exception("The method or operation is not implemented.");
		}

		public override long Seek(long offset, SeekOrigin origin)
		{
			throw new Exception("The method or operation is not implemented.");
		}

		public override void SetLength(long value)
		{
			throw new Exception("The method or operation is not implemented.");
		}

		public override int Read(byte[] buffer, int offset, int count)
		{
			int num = zipStream.Read(buffer, offset, count);
			pos += num;
			return num;
		}

		public override void Write(byte[] buffer, int offset, int count)
		{
			throw new Exception("The method or operation is not implemented.");
		}
	}

	private ZipEntyStream stream;

	public ZipFileDataSource(ZipFile zipFile, ZipEntry e)
	{
		stream = new ZipEntyStream(zipFile, e);
	}

	public Stream GetSource()
	{
		return stream;
	}
}

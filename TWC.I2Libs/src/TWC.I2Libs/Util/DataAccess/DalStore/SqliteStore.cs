using System.Collections.Generic;
using System.Data.SQLite;
using System.Data;
using System.IO;
using System.Text.RegularExpressions;
using System.Text;
using System.Threading;
using System.Xml;
using System;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.Util.DataAccess.DalStore
{
	public class SqliteStore : AbtsractDalStore
	{
		private const int CompThreshold = 1000;

		private readonly SQLiteCommand _bulkInsCmd;

		private readonly SQLiteParameter _bulkInsParmExpiration;

		private readonly SQLiteParameter _bulkInsParmKey;

		private readonly SQLiteParameter _bulkInsParmComp;

		private readonly SQLiteParameter _bulkInsParmXml;

		private readonly string dbFile;

		private readonly string lastCorruptDbFile;

		private SQLiteConnection _dbConnection;

		private readonly SQLiteCommand _delCmd;

		private readonly SQLiteParameter _delParmKey;

		private readonly DataRecordDescriptor _descriptor;

		private readonly SQLiteCommand _getCmd;

		private readonly SQLiteParameter _getParmExpiration;

		private readonly SQLiteParameter _getParmKey;

		private readonly SQLiteCommand _updCmd;

		private readonly SQLiteParameter _updParmExpiration;

		private readonly SQLiteParameter _updParmKey;

		private readonly SQLiteParameter _updParmComp;

		private readonly SQLiteParameter _updParmXml;

		public SqliteStore(string recordType, DataRecordDescriptor desc)
		{
			dbFile = Path.Combine(Config.DataAccessLayerRoot, recordType);
			lastCorruptDbFile = Path.Combine(Path.GetDirectoryName(dbFile), Path.GetFileNameWithoutExtension(dbFile) + ".CorruptedFile" + Path.GetExtension(dbFile));
			OpenAndInitDb();
			_getCmd = new SQLiteCommand("SELECT xml,compressed FROM datarecords WHERE key = ? AND (expiration IS NULL OR expiration > ?)", _dbConnection);
			_getParmKey = _getCmd.CreateParameter();
			_getParmKey.ParameterName = "key";
			_getParmExpiration = _getCmd.CreateParameter();
			_getParmExpiration.ParameterName = "expiration";
			_getCmd.Parameters.Add(_getParmKey);
			_getCmd.Parameters.Add(_getParmExpiration);
			_bulkInsCmd = new SQLiteCommand("INSERT INTO datarecords (key, compressed, xml, expiration) VALUES (?, ?, ?, ?)", _dbConnection);
			_bulkInsParmKey = _bulkInsCmd.CreateParameter();
			_bulkInsParmKey.ParameterName = "key";
			_bulkInsParmComp = _bulkInsCmd.CreateParameter();
			_bulkInsParmComp.ParameterName = "compressed";
			_bulkInsParmXml = _bulkInsCmd.CreateParameter();
			_bulkInsParmXml.ParameterName = "xml";
			_bulkInsParmExpiration = _bulkInsCmd.CreateParameter();
			_bulkInsParmExpiration.ParameterName = "expiration";
			_bulkInsCmd.Parameters.Add(_bulkInsParmKey);
			_bulkInsCmd.Parameters.Add(_bulkInsParmComp);
			_bulkInsCmd.Parameters.Add(_bulkInsParmXml);
			_bulkInsCmd.Parameters.Add(_bulkInsParmExpiration);
			_updCmd = new SQLiteCommand("UPDATE datarecords SET Xml = ?, Compressed = ?, Expiration = ? WHERE Key = ?", _dbConnection);
			_updParmXml = _updCmd.CreateParameter();
			_updParmXml.ParameterName = "xml";
			_updParmComp = _updCmd.CreateParameter();
			_updParmComp.ParameterName = "compressed";
			_updParmExpiration = _updCmd.CreateParameter();
			_updParmExpiration.ParameterName = "Expiration";
			_updParmKey = _updCmd.CreateParameter();
			_updParmKey.ParameterName = "Key";
			_updCmd.Parameters.Add(_updParmXml);
			_updCmd.Parameters.Add(_updParmComp);
			_updCmd.Parameters.Add(_updParmExpiration);
			_updCmd.Parameters.Add(_updParmKey);
			_delCmd = new SQLiteCommand("DELETE FROM datarecords WHERE key = ?", _dbConnection);
			_delParmKey = _delCmd.CreateParameter();
			_delCmd.Parameters.Add(_delParmKey);
			_descriptor = desc;
		}

		protected void OpenAndInitDb()
		{
			string connStr = $"data source={dbFile}; Cache Size=250; page size=32768;Synchronous=Full;";
			try
			{
				int maxRetries = 4;
				int retryIdleTime = 200;
				RetryLoop(delegate
				{
					_dbConnection = new SQLiteConnection(connStr);
					_dbConnection.Open();
				}, delegate(int rc)
				{
					Log.Debug("SqliteStore.OpenAndInitDb().OnBusy() - Retry # {0}", rc);
				}, delegate(int rc)
				{
					Log.Debug("SqliteStore.OpenAndInitDb().OnRetrySuccess() - Success on retry # {0}", rc);
				}, maxRetries, retryIdleTime);
				InitDb();
			}
			catch (SQLiteException ex)
			{
				if (ex.ErrorCode == SQLiteErrorCode.Corrupt || ex.ErrorCode == SQLiteErrorCode.NotADatabase)
				{
					RecreateDatabase("Failed during OpenAndInitDb()", ex);
					Log.Warning("SqliteStore.OpenAndInitDb() on '{0}' - Database required recreate during Open. \r\nEx: {1}", _dbConnection.ConnectionString, ex);
					return;
				}
				throw new SqliteStoreException("Failure creating and opening db connStr", connStr, ex);
			}
			catch (Exception ie)
			{
				throw new SqliteStoreException("Failure creating and opening db", connStr, ie);
			}
		}

		protected override void DisposeManaged()
		{
			_bulkInsCmd.Dispose();
			_getCmd.Dispose();
			_delCmd.Dispose();
			_updCmd.Dispose();
			_dbConnection.Close();
			_dbConnection.Dispose();
			_descriptor.Dispose();
		}

		public override string Get(string key, DateTime expiration, bool bAllFieldsRequired, Dictionary<string, string> dicPlaylistValues)
		{
			_getParmKey.Value = key;
			_getParmExpiration.Value = expiration.ToFileTimeUtc();
			using (SQLiteDataReader r = ExecuteReader(_getCmd))
			{
				try
				{
					if (r.HasRows)
					{
						string xml = r.GetValue(0).ToString();
						return ((bool)r.GetValue(1)) ? Compression.DeflateUncompress(xml) : xml;
					}
				}
				catch (SQLiteException ex)
				{
					if (ex.ErrorCode == SQLiteErrorCode.Corrupt)
					{
						RecreateDatabase(GenSqlCommandLogText(_getCmd), ex);
					}
					throw new SqliteStoreException(GenSqlCommandLogText(_getCmd), _dbConnection, ex);
				}
			}
			return null;
		}

		public override void Store(XmlElement record)
		{
			if (record.Name != _descriptor.DataType)
			{
				throw new DataAccessException("Attempt to store '{0}' as a '{1}' -- NO NO.", record.Name, _descriptor.DataType);
			}
			string key = DataAccessLayer.GetKey(record, _descriptor);
			DateTime? expiration = DataAccessLayer.GetExpiration(record, _descriptor);
			_bulkInsParmExpiration.Value = null;
			_updParmExpiration.Value = null;
			if (expiration.HasValue)
			{
				_bulkInsParmExpiration.Value = expiration.Value.ToFileTimeUtc();
				_updParmExpiration.Value = _bulkInsParmExpiration.Value;
			}
			SQLiteParameter bulkInsParmKey = _bulkInsParmKey;
			object value = (_updParmKey.Value = key);
			bulkInsParmKey.Value = value;
			SQLiteParameter bulkInsParmComp = _bulkInsParmComp;
			object value2 = (_updParmComp.Value = false);
			bulkInsParmComp.Value = value2;
			string xml = record.OuterXml;
			if (xml.Length > 1000)
			{
				xml = Compression.DeflateCompress(xml);
				SQLiteParameter bulkInsParmComp2 = _bulkInsParmComp;
				object value3 = (_updParmComp.Value = true);
				bulkInsParmComp2.Value = value3;
			}
			SQLiteParameter bulkInsParmXml = _bulkInsParmXml;
			object value4 = (_updParmXml.Value = xml);
			bulkInsParmXml.Value = value4;
			if (RunNonQuery(_updCmd) == 0)
			{
				RunNonQuery(_bulkInsCmd);
			}
		}

		public override void StoreData(IEnumerable<XmlElement> records)
		{
			using SQLiteTransaction trans = _dbConnection.BeginTransaction();
			try
			{
				base.StoreData(records);
				trans.Commit();
			}
			catch (Exception ex)
			{
				TryRollbackAndThrowSqliteStoreException(trans, "SqliteStore.StoreData() Failure", ex);
			}
		}

		public override void StoreData(string fileName)
		{
			string attachCmd = $"attach database \"{fileName}\" as record_updates";
			try
			{
				RunNonQuery(attachCmd);
				RunNonQuery("INSERT OR REPLACE INTO datarecords SELECT * from record_updates.datarecords");
			}
			finally
			{
				RunNonQuery("DETACH DATABASE record_updates");
			}
		}

		public override List<string> GetAllKeys()
		{
			string sql = "SELECT key FROM datarecords";
			using SQLiteDataReader r = ExecuteReader(sql);
			List<string> results = new List<string>();
			try
			{
				while (r.Read())
				{
					results.Add(r.GetString(0));
				}
				return results;
			}
			catch (SQLiteException ex)
			{
				if (ex.ErrorCode == SQLiteErrorCode.Corrupt)
				{
					RecreateDatabase(GenSqlCommandLogText(sql), ex);
				}
				throw new SqliteStoreException(GenSqlCommandLogText(sql), _dbConnection, ex);
			}
		}

		public override void Truncate()
		{
			RunNonQuery("DELETE FROM datarecords");
		}

		public override void Clear()
		{
		}

		public override void Clean()
		{
			base.Clean();
			string cmd = $"DELETE FROM datarecords where expiration IS NOT NULL AND expiration < {DateTime.Now.ToFileTimeUtc()}";
			RunNonQuery(cmd);
		}

		public override void Delete(string key)
		{
			_delParmKey.Value = key;
			RunNonQuery(_delCmd);
		}

		public override void DeleteKeys(IEnumerable<string> keys)
		{
			using SQLiteTransaction trans = _dbConnection.BeginTransaction();
			try
			{
				base.DeleteKeys(keys);
				trans.Commit();
			}
			catch (Exception ex)
			{
				TryRollbackAndThrowSqliteStoreException(trans, "SqliteStore.DeleteKeys() Failure", ex);
			}
		}

		private void InitDb()
		{
			DataRow[] r = _dbConnection.GetSchema("Tables").Select("Table_Name = 'datarecords'");
			if (r.Length <= 0)
			{
				RunNonQuery("CREATE TABLE datarecords (key varchar(50) primary key not null, compressed bool not null, expiration datetime, xml text not null)");
			}
		}

		private SQLiteDataReader ExecuteReader(string query)
		{
			using SQLiteCommand cmd = new SQLiteCommand(query, _dbConnection);
			return ExecuteReader(cmd);
		}

		private SQLiteDataReader ExecuteReader(SQLiteCommand cmd)
		{
			SQLiteDataReader rdr = null;
			try
			{
				RetryLoop(delegate
				{
					rdr = cmd.ExecuteReader();
				}, delegate(int rc)
				{
					Log.Debug("SqliteStore.ExecuteReader().OnBusy() - Retry # {0}", rc);
				}, delegate(int rc)
				{
					Log.Debug("SqliteStore.ExecuteReader().OnRetrySuccess() - Success on retry # {0}", rc);
				});
				return rdr;
			}
			catch (SQLiteException ex)
			{
				if (ex.ErrorCode == SQLiteErrorCode.Corrupt)
				{
					RecreateDatabase(GenSqlCommandLogText(cmd), ex);
				}
				throw new SqliteStoreException(GenSqlCommandLogText(cmd), _dbConnection, ex);
			}
			catch (Exception ie)
			{
				throw new SqliteStoreException(GenSqlCommandLogText(cmd), _dbConnection, ie);
			}
		}

		private int RunNonQuery(string command)
		{
			using SQLiteCommand cmd = new SQLiteCommand(command, _dbConnection);
			return RunNonQuery(cmd);
		}

		private int RunNonQuery(SQLiteCommand cmd)
		{
			int result = 0;
			try
			{
				RetryLoop(delegate
				{
					result = cmd.ExecuteNonQuery();
				}, delegate(int rc)
				{
					Log.Debug("SqliteStore.RunNonQuery().OnBusy() - Retry # {0}", rc);
				}, delegate(int rc)
				{
					Log.Debug("SqliteStore.RunNonQuery().OnRetrySuccess() - Success on retry # {0}", rc);
				});
				return result;
			}
			catch (SQLiteException ex)
			{
				if (ex.ErrorCode == SQLiteErrorCode.Corrupt)
				{
					RecreateDatabase(GenSqlCommandLogText(cmd), ex);
				}
				throw new SqliteStoreException(GenSqlCommandLogText(cmd), _dbConnection, ex);
			}
			catch (Exception ie)
			{
				throw new SqliteStoreException(GenSqlCommandLogText(cmd), _dbConnection, ie);
			}
		}

		private void RetryLoop(Action<int> sqlWork, Action<int> onBusyNotification, Action<int> onRetrySuccessNotification, int maxRetries = 5, int retryIdleTime = 1000)
		{
			if (sqlWork == null)
			{
				throw new ArgumentNullException("sqlWork");
			}
			bool done = false;
			int retryCntr = 0;
			Random rnd = new Random();
			do
			{
				try
				{
					sqlWork(retryCntr);
					done = true;
				}
				catch (SQLiteException ex)
				{
					if (ex.ErrorCode != SQLiteErrorCode.Busy && ex.ErrorCode != SQLiteErrorCode.Locked && (ex.ErrorCode != SQLiteErrorCode.CantOpen || !File.Exists(dbFile)))
					{
						throw ex;
					}
					if (retryCntr++ > maxRetries)
					{
						throw new SqliteStoreException($"Exceeded Retry limit, {maxRetries}, while executing sql command", _dbConnection);
					}
					if (onBusyNotification != null)
					{
						try
						{
							onBusyNotification(retryCntr);
						}
						catch
						{
						}
					}
					Thread.Sleep(rnd.Next(100, retryIdleTime));
				}
			}
			while (!done);
			if (retryCntr > 0 && onRetrySuccessNotification != null)
			{
				try
				{
					onRetrySuccessNotification(retryCntr);
				}
				catch
				{
				}
			}
		}

		private string GenSqlCommandLogText(string sql)
		{
			return $"SQLCommand: {sql}";
		}

		private string GenSqlCommandLogText(SQLiteCommand cmd)
		{
			return GenSqlCommandLogText(cmd, null);
		}

		private string GenSqlCommandLogText(SQLiteCommand cmd, string appendText)
		{
			StringBuilder sb = new StringBuilder();
			sb.AppendFormat("SQLCommand: {0} / '{1}'", cmd.CommandType, cmd.CommandText).AppendLine();
			if (cmd.Parameters.Count > 0)
			{
				sb.AppendLine("With Parameters...");
				foreach (SQLiteParameter p in cmd.Parameters)
				{
					if (p.Value == null)
					{
						sb.AppendFormat("{0} = null", p.ParameterName).AppendLine();
					}
					else
					{
						sb.AppendFormat("{0} = {1}", p.ParameterName, LimitLen(p.Value.ToString(), 100)).AppendLine();
					}
				}
			}
			if (!string.IsNullOrEmpty(appendText))
			{
				sb.AppendLine(appendText);
			}
			return sb.ToString();
		}

		private string LimitLen(string s, int maxLen)
		{
			if (!string.IsNullOrEmpty(s) && s.Length >= maxLen)
			{
				return s.Substring(0, Math.Min(s.Length, maxLen)) + "...";
			}
			return s;
		}

		private void RecreateDatabase(string exMsg, Exception originalEx)
		{
			try
			{
				_dbConnection.Close();
				int corrCntr = 1;
				string[] corruptedFiles = Directory.GetFiles(Path.GetDirectoryName(lastCorruptDbFile), Path.GetFileName(lastCorruptDbFile) + "*");
				if (corruptedFiles.Length > 0)
				{
					Regex re = new Regex("^.*\\.CorruptedFile([\\d])*$");
					Match m = re.Match(corruptedFiles[0]);
					corrCntr = ((!m.Success || !int.TryParse(m.Groups[1].Value, out corrCntr)) ? 1 : (corrCntr + 1));
					File.Delete(corruptedFiles[0]);
				}
				File.Move(dbFile, lastCorruptDbFile + corrCntr);
				_dbConnection.Open();
				InitDb();
			}
			catch (Exception recreateException)
			{
				throw new SqliteStoreExceptionRecreateDb(exMsg, _dbConnection, originalEx, recreateException);
			}
		}

		private void TryRollbackAndThrowSqliteStoreException(SQLiteTransaction trans, string msg, Exception ex)
		{
			try
			{
				trans.Rollback();
				throw new SqliteStoreException("DB Rollback due to: " + msg, _dbConnection, ex);
			}
			catch (Exception rollBackException)
			{
				throw new SqliteStoreExceptionWithRollbackFailure(msg, _dbConnection, ex, rollBackException);
			}
		}
	}

	public class SqliteStoreException : Exception
	{
		public string dbConnString;

		public SqliteStoreException(string msg, SQLiteConnection conn)
			: base(msg)
		{
			dbConnString = conn.ToString();
		}

		public SqliteStoreException(string msg, SQLiteConnection conn, Exception ie)
			: base(msg, ie)
		{
			dbConnString = conn.ToString();
		}

		public SqliteStoreException(string msg, string connStr, Exception ie)
			: base(msg, ie)
		{
			dbConnString = connStr;
		}
	}

	public class SqliteStoreExceptionWithRollbackFailure : SqliteStoreException
	{

		public SqliteStoreExceptionWithRollbackFailure(string msg, SQLiteConnection conn, Exception ie, Exception rollBackException)
			: base(msg, conn, ie)
		{
			RollBackException = rollBackException;
		}

		public SqliteStoreExceptionWithRollbackFailure(string msg, string connStr, Exception ie, Exception rollBackException)
			: base(msg, connStr, ie)
		{
			RollBackException = rollBackException;
		}
		public Exception RollBackException;

		public override string Message => base.Message + "\r\nRollback Exception: " + RollBackException.Message;

		public override string ToString()
		{
			return base.ToString() + "\r\nRollback Exception: " + RollBackException.ToString();
		}
	}

	public class SqliteStoreExceptionRecreateDb : SqliteStoreException
	{

		public SqliteStoreExceptionRecreateDb(string msg, SQLiteConnection conn, Exception ie, Exception recreateException)
			: base(msg, conn, ie)
		{
			RecreateException = recreateException;
		}

		public SqliteStoreExceptionRecreateDb(string msg, string connStr, Exception ie, Exception recreateException)
			: base(msg, connStr, ie)
		{
			RecreateException = recreateException;
		}
		public Exception RecreateException;

		public override string Message => base.Message + "\r\nRecreate Db Exception: " + RecreateException.Message;

		public override string ToString()
		{
			return base.ToString() + "\r\nRecreate Db Exception: " + RecreateException.ToString();
		}
	}
}

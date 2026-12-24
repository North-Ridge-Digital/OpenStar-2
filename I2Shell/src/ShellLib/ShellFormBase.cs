using System.Globalization;
using System.ServiceModel;
using System.Windows.Forms;
using System;
using Microsoft.Win32;
using TWC.I2.WCF;

namespace ShellLib
{
	public class ShellFormBase : Form
	{
		public event EventHandler<EventArgs> SessionLocked;

		public event EventHandler<EventArgs> SessionUnlocked;

		public ShellFormBase()
		{
			SessionSwitchEventHandler value = delegate(object s, SessionSwitchEventArgs e)
			{
				switch (e.Reason)
				{
				case SessionSwitchReason.SessionLock:
					OnSessionLock();
					break;
				case SessionSwitchReason.SessionUnlock:
					OnSessionUnlock();
					break;
				}
			};
			SystemEvents.SessionSwitch += value;
			SystemEvents.TimeChanged += delegate
			{
				CultureInfo.CurrentCulture.ClearCachedData();
				TimeZoneInfo.ClearCachedData();
			};
			SystemEvents.SessionEnded += delegate(object s, SessionEndedEventArgs e)
			{
				if (e.Reason == SessionEndReasons.SystemShutdown)
				{
					CallI2ToStop();
				}
			};
			SystemEvents.SessionEnding += delegate(object s, SessionEndingEventArgs e)
			{
				if (e.Reason == SessionEndReasons.SystemShutdown)
				{
					CallI2ToStop();
				}
			};
		}

		protected static void CallI2ToStop()
		{
			try
			{
				using ChannelFactory<II2Service> factory = new ChannelFactory<II2Service>(new NetTcpBinding(), new EndpointAddress(new Uri("net.tcp://localhost:12005/I2Service")));
				II2Service service = factory.CreateChannel();
				service.ReceiveShutdownEvent();
			}
			catch
			{
			}
		}

		public void OnSessionLock()
		{
			Tools.Timer1.Stop();
			Tools.ClientIdleHandler.Close();
			if (this.SessionLocked != null)
			{
				this.SessionLocked(this, null);
			}
		}

		public void OnSessionUnlock()
		{
			Tools.ClientIdleHandler.Start();
			Tools.Timer1.Start();
			if (this.SessionUnlocked != null)
			{
				this.SessionUnlocked(this, null);
			}
		}
	}
}

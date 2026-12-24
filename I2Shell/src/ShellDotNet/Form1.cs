using System.Collections.Generic;
using System.ComponentModel;
using System.Configuration;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Threading;
using System.Windows.Forms;
using System;
using ShellLib;

namespace ShellDotNet
{
	public class Form1 : ShellFormBase
	{

		protected override void Dispose(bool disposing)
		{
			if (disposing && components != null)
			{
				components.Dispose();
			}
			base.Dispose(disposing);
		}
		private delegate void RemoveListItem(ToolStripMenuItem i);

		private static readonly object Locker = new object();

		private readonly Dictionary<string, Process> runningProcesses = new Dictionary<string, Process>();

		private readonly RemoveListItem removeListItem;

		private IContainer components;

		private MenuStrip menuStrip1;

		private ToolStripMenuItem testToolStripMenuItem;

		private ToolStripMenuItem test21ToolStripMenuItem;

		private ToolStripMenuItem asdfToolStripMenuItem;

		private ToolStripMenuItem asdfToolStripMenuItem1;

		private ImageList imageList1;

		private MenuStrip menuStrip2;

		private Panel panel1;

		private ClockControl clockControl1;

		public Form1()
		{
			InitializeComponent();
			SuspendLayout();
			EventHandler<EventArgs> value = delegate
			{
				clockControl1.TmrRefresh.Stop();
			};
			base.SessionLocked += value;
			base.SessionUnlocked += delegate
			{
				clockControl1.TmrRefresh.Start();
			};
			panel1.Size = new Size(Screen.PrimaryScreen.Bounds.Width - 80, 40);
			ResumeLayout(performLayout: false);
			PerformLayout();
			InitConfigItems();
			SendToBack();
			base.Click += delegate
			{
				SendToBack();
			};
			removeListItem = RemoveListItemMethod;
			Tools.EnableTimeout();
			OnSessionUnlock();
		}

		private void InitializeComponent()
		{
			this.components = new System.ComponentModel.Container();
			System.ComponentModel.ComponentResourceManager resources = new System.ComponentModel.ComponentResourceManager(typeof(ShellDotNet.Form1));
			this.menuStrip1 = new System.Windows.Forms.MenuStrip();
			this.testToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
			this.test21ToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
			this.asdfToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
			this.asdfToolStripMenuItem1 = new System.Windows.Forms.ToolStripMenuItem();
			this.imageList1 = new System.Windows.Forms.ImageList(this.components);
			this.menuStrip2 = new System.Windows.Forms.MenuStrip();
			this.panel1 = new System.Windows.Forms.Panel();
			this.clockControl1 = new ShellDotNet.ClockControl();
			this.panel1.SuspendLayout();
			base.SuspendLayout();
			this.menuStrip1.AllowItemReorder = true;
			this.menuStrip1.AutoSize = false;
			this.menuStrip1.BackColor = System.Drawing.Color.Transparent;
			this.menuStrip1.Dock = System.Windows.Forms.DockStyle.None;
			this.menuStrip1.Font = new System.Drawing.Font("Segoe UI", 14f);
			this.menuStrip1.LayoutStyle = System.Windows.Forms.ToolStripLayoutStyle.Flow;
			this.menuStrip1.Location = new System.Drawing.Point(0, 0);
			this.menuStrip1.MinimumSize = new System.Drawing.Size(80, 40);
			this.menuStrip1.Name = "menuStrip1";
			this.menuStrip1.RenderMode = System.Windows.Forms.ToolStripRenderMode.System;
			this.menuStrip1.Size = new System.Drawing.Size(80, 40);
			this.menuStrip1.TabIndex = 0;
			this.menuStrip1.Text = "menuStrip1";
			this.testToolStripMenuItem.Name = "testToolStripMenuItem";
			this.testToolStripMenuItem.Size = new System.Drawing.Size(152, 22);
			this.testToolStripMenuItem.Text = "test";
			this.test21ToolStripMenuItem.Name = "test21ToolStripMenuItem";
			this.test21ToolStripMenuItem.Size = new System.Drawing.Size(152, 22);
			this.test21ToolStripMenuItem.Text = "test21";
			this.asdfToolStripMenuItem.Name = "asdfToolStripMenuItem";
			this.asdfToolStripMenuItem.Size = new System.Drawing.Size(152, 22);
			this.asdfToolStripMenuItem.Text = "asdf";
			this.asdfToolStripMenuItem1.Name = "asdfToolStripMenuItem1";
			this.asdfToolStripMenuItem1.Size = new System.Drawing.Size(152, 22);
			this.asdfToolStripMenuItem1.Text = "asdf";
			this.imageList1.ImageStream = (System.Windows.Forms.ImageListStreamer)resources.GetObject("imageList1.ImageStream");
			this.imageList1.TransparentColor = System.Drawing.Color.Transparent;
			this.imageList1.Images.SetKeyName(0, "Control-Panel.ico");
			this.imageList1.Images.SetKeyName(1, "IE.ico");
			this.imageList1.Images.SetKeyName(2, "reg.ico");
			this.imageList1.Images.SetKeyName(3, "CP.ico");
			this.imageList1.Images.SetKeyName(4, "DD 07.ico");
			this.imageList1.Images.SetKeyName(5, "User 01.ico");
			this.imageList1.Images.SetKeyName(6, "User 15.ico");
			this.imageList1.Images.SetKeyName(7, "Clock.ico");
			this.imageList1.Images.SetKeyName(8, "ps.jpg");
			this.imageList1.Images.SetKeyName(9, "BareTail2.gif");
			this.imageList1.Images.SetKeyName(10, "putty.jpg");
			this.imageList1.Images.SetKeyName(11, "Net.ico");
			this.imageList1.Images.SetKeyName(12, "HD.ico");
			this.imageList1.Images.SetKeyName(13, "Display.ico");
			this.imageList1.Images.SetKeyName(14, "wireshark.jpg");
			this.imageList1.Images.SetKeyName(15, "Display 47.ico");
			this.imageList1.Images.SetKeyName(16, "ps.jpg");
			this.imageList1.Images.SetKeyName(17, "putty.jpg");
			this.imageList1.Images.SetKeyName(18, "start.ico");
			this.imageList1.Images.SetKeyName(19, "TWC_i2a.bmp");
			this.imageList1.Images.SetKeyName(20, "TWC_i2a.png");
			this.imageList1.Images.SetKeyName(21, "Window 34.ico");
			this.imageList1.Images.SetKeyName(22, "CP 15.ico");
			this.imageList1.Images.SetKeyName(23, "Folder 017.ico");
			this.imageList1.Images.SetKeyName(24, "Folder 014.ico");
			this.imageList1.Images.SetKeyName(25, "CP 30.ico");
			this.imageList1.Images.SetKeyName(26, "Window 34.ico");
			this.imageList1.Images.SetKeyName(27, "chameleon-pencil-200.png");
			this.imageList1.Images.SetKeyName(28, "ScheduledTasks.ico");
			this.imageList1.Images.SetKeyName(29, "favicon.ico");
			this.imageList1.Images.SetKeyName(30, "services.png");
			this.imageList1.Images.SetKeyName(31, "services_icon.png");
			this.menuStrip2.AllowItemReorder = true;
			this.menuStrip2.BackColor = System.Drawing.Color.Transparent;
			this.menuStrip2.Dock = System.Windows.Forms.DockStyle.Left;
			this.menuStrip2.Font = new System.Drawing.Font("Segoe UI", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 0);
			this.menuStrip2.LayoutStyle = System.Windows.Forms.ToolStripLayoutStyle.Flow;
			this.menuStrip2.Location = new System.Drawing.Point(0, 0);
			this.menuStrip2.Name = "menuStrip2";
			this.menuStrip2.RenderMode = System.Windows.Forms.ToolStripRenderMode.Professional;
			this.menuStrip2.ShowItemToolTips = true;
			this.menuStrip2.Size = new System.Drawing.Size(6, 40);
			this.menuStrip2.TabIndex = 1;
			this.menuStrip2.Text = "menuStrip2";
			this.panel1.BackColor = System.Drawing.Color.Transparent;
			this.panel1.Controls.Add(this.clockControl1);
			this.panel1.Controls.Add(this.menuStrip2);
			this.panel1.Location = new System.Drawing.Point(83, 0);
			this.panel1.Name = "panel1";
			this.panel1.Size = new System.Drawing.Size(717, 40);
			this.panel1.TabIndex = 2;
			this.clockControl1.Location = new System.Drawing.Point(609, 3);
			this.clockControl1.Name = "clockControl1";
			this.clockControl1.Size = new System.Drawing.Size(105, 31);
			this.clockControl1.TabIndex = 2;
			base.AutoScaleMode = System.Windows.Forms.AutoScaleMode.None;
			base.AutoSizeMode = System.Windows.Forms.AutoSizeMode.GrowAndShrink;
			this.BackColor = System.Drawing.SystemColors.Control;
			this.BackgroundImageLayout = System.Windows.Forms.ImageLayout.Center;
			base.ClientSize = new System.Drawing.Size(800, 40);
			base.ControlBox = false;
			base.Controls.Add(this.panel1);
			base.Controls.Add(this.menuStrip1);
			this.DoubleBuffered = true;
			base.FormBorderStyle = System.Windows.Forms.FormBorderStyle.None;
			base.MainMenuStrip = this.menuStrip1;
			this.MinimumSize = new System.Drawing.Size(40, 40);
			base.Name = "Form1";
			base.Opacity = 0.9;
			base.ShowIcon = false;
			base.ShowInTaskbar = false;
			base.SizeGripStyle = System.Windows.Forms.SizeGripStyle.Hide;
			base.StartPosition = System.Windows.Forms.FormStartPosition.Manual;
			this.Text = "Form1";
			this.panel1.ResumeLayout(false);
			this.panel1.PerformLayout();
			base.ResumeLayout(false);
		}

		private void RemoveListItemMethod(ToolStripMenuItem i)
		{
			menuStrip2.Items.Remove(i);
		}

		protected override void OnClosing(CancelEventArgs e)
		{
			e.Cancel = true;
		}

		private void InitConfigItems()
		{
			string sectionName = "MenuStrip32";
			if (Win32.Is64Bit())
			{
				sectionName = "MenuStrip64";
			}
			MenuStripConfigSection menuStripSection = (MenuStripConfigSection)ConfigurationManager.GetSection(sectionName);
			Dictionary<string, List<MenuItem>> categorizedEntries = new Dictionary<string, List<MenuItem>>();
			List<MenuItem> listItems = new List<MenuItem>();
			CategorizeEntries(menuStripSection, categorizedEntries, listItems);
			ToolStripMenuItem start = new ToolStripMenuItem("Start", LoadImage("start.ico"));
			menuStrip1.Items.Add(start);
			foreach (string key in categorizedEntries.Keys)
			{
				ToolStripMenuItem tsmi = new ToolStripMenuItem(key);
				start.DropDownItems.Add(tsmi);
				List<MenuItem> links = categorizedEntries[key];
				int linkCount = 0;
				foreach (MenuItem link in links)
				{
					EventHandler handler = delegate(object o, EventArgs e)
					{
						ToolStripMenuItem obj = (ToolStripMenuItem)o;
						MenuItem item = listItems.Find((MenuItem i) => i.Text == obj.Text);
						try
						{
							if (ReceivePositiveConfirmation(item))
							{
								Process[] processes = Process.GetProcesses();
								HandeButtonClick(item);
								Thread.Sleep(250);
								AddRemoveToolstripIcon(item, processes);
							}
						}
						catch (Exception ex)
						{
							MessageBox.Show(ex.Message, "Error", MessageBoxButtons.OK, MessageBoxIcon.Hand);
						}
					};
					tsmi.DropDownItems.Add(link.Text, LoadImage(link), handler);
					linkCount++;
				}
				if (linkCount == 0)
				{
					start.DropDownItems.Remove(tsmi);
				}
			}
		}

		private static void HandeButtonClick(MenuItem item)
		{
			Process process = null;
			if (item.Text.ToLower().Contains("reboot"))
			{
				SendMessageToI2(reboot: true);
			}
			else if (item.Text.ToLower().Contains("shutdown"))
			{
				SendMessageToI2(reboot: false);
			}
			else
			{
				process = Process.Start(item.Prog, item.Args);
			}
			try
			{
				process?.WaitForInputIdle(5000);
			}
			catch (InvalidOperationException)
			{
			}
		}

		private static void SendMessageToI2(bool reboot)
		{
			if (!Tools.ShutdownAndReboot(reboot))
			{
				string msg = $"failed to InitiateSystemShutdownEx for restart. Win32Error = {Marshal.GetLastWin32Error()}";
				MessageBox.Show(msg);
			}
			ShellFormBase.CallI2ToStop();
		}

		private static bool ReceivePositiveConfirmation(MenuItem item)
		{
			if (item.Confirm)
			{
				string msg = $"Please confirm launch of {item.Text}";
				if (MessageBox.Show(msg, "Confirmation", MessageBoxButtons.OKCancel) != DialogResult.OK)
				{
					return false;
				}
			}
			return true;
		}

		private void AddRemoveToolstripIcon(MenuItem item, IEnumerable<Process> processesBefore)
		{
			Process[] processesAfter = Process.GetProcesses();
			IEnumerable<Process> newProcs = from p in processesAfter.Except(processesBefore, new ProcessComparer())
				where !p.HasExited
				select p;
			try
			{
				Process tag = newProcs.First();
				tag.EnableRaisingEvents = true;
				tag.Exited += delegate
				{
					RemoveIcon();
				};
				AddIcon(item, tag);
			}
			catch (InvalidOperationException)
			{
			}
		}

		private void AddIcon(MenuItem item, Process tag)
		{
			lock (Locker)
			{
				int sameTypeCount = runningProcesses.Keys.Count((string p) => p.StartsWith(item.Text));
				string linkName = ((sameTypeCount > 0) ? (item.Text + "(" + sameTypeCount + ")") : item.Text);
				if (tag != null)
				{
					runningProcesses.Add(linkName, tag);
					ToolStripMenuItem toolStripMenuItem = new ToolStripMenuItem();
					toolStripMenuItem.Image = LoadImage(item);
					toolStripMenuItem.Tag = tag;
					ToolStripMenuItem runningItem = toolStripMenuItem;
					runningItem.Click += RunningItemClick;
					menuStrip2.Items.Add(runningItem);
				}
			}
		}

		private void RemoveIcon()
		{
			List<ToolStripMenuItem> toRemoveMenuItem = new List<ToolStripMenuItem>();
			foreach (ToolStripMenuItem tsi in menuStrip2.Items)
			{
				Process proc = (Process)tsi.Tag;
				if (proc != null && proc.HasExited)
				{
					toRemoveMenuItem.Add(tsi);
					IEnumerable<KeyValuePair<string, Process>> procs = runningProcesses.Where((KeyValuePair<string, Process> p) => p.Value.Equals(proc));
					try
					{
						string procKey = procs.First().Key;
						runningProcesses.Remove(procKey);
					}
					catch (InvalidOperationException)
					{
					}
				}
			}
			toRemoveMenuItem.ForEach(delegate(ToolStripMenuItem i)
			{
				menuStrip2.Invoke(removeListItem, i);
			});
			toRemoveMenuItem.Clear();
		}

		private static void RunningItemClick(object sender, EventArgs e)
		{
			ToolStripMenuItem item = (ToolStripMenuItem)sender;
			if (item.Tag != null)
			{
				Process proc = (Process)item.Tag;
				if (Win32.IsIconic(proc.MainWindowHandle))
				{
					Win32.ShowWindow(proc.MainWindowHandle, 9);
				}
				Win32.SetForegroundWindow(proc.MainWindowHandle);
			}
		}

		private Image LoadImage(string icon)
		{
			Image img = null;
			if (!string.IsNullOrEmpty(icon))
			{
				img = imageList1.Images[icon];
				if (img == null)
				{
					try
					{
						img = Image.FromFile(Path.Combine(Path.Combine(Environment.CurrentDirectory, "images"), icon));
					}
					catch
					{
						return null;
					}
				}
			}
			return img;
		}

		private Image LoadImage(MenuItem link)
		{
			return LoadImage(link.Icon);
		}

		private static void CategorizeEntries(MenuStripConfigSection section, IDictionary<string, List<MenuItem>> categorizedEntries, ICollection<MenuItem> listItems)
		{
			foreach (MenuItem menuItem in section.MenuRootItems.Cast<MenuItem>())
			{
				listItems.Add(menuItem);
				string cat = menuItem.Category;
				if (categorizedEntries.ContainsKey(cat))
				{
					categorizedEntries[cat].Add(menuItem);
					continue;
				}
				List<MenuItem> list = new List<MenuItem>();
				list.Add(menuItem);
				List<MenuItem> items = list;
				categorizedEntries.Add(cat, items);
			}
		}
	}
}

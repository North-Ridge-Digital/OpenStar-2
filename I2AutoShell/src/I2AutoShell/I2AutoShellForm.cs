using System.ComponentModel;
using System.Drawing;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Windows.Forms;
using System;
using Microsoft.Win32;

namespace I2AutoShell
{
	public class I2AutoShellForm : Form
	{

		protected override void Dispose(bool disposing)
		{
			if (disposing && components != null)
			{
				components.Dispose();
			}
			base.Dispose(disposing);
		}
		private const int SPI_SETDESKWALLPAPER = 20;

		private const int SPIF_UPDATEINIFILE = 1;

		private const int SPIF_SENDWININICHANGE = 2;

		private readonly string _BGFile = "backgroundI2Auto.jpg";

		private IContainer components;

		[DllImport("user32.dll", CharSet = CharSet.Auto)]
		private static extern bool SystemParametersInfo(uint uAction, uint uParam, string lpvParam, uint fWinIni);

		public I2AutoShellForm()
		{
			InitializeComponent();
			base.Visible = false;
		}

		private void InitializeComponent()
		{
			base.SuspendLayout();
			base.AutoScaleDimensions = new System.Drawing.SizeF(6f, 13f);
			base.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
			base.ClientSize = new System.Drawing.Size(284, 262);
			base.MaximizeBox = false;
			base.Name = "I2AutoShellForm";
			base.StartPosition = System.Windows.Forms.FormStartPosition.CenterScreen;
			this.Text = "I2AutoShell";
			base.WindowState = System.Windows.Forms.FormWindowState.Minimized;
			base.Load += new System.EventHandler(I2AutoShellForm_Load);
			base.ResumeLayout(false);
		}

		private bool SetDesktopImage()
		{
			try
			{
				DirectoryInfo exeDirInfo = new FileInfo(Assembly.GetExecutingAssembly().Location).Directory;
				string imagePathName = Path.Combine(exeDirInfo.FullName, _BGFile);
				if (!File.Exists(imagePathName))
				{
					return false;
				}
				RegistryKey rk = Registry.CurrentUser.OpenSubKey("Control Panel\\Desktop", writable: true);
				rk.SetValue("WallpaperStyle", "2");
				rk.SetValue("TileWallpaper", "0");
				rk.Close();
				SystemParametersInfo(20u, 0u, imagePathName, 3u);
			}
			catch (Exception)
			{
				return false;
			}
			return true;
		}

		private void I2AutoShellForm_Load(object sender, EventArgs e)
		{
			Hide();
			SetDesktopImage();
		}
	}
}

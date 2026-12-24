using System.ComponentModel;
using System.Drawing;
using System.Windows.Forms;
using ShellLib;

namespace IExplore
{
	public class IExplore : ShellFormBase
	{
		private IContainer components;

		private WebBrowser webBrowser1;

		public IExplore(string[] args)
		{
			InitializeComponent();
			webBrowser1.AllowNavigation = true;
			string url = "http://google.com";
			if (args != null && args.Length > 0)
			{
				url = args[0];
			}
			webBrowser1.Navigate(url);
			webBrowser1.Refresh();
			webBrowser1.PreviewKeyDown += delegate(object o, PreviewKeyDownEventArgs e)
			{
				if (e.KeyCode == Keys.F5)
				{
					webBrowser1.Refresh();
				}
			};
			if (args == null || args.Length > 1)
			{
				base.ControlBox = false;
				base.FormBorderStyle = FormBorderStyle.None;
				base.MaximizeBox = false;
				base.MinimizeBox = false;
				base.ShowIcon = false;
				base.ShowInTaskbar = false;
				base.WindowState = FormWindowState.Maximized;
				base.Click += delegate
				{
					SendToBack();
				};
				Tools.EnableTimeout();
			}
		}

		protected override void Dispose(bool disposing)
		{
			if (disposing && components != null)
			{
				components.Dispose();
			}
			base.Dispose(disposing);
		}

		private void InitializeComponent()
		{
			System.ComponentModel.ComponentResourceManager resources = new System.ComponentModel.ComponentResourceManager(typeof(global::IExplore.IExplore));
			this.webBrowser1 = new System.Windows.Forms.WebBrowser();
			base.SuspendLayout();
			this.webBrowser1.AllowWebBrowserDrop = false;
			this.webBrowser1.Dock = System.Windows.Forms.DockStyle.Fill;
			this.webBrowser1.Location = new System.Drawing.Point(0, 0);
			this.webBrowser1.MinimumSize = new System.Drawing.Size(20, 20);
			this.webBrowser1.Name = "webBrowser1";
			this.webBrowser1.Size = new System.Drawing.Size(994, 889);
			this.webBrowser1.TabIndex = 0;
			this.webBrowser1.WebBrowserShortcutsEnabled = false;
			base.AutoScaleDimensions = new System.Drawing.SizeF(6f, 13f);
			base.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
			base.ClientSize = new System.Drawing.Size(994, 889);
			base.Controls.Add(this.webBrowser1);
			base.Icon = (System.Drawing.Icon)resources.GetObject("$this.Icon");
			base.Name = "IExplore";
			this.Text = "Remote Management";
			base.ResumeLayout(false);
		}
	}
}

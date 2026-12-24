using System.ComponentModel;
using System.Diagnostics;
using System.Drawing;
using System.Windows.Forms;
using System;

namespace ShellDotNet
{
	public class ClockControl : UserControl
	{

		public ClockControl()
		{
			InitializeComponent();
		}
		private IContainer components;

		private Label lblClockText;

		public Timer TmrRefresh;

		protected override void Dispose(bool disposing)
		{
			if (disposing && components != null)
			{
				components.Dispose();
			}
			base.Dispose(disposing);
		}

		private void Timer1Tick(object sender, EventArgs e)
		{
			lblClockText.Text = DateTime.Now.ToLongTimeString();
		}

		private void ClockControlLoad(object sender, EventArgs e)
		{
			TmrRefresh.Start();
		}

		private void InitializeComponent()
		{
			this.components = new System.ComponentModel.Container();
			this.TmrRefresh = new System.Windows.Forms.Timer(this.components);
			this.lblClockText = new System.Windows.Forms.Label();
			base.SuspendLayout();
			this.TmrRefresh.Tick += new System.EventHandler(Timer1Tick);
			this.lblClockText.Anchor = System.Windows.Forms.AnchorStyles.Top | System.Windows.Forms.AnchorStyles.Bottom | System.Windows.Forms.AnchorStyles.Left | System.Windows.Forms.AnchorStyles.Right;
			this.lblClockText.Font = new System.Drawing.Font("Microsoft Sans Serif", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 0);
			this.lblClockText.Location = new System.Drawing.Point(0, 0);
			this.lblClockText.Name = "lblClockText";
			this.lblClockText.Size = new System.Drawing.Size(102, 31);
			this.lblClockText.TabIndex = 0;
			this.lblClockText.Text = "label1";
			this.lblClockText.TextAlign = System.Drawing.ContentAlignment.MiddleCenter;
			this.lblClockText.Click += new System.EventHandler(OnClickOpenClockControl);
			base.AutoScaleDimensions = new System.Drawing.SizeF(6f, 13f);
			base.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
			base.Controls.Add(this.lblClockText);
			base.Name = "ClockControl";
			base.Size = new System.Drawing.Size(105, 31);
			base.Load += new System.EventHandler(ClockControlLoad);
			base.ResumeLayout(false);
		}

		private void OnClickOpenClockControl(object sender, EventArgs e)
		{
			Process.Start("control.exe", "timedate.cpl");
		}
	}
}

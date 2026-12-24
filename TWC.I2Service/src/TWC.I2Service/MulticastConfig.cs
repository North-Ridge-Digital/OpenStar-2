using System.Collections.Generic;
using System.ComponentModel;
using System.Drawing;
using System.IO;
using System.Windows.Forms;
using System.Xml;
using System;

namespace TWC.I2.I2Service
{
	public class MulticastConfig : Form
	{

		public MulticastConfig()
		{
			InitializeComponent();
		}

		protected override void Dispose(bool disposing)
		{
			if (disposing && components != null)
			{
				components.Dispose();
			}
			base.Dispose(disposing);
		}
		private const string ALT_VOLATILE_ROOT = "altVolatileRoot";

		private IContainer components;

		private Panel panel1;

		private PictureBox pictureBox1;

		private Label label1;

		private Button cmdNext;

		private Label label2;

		private Label label3;

		private Label label4;

		private Label label5;

		private TableLayoutPanel tableLayoutPanel1;

		private Panel panel2;

		private Label label6;

		public List<Multicast> Multicasts = new List<Multicast>();

		private string targetDir;

		private XmlDocument configDoc;

		public string TargetDir
		{
			get
			{
				return targetDir;
			}
			set
			{
				targetDir = value;
			}
		}

		private void InitializeComponent()
		{
			System.ComponentModel.ComponentResourceManager resources = new System.ComponentModel.ComponentResourceManager(typeof(TWC.I2.I2Service.MulticastConfig));
			this.panel1 = new System.Windows.Forms.Panel();
			this.pictureBox1 = new System.Windows.Forms.PictureBox();
			this.label1 = new System.Windows.Forms.Label();
			this.cmdNext = new System.Windows.Forms.Button();
			this.label2 = new System.Windows.Forms.Label();
			this.label3 = new System.Windows.Forms.Label();
			this.label4 = new System.Windows.Forms.Label();
			this.label5 = new System.Windows.Forms.Label();
			this.tableLayoutPanel1 = new System.Windows.Forms.TableLayoutPanel();
			this.panel2 = new System.Windows.Forms.Panel();
			this.label6 = new System.Windows.Forms.Label();
			this.panel1.SuspendLayout();
			((System.ComponentModel.ISupportInitialize)this.pictureBox1).BeginInit();
			this.panel2.SuspendLayout();
			base.SuspendLayout();
			this.panel1.BackColor = System.Drawing.Color.White;
			this.panel1.Controls.Add(this.pictureBox1);
			this.panel1.Controls.Add(this.label1);
			this.panel1.Dock = System.Windows.Forms.DockStyle.Top;
			this.panel1.Location = new System.Drawing.Point(0, 0);
			this.panel1.Name = "panel1";
			this.panel1.Size = new System.Drawing.Size(494, 68);
			this.panel1.TabIndex = 0;
			this.pictureBox1.Image = (System.Drawing.Image)resources.GetObject("pictureBox1.Image");
			this.pictureBox1.Location = new System.Drawing.Point(432, 5);
			this.pictureBox1.Name = "pictureBox1";
			this.pictureBox1.Size = new System.Drawing.Size(50, 50);
			this.pictureBox1.SizeMode = System.Windows.Forms.PictureBoxSizeMode.StretchImage;
			this.pictureBox1.TabIndex = 1;
			this.pictureBox1.TabStop = false;
			this.label1.AutoSize = true;
			this.label1.Font = new System.Drawing.Font("Microsoft Sans Serif", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 0);
			this.label1.Location = new System.Drawing.Point(13, 13);
			this.label1.Name = "label1";
			this.label1.Size = new System.Drawing.Size(336, 20);
			this.label1.TabIndex = 0;
			this.label1.Text = "Configure MsgIngester Multicast Options";
			this.cmdNext.Location = new System.Drawing.Point(389, 345);
			this.cmdNext.Name = "cmdNext";
			this.cmdNext.Size = new System.Drawing.Size(92, 23);
			this.cmdNext.TabIndex = 8;
			this.cmdNext.Text = "Next >";
			this.cmdNext.UseVisualStyleBackColor = true;
			this.cmdNext.Click += new System.EventHandler(cmdNext_Click);
			this.label2.AutoSize = true;
			this.label2.Location = new System.Drawing.Point(14, 88);
			this.label2.Name = "label2";
			this.label2.Size = new System.Drawing.Size(201, 13);
			this.label2.TabIndex = 1;
			this.label2.Text = "Configure additional MsgIngester options.";
			this.label3.AutoSize = true;
			this.label3.Location = new System.Drawing.Point(16, 17);
			this.label3.Name = "label3";
			this.label3.Size = new System.Drawing.Size(89, 13);
			this.label3.TabIndex = 2;
			this.label3.Text = "Multicast address";
			this.label4.AutoSize = true;
			this.label4.Location = new System.Drawing.Point(189, 17);
			this.label4.Name = "label4";
			this.label4.Size = new System.Drawing.Size(26, 13);
			this.label4.TabIndex = 4;
			this.label4.Text = "Port";
			this.label5.AutoSize = true;
			this.label5.Location = new System.Drawing.Point(318, 17);
			this.label5.Name = "label5";
			this.label5.Size = new System.Drawing.Size(38, 13);
			this.label5.TabIndex = 6;
			this.label5.Text = "Priority";
			this.tableLayoutPanel1.ColumnCount = 4;
			this.tableLayoutPanel1.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 40f));
			this.tableLayoutPanel1.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 30f));
			this.tableLayoutPanel1.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 15f));
			this.tableLayoutPanel1.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 15f));
			this.tableLayoutPanel1.Location = new System.Drawing.Point(19, 33);
			this.tableLayoutPanel1.Name = "tableLayoutPanel1";
			this.tableLayoutPanel1.RowCount = 2;
			this.tableLayoutPanel1.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Percent, 50f));
			this.tableLayoutPanel1.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Percent, 50f));
			this.tableLayoutPanel1.Size = new System.Drawing.Size(429, 99);
			this.tableLayoutPanel1.TabIndex = 9;
			this.panel2.AutoScroll = true;
			this.panel2.Controls.Add(this.label6);
			this.panel2.Controls.Add(this.label5);
			this.panel2.Controls.Add(this.tableLayoutPanel1);
			this.panel2.Controls.Add(this.label4);
			this.panel2.Controls.Add(this.label3);
			this.panel2.Location = new System.Drawing.Point(17, 118);
			this.panel2.Name = "panel2";
			this.panel2.Size = new System.Drawing.Size(464, 221);
			this.panel2.TabIndex = 10;
			this.label6.AutoSize = true;
			this.label6.Location = new System.Drawing.Point(380, 17);
			this.label6.Name = "label6";
			this.label6.Size = new System.Drawing.Size(82, 13);
			this.label6.TabIndex = 10;
			this.label6.Text = "Alt Volatile Root";
			base.AutoScaleDimensions = new System.Drawing.SizeF(6f, 13f);
			base.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
			base.ClientSize = new System.Drawing.Size(494, 380);
			base.Controls.Add(this.panel2);
			base.Controls.Add(this.label2);
			base.Controls.Add(this.cmdNext);
			base.Controls.Add(this.panel1);
			base.FormBorderStyle = System.Windows.Forms.FormBorderStyle.FixedSingle;
			base.MaximizeBox = false;
			base.MinimizeBox = false;
			base.Name = "MulticastConfig";
			base.StartPosition = System.Windows.Forms.FormStartPosition.CenterParent;
			this.Text = "Setup";
			base.Load += new System.EventHandler(MulticastConfig_Load);
			this.panel1.ResumeLayout(false);
			this.panel1.PerformLayout();
			((System.ComponentModel.ISupportInitialize)this.pictureBox1).EndInit();
			this.panel2.ResumeLayout(false);
			this.panel2.PerformLayout();
			base.ResumeLayout(false);
			base.PerformLayout();
		}

		private void cmdNext_Click(object sender, EventArgs e)
		{
			XmlNodeList l = configDoc.SelectNodes("/Config/MsgIngester/Multicast");
			if (l != null)
			{
				for (int x = 0; x < l.Count; x++)
				{
					XmlNode node = l[x];
					node.Attributes["address"].Value = Multicasts[x].Address.Text;
					node.Attributes["port"].Value = Multicasts[x].Port.Text;
					SetBoolAttrib(x, node, "priority");
					SetBoolAttrib(x, node, "altVolatileRoot");
				}
			}
			configDoc.Save(Path.Combine(TargetDir, "Config\\I2AppConfig.xml"));
			base.DialogResult = DialogResult.OK;
		}

		private void SetBoolAttrib(int x, XmlNode node, string name)
		{
			if (Multicasts[x].AltVolatileRoot.Checked)
			{
				XmlAttribute attr = node.Attributes[name];
				if (attr == null)
				{
					XmlAttribute altAttr = configDoc.CreateAttribute(name);
					node.Attributes.Append(altAttr);
				}
				node.Attributes[name].Value = "true";
			}
			else
			{
				XmlAttribute attr2 = node.Attributes["altVolatileRoot"];
				if (attr2 != null)
				{
					node.Attributes.Remove(attr2);
				}
			}
		}

		private void MulticastConfig_Load(object sender, EventArgs e)
		{
			configDoc = new XmlDocument();
			configDoc.Load(Path.Combine(TargetDir, "Config\\I2AppConfig.xml"));
			XmlNodeList l = configDoc.SelectNodes("/Config/MsgIngester/Multicast");
			if (l == null)
			{
				return;
			}
			foreach (XmlNode node in l)
			{
				string Address = node.Attributes["address"].InnerText;
				TextBox addrTB = new TextBox();
				addrTB.Text = Address;
				tableLayoutPanel1.Controls.Add(addrTB);
				string Port = node.Attributes["port"].InnerText;
				TextBox portTB = new TextBox();
				portTB.Text = Port;
				tableLayoutPanel1.Controls.Add(portTB);
				bool priority = false;
				XmlAttribute priNode = node.Attributes["priority"];
				if (priNode != null && !string.IsNullOrEmpty(priNode.InnerText))
				{
					priority = Convert.ToBoolean(priNode.InnerText);
				}
				CheckBox priCB = new CheckBox();
				priCB.Checked = priority;
				tableLayoutPanel1.Controls.Add(priCB);
				bool altVolatile = false;
				XmlAttribute altVolatileNode = node.Attributes["altVolatileRoot"];
				if (altVolatileNode != null && !string.IsNullOrEmpty(altVolatileNode.InnerText))
				{
					altVolatile = Convert.ToBoolean(altVolatileNode.InnerText);
				}
				CheckBox altVolCB = new CheckBox();
				altVolCB.Checked = altVolatile;
				tableLayoutPanel1.Controls.Add(altVolCB);
				Multicast multicast = new Multicast();
				multicast.Address = addrTB;
				multicast.Port = portTB;
				multicast.Priority = priCB;
				multicast.AltVolatileRoot = altVolCB;
				Multicast multicast2 = multicast;
				Multicasts.Add(multicast2);
			}
		}
	}
}

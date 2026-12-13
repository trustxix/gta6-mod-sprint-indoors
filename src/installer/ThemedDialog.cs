using System;
using System.Drawing;
using System.Windows.Forms;

namespace SprintIndoorsHotelFastTravelSetup
{
    enum DialogTone { Info, Success, Warning, Question }

    /// <summary>Message boxes in the setup's own look.</summary>
    sealed class ThemedDialog : Form
    {
        readonly DialogTone tone;
        readonly string heading, message;
        readonly Font headFont = Theme.Head(14f, FontStyle.Bold);
        readonly Font bodyFont = Theme.Body(9.75f);
        readonly FlowLayoutPanel buttons = new FlowLayoutPanel { FlowDirection = FlowDirection.RightToLeft, Dock = DockStyle.Bottom, BackColor = Theme.Bg };

        ThemedDialog(string heading, string message, DialogTone tone)
        {
            this.heading = heading;
            this.message = message;
            this.tone = tone;
            Text = "Sprint Indoors & Hotel Fast Travel";
            FormBorderStyle = FormBorderStyle.FixedDialog;
            MaximizeBox = MinimizeBox = false;
            ShowInTaskbar = false;
            StartPosition = FormStartPosition.CenterParent;
            BackColor = Theme.Bg;
            ForeColor = Theme.Text;
            Font = bodyFont;
            AutoScaleMode = AutoScaleMode.Dpi;
            AutoScaleDimensions = new SizeF(96f, 96f);
            DoubleBuffered = true;
            Controls.Add(buttons);
        }

        protected override void OnHandleCreated(EventArgs e)
        {
            base.OnHandleCreated(e);
            Theme.StyleTitleBar(this);
        }

        Color ToneColor => tone == DialogTone.Warning ? Theme.Warn : tone == DialogTone.Question ? Theme.Accent2 : Theme.Accent;

        void SizeTo(int width)
        {
            int pad = Theme.Px(this, 24), icon = Theme.Px(this, 40), textX = pad + icon + Theme.Px(this, 16);
            int textW = width - textX - pad;
            int headH = TextRenderer.MeasureText(heading, headFont, new Size(textW, 0), TextFormatFlags.WordBreak | TextFormatFlags.NoPrefix).Height;
            int bodyH = TextRenderer.MeasureText(message, bodyFont, new Size(textW, 0), TextFormatFlags.WordBreak | TextFormatFlags.NoPrefix).Height;
            buttons.Height = Theme.Px(this, 64);
            buttons.Padding = new Padding(0, Theme.Px(this, 12), pad - Theme.Px(this, 6), 0);
            ClientSize = new Size(width, Math.Max(icon, headH + Theme.Px(this, 8) + bodyH) + pad * 2 + buttons.Height - Theme.Px(this, 8));
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            Theme.Smooth(g);
            int pad = Theme.Px(this, 24), icon = Theme.Px(this, 40), textX = pad + icon + Theme.Px(this, 16);
            int textW = ClientSize.Width - textX - pad;
            var badge = new RectangleF(pad, pad, icon, icon);
            using (var path = Theme.Round(badge, Theme.Pf(this, 11)))
            using (var b = new SolidBrush(Theme.Alpha(ToneColor, 36))) g.FillPath(b, path);
            string glyph = tone == DialogTone.Warning ? "!" : tone == DialogTone.Question ? "?" : tone == DialogTone.Success ? "\u2713" : "i";
            using (var f = Theme.Head(15f, FontStyle.Bold))
                TextRenderer.DrawText(g, glyph, f, Rectangle.Round(badge), ToneColor, TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter);
            int headH = TextRenderer.MeasureText(heading, headFont, new Size(textW, 0), TextFormatFlags.WordBreak | TextFormatFlags.NoPrefix).Height;
            TextRenderer.DrawText(g, heading, headFont, new Rectangle(textX, pad - Theme.Px(this, 2), textW, headH), Theme.Text, TextFormatFlags.WordBreak | TextFormatFlags.NoPrefix);
            TextRenderer.DrawText(g, message, bodyFont, new Rectangle(textX, pad + headH + Theme.Px(this, 6), textW, ClientSize.Height), Theme.Muted, TextFormatFlags.WordBreak | TextFormatFlags.NoPrefix);
        }

        void AddButton(string text, DialogResult result, ButtonKind kind)
        {
            var b = new FlatButton { Text = text, Kind = kind, DialogResult = result, Margin = new Padding(Theme.Px(this, 6), 0, 0, 0) };
            b.Height = Theme.Px(this, 36);
            b.FitWidth(96);
            buttons.Controls.Add(b);
            if (kind == ButtonKind.Primary) AcceptButton = b;
            if (result == DialogResult.Cancel || result == DialogResult.No) CancelButton = b;
        }

        public static DialogResult Show(IWin32Window owner, string heading, string message, DialogTone tone,
            params (string text, DialogResult result, ButtonKind kind)[] choices)
        {
            using (var d = new ThemedDialog(heading, message, tone))
            {
                if (choices.Length == 0) choices = new[] { ("OK", DialogResult.OK, ButtonKind.Primary) };
                // Right to left: the first choice ends up on the right.
                foreach (var c in choices) d.AddButton(c.text, c.result, c.kind);
                if (d.CancelButton == null) d.CancelButton = (IButtonControl)d.buttons.Controls[0];
                d.SizeTo(Theme.Px(d, 500));
                return d.ShowDialog(owner);
            }
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing) { headFont.Dispose(); bodyFont.Dispose(); }
            base.Dispose(disposing);
        }
    }
}

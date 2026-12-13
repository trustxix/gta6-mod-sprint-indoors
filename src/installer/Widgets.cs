using System;
using System.ComponentModel;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;

namespace SprintIndoorsHotelFastTravelSetup
{
    enum ButtonKind { Primary, Secondary, Ghost }

    /// <summary>A rounded button: mint primary, outlined secondary, or a borderless ghost link.</summary>
    sealed class FlatButton : Button
    {
        bool hover, down;
        public ButtonKind Kind { get; set; } = ButtonKind.Secondary;

        public FlatButton()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw | ControlStyles.SupportsTransparentBackColor, true);
            FlatStyle = FlatStyle.Flat;
            FlatAppearance.BorderSize = 0;
            Cursor = Cursors.Hand;
            Font = Theme.Body(9.5f, FontStyle.Bold);
            Height = 36;
        }

        /// <summary>Width that fits the text.</summary>
        public void FitWidth(int minimum = 0)
        {
            int w = TextRenderer.MeasureText(Text, Font).Width + Theme.Px(this, Kind == ButtonKind.Ghost ? 16 : 36);
            Width = Math.Max(w, Theme.Px(this, minimum));
        }

        protected override void OnMouseEnter(EventArgs e) { hover = true; Invalidate(); base.OnMouseEnter(e); }
        protected override void OnMouseLeave(EventArgs e) { hover = false; down = false; Invalidate(); base.OnMouseLeave(e); }
        protected override void OnMouseDown(MouseEventArgs e) { down = true; Invalidate(); base.OnMouseDown(e); }
        protected override void OnMouseUp(MouseEventArgs e) { down = false; Invalidate(); base.OnMouseUp(e); }
        protected override void OnEnabledChanged(EventArgs e) { Invalidate(); base.OnEnabledChanged(e); }
        protected override void OnTextChanged(EventArgs e) { Invalidate(); base.OnTextChanged(e); }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Parent?.BackColor ?? Theme.Bg);
            Theme.Smooth(g);
            var r = new RectangleF(0.5f, 0.5f, Width - 1.5f, Height - 1.5f);
            float radius = Theme.Pf(this, 9);
            Color fill, text, border = Color.Empty;
            switch (Kind)
            {
                case ButtonKind.Primary:
                    fill = !Enabled ? Theme.Mix(Theme.Surface, Theme.Accent, 0.18f)
                        : down ? Theme.Mix(Theme.Accent, Theme.Bg, 0.18f) : hover ? Theme.Mix(Theme.Accent, Color.White, 0.14f) : Theme.Accent;
                    text = Enabled ? Theme.OnAccent : Theme.Faint;
                    break;
                case ButtonKind.Ghost:
                    fill = hover && Enabled ? Theme.SurfaceHover : Color.Empty;
                    text = !Enabled ? Theme.Faint : hover ? Theme.Accent : Theme.Muted;
                    break;
                default:
                    fill = !Enabled ? Theme.Surface : down ? Theme.Bg : hover ? Theme.SurfaceHover : Theme.Surface;
                    border = hover && Enabled ? Theme.Alpha(Theme.Accent, 140) : Theme.Border;
                    text = Enabled ? Theme.Text : Theme.Faint;
                    break;
            }
            using (var path = Theme.Round(r, radius))
            {
                if (!fill.IsEmpty) using (var b = new SolidBrush(fill)) g.FillPath(b, path);
                if (Kind == ButtonKind.Primary && Enabled)
                {
                    // A faint stripe sheen on the primary button.
                    using (var sheen = new LinearGradientBrush(r, Color.FromArgb(0, Color.White), Color.FromArgb(hover ? 50 : 30, Theme.Accent2), LinearGradientMode.Horizontal))
                        g.FillPath(sheen, path);
                }
                if (!border.IsEmpty) using (var p = new Pen(border, Theme.Pf(this, 1))) g.DrawPath(p, path);
            }
            if (Focused && ShowFocusCues)
                using (var path = Theme.Round(RectangleF.Inflate(r, -Theme.Pf(this, 2.5f), -Theme.Pf(this, 2.5f)), radius - 2))
                using (var p = new Pen(Theme.Alpha(Kind == ButtonKind.Primary ? Theme.OnAccent : Theme.Accent, 150), 1) { DashStyle = DashStyle.Dot })
                    g.DrawPath(p, path);
            TextRenderer.DrawText(g, Text, Font, Rectangle.Round(r), text,
                TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.SingleLine | TextFormatFlags.EndEllipsis);
        }
    }

    /// <summary>A pill toggle with a label beside it.</summary>
    sealed class ToggleSwitch : CheckBox
    {
        bool hover;

        public ToggleSwitch()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.ResizeRedraw, true);
            Cursor = Cursors.Hand;
            Font = Theme.Body(9.5f);
            ForeColor = Theme.Text;
            AutoSize = false;
            Height = 28;
        }

        public void FitWidth() => Width = Theme.Px(this, 52) + TextRenderer.MeasureText(Text, Font).Width;

        protected override void OnMouseEnter(EventArgs e) { hover = true; Invalidate(); base.OnMouseEnter(e); }
        protected override void OnMouseLeave(EventArgs e) { hover = false; Invalidate(); base.OnMouseLeave(e); }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Parent?.BackColor ?? Theme.Bg);
            Theme.Smooth(g);
            var track = new RectangleF(Theme.Pf(this, 1), (Height - Theme.Pf(this, 20)) / 2f, Theme.Pf(this, 38), Theme.Pf(this, 20));
            Paint(g, this, track, Checked, hover, Enabled);
            var textRect = new Rectangle((int)(track.Right + Theme.Pf(this, 10)), 0, Width - (int)track.Right, Height);
            TextRenderer.DrawText(g, Text, Font, textRect, Enabled ? ForeColor : Theme.Faint, TextFormatFlags.VerticalCenter | TextFormatFlags.Left | TextFormatFlags.SingleLine);
            if (Focused && ShowFocusCues)
                using (var path = Theme.Round(RectangleF.Inflate(track, 2, 2), track.Height / 2 + 2))
                using (var p = new Pen(Theme.Alpha(Theme.Accent, 160), 1) { DashStyle = DashStyle.Dot }) g.DrawPath(p, path);
        }

        /// <summary>Draws a toggle in TRACK (shared with the port cards).</summary>
        public static new void Paint(Graphics g, Control c, RectangleF track, bool on, bool hover, bool enabled = true)
        {
            using (var path = Theme.Round(track, track.Height / 2))
            {
                if (on)
                {
                    using (var b = new LinearGradientBrush(track, Theme.Accent, Theme.Accent2, LinearGradientMode.Horizontal)) g.FillPath(b, path);
                }
                else
                {
                    using (var b = new SolidBrush(hover ? Theme.SurfaceHover : Theme.Bg)) g.FillPath(b, path);
                    using (var p = new Pen(hover ? Theme.Muted : Theme.Faint, Theme.Pf(c, 1.2f))) g.DrawPath(p, path);
                }
            }
            float knob = track.Height - Theme.Pf(c, 6);
            float x = on ? track.Right - knob - Theme.Pf(c, 3) : track.X + Theme.Pf(c, 3);
            using (var b = new SolidBrush(on ? Theme.OnAccent : (enabled ? Theme.Muted : Theme.Faint)))
                g.FillEllipse(b, x, track.Y + Theme.Pf(c, 3), knob, knob);
        }
    }

    /// <summary>A thin bar that sweeps while the scan runs.</summary>
    sealed class ScanBar : Control
    {
        readonly Timer timer = new Timer { Interval = 16 };
        float phase;
        bool active;

        public ScanBar()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.ResizeRedraw, true);
            Height = 3;
            timer.Tick += (s, e) => { phase = (phase + 0.012f) % 1.6f; Invalidate(); };
        }

        [DesignerSerializationVisibility(DesignerSerializationVisibility.Hidden)]
        public bool Active
        {
            get => active;
            set { active = value; timer.Enabled = value; Invalidate(); }
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Parent?.BackColor ?? Theme.Bg);
            using (var b = new SolidBrush(Theme.Border)) g.FillRectangle(b, 0, 0, Width, Height);
            if (!active) return;
            float w = Width * 0.32f, x = (phase - 0.3f) * Width;
            var r = new RectangleF(x, 0, w, Height);
            using (var b = new LinearGradientBrush(new RectangleF(x - 1, 0, w + 2, Height), Color.Transparent, Theme.Accent, LinearGradientMode.Horizontal))
            {
                var blend = new ColorBlend
                {
                    Colors = new[] { Color.FromArgb(0, Theme.Accent), Theme.Accent, Theme.Accent2, Color.FromArgb(0, Theme.Accent2) },
                    Positions = new[] { 0f, 0.35f, 0.75f, 1f },
                };
                b.InterpolationColors = blend;
                g.FillRectangle(b, r);
            }
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing) timer.Dispose();
            base.Dispose(disposing);
        }
    }

    /// <summary>Little rounded label: "ViceHook", "Installed 1.0.0", ...</summary>
    static class Chip
    {
        public static float Width(Graphics g, Control c, string text, Font font) =>
            TextRenderer.MeasureText(g, text, font, Size.Empty, TextFormatFlags.NoPadding).Width + Theme.Pf(c, 18);

        /// <summary>Draws a chip whose right edge is at RIGHT; returns its left edge.</summary>
        public static float DrawRightAligned(Graphics g, Control c, string text, Font font, Color color, float right, float centerY, bool dot = true)
        {
            float w = Width(g, c, text, font) + (dot ? Theme.Pf(c, 10) : 0), h = Theme.Pf(c, 22);
            var r = new RectangleF(right - w, centerY - h / 2, w, h);
            using (var path = Theme.Round(r, h / 2))
            {
                using (var b = new SolidBrush(Theme.Alpha(color, 30))) g.FillPath(b, path);
                using (var p = new Pen(Theme.Alpha(color, 70), Theme.Pf(c, 1))) g.DrawPath(p, path);
            }
            float tx = r.X + Theme.Pf(c, 9);
            if (dot)
            {
                float d = Theme.Pf(c, 6);
                using (var b = new SolidBrush(color)) g.FillEllipse(b, tx, centerY - d / 2, d, d);
                tx += Theme.Pf(c, 10);
            }
            TextRenderer.DrawText(g, text, font, new Rectangle((int)tx, (int)r.Y, (int)(r.Right - tx), (int)r.Height), color,
                TextFormatFlags.VerticalCenter | TextFormatFlags.Left | TextFormatFlags.SingleLine | TextFormatFlags.NoPadding);
            return r.X;
        }
    }

    /// <summary>One port: a card with a toggle, its name and folder, and chips for ViceHook and the mod.</summary>
    sealed class PortCard : Control
    {
        public readonly Port Port;
        bool isChecked, hover;
        public string Status = "";
        public Color StatusColor = Theme.Muted;
        public event EventHandler CheckedChanged;
        readonly Font nameFont = Theme.Body(10.5f, FontStyle.Bold);
        readonly Font pathFont = Theme.Body(8.75f);
        readonly Font chipFont = Theme.Body(8.25f, FontStyle.Bold);

        public PortCard(Port port)
        {
            Port = port;
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw | ControlStyles.Selectable, true);
            Cursor = Cursors.Hand;
            Height = 68;
            TabStop = true;
        }

        public bool Checked
        {
            get => isChecked;
            set { if (isChecked == value) return; isChecked = value; Invalidate(); CheckedChanged?.Invoke(this, EventArgs.Empty); }
        }

        /// <summary>Sets the tick without raising CheckedChanged.</summary>
        public void SetCheckedQuietly(bool value) { isChecked = value; Invalidate(); }

        protected override void OnMouseEnter(EventArgs e) { hover = true; Invalidate(); base.OnMouseEnter(e); }
        protected override void OnMouseLeave(EventArgs e) { hover = false; Invalidate(); base.OnMouseLeave(e); }
        protected override void OnGotFocus(EventArgs e) { Invalidate(); base.OnGotFocus(e); }
        protected override void OnLostFocus(EventArgs e) { Invalidate(); base.OnLostFocus(e); }

        protected override void OnMouseClick(MouseEventArgs e)
        {
            if (e.Button == MouseButtons.Left) { Focus(); Checked = !Checked; }
            base.OnMouseClick(e);
        }

        protected override bool IsInputKey(Keys keyData) => keyData == Keys.Space || base.IsInputKey(keyData);

        protected override void OnKeyDown(KeyEventArgs e)
        {
            if (e.KeyCode == Keys.Space) { Checked = !Checked; e.Handled = true; }
            base.OnKeyDown(e);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Parent?.BackColor ?? Theme.Bg);
            Theme.Smooth(g);
            bool usable = !Port.NeedsViceHook;
            var r = new RectangleF(0.5f, 0.5f, Width - 1.5f, Height - Theme.Pf(this, 8) - 1);
            using (var path = Theme.Round(r, Theme.Pf(this, 12)))
            {
                using (var b = new SolidBrush(hover ? Theme.SurfaceHover : Theme.Surface)) g.FillPath(b, path);
                Color border = isChecked ? Theme.Alpha(Theme.Accent, 150) : Focused ? Theme.Alpha(Theme.Accent, 90) : Theme.Border;
                using (var p = new Pen(border, Theme.Pf(this, isChecked ? 1.4f : 1))) g.DrawPath(p, path);
            }

            float pad = Theme.Pf(this, 16), cy = r.Y + r.Height / 2;
            var track = new RectangleF(r.X + pad, cy - Theme.Pf(this, 10), Theme.Pf(this, 38), Theme.Pf(this, 20));
            ToggleSwitch.Paint(g, this, track, isChecked, hover);

            // Chips, right to left.
            float right = r.Right - pad;
            float left = Chip.DrawRightAligned(g, this, Status, chipFont, StatusColor, right, cy);
            var vh = Port.ViceHookFound;
            string vhText = vh.Present
                ? (vh.TooOld ? $"ViceHook {vh.VersionText}: too old" : ("ViceHook " + vh.VersionText).TrimEnd())
                : Port.HasVise ? "VISE" : "ViceHook required";
            left = Chip.DrawRightAligned(g, this, vhText, chipFont, Port.NeedsViceHook ? Theme.Error : Theme.Accent2, left - Theme.Pf(this, 8), cy);

            float tx = track.Right + Theme.Pf(this, 16);
            int textWidth = (int)(left - tx - Theme.Pf(this, 12));
            if (textWidth > 20)
            {
                int nameH = TextRenderer.MeasureText(g, "Ag", nameFont).Height;
                int pathH = TextRenderer.MeasureText(g, "Ag", pathFont).Height;
                float top = cy - (nameH + pathH) / 2f;
                TextRenderer.DrawText(g, Port.Label, nameFont, new Rectangle((int)tx, (int)top, textWidth, nameH),
                    usable ? Theme.Text : Theme.Muted, TextFormatFlags.Left | TextFormatFlags.SingleLine | TextFormatFlags.EndEllipsis);
                TextRenderer.DrawText(g, Port.Folder, pathFont, new Rectangle((int)tx, (int)top + nameH, textWidth, pathH),
                    Theme.Muted, TextFormatFlags.Left | TextFormatFlags.SingleLine | TextFormatFlags.PathEllipsis);
            }
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing) { nameFont.Dispose(); pathFont.Dispose(); chipFont.Dispose(); }
            base.Dispose(disposing);
        }
    }

    /// <summary>The header: speed stripes, the slanted wordmark, a tagline and the version.</summary>
    sealed class Header : Control
    {
        readonly Font word = Theme.Head(24f, FontStyle.Bold);
        readonly Font tag = Theme.Body(9.75f);
        readonly Font chip = Theme.Body(8.25f, FontStyle.Bold);

        public Header()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.ResizeRedraw, true);
            Height = 92;
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Parent?.BackColor ?? Theme.Bg);
            Theme.Smooth(g);
            float h = Theme.Pf(this, 34), y = Theme.Pf(this, 8);
            var mark = new RectangleF(0, y + Theme.Pf(this, 2), Theme.Pf(this, 50), h - Theme.Pf(this, 4));
            Theme.DrawStripes(g, mark);

            // The wordmark, slanted forward.
            float x = mark.Right + Theme.Pf(this, 14);
            var state = g.Save();
            g.TranslateTransform(x, y);
            using (var m = new Matrix(1, 0, -0.2f, 1, 0, 0)) g.MultiplyTransform(m);
            g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.AntiAliasGridFit;
            using (var path = new GraphicsPath(FillMode.Winding))  // Winding: overlapping glyph outlines stay filled
            using (var path2 = new GraphicsPath(FillMode.Winding))
            {
                float em = g.DpiY * word.SizeInPoints / 72f;
                path.AddString("SPRINT INDOORS", word.FontFamily, (int)word.Style, em, new PointF(Theme.Pf(this, 6), -Theme.Pf(this, 2)), StringFormat.GenericTypographic);
                var bounds = path.GetBounds();
                path2.AddString("& HOTEL FAST TRAVEL", word.FontFamily, (int)word.Style, em,
                    new PointF(bounds.Right + Theme.Pf(this, 10), -Theme.Pf(this, 2)), StringFormat.GenericTypographic);
                var b2 = path2.GetBounds();
                // The name is long: shrink it to fit between the stripes and the version chip.
                float room = Width - x - Theme.Pf(this, 70), wide = b2.Right;
                if (wide > room && wide > 0) g.ScaleTransform(room / wide, room / wide);
                using (var b = new SolidBrush(Theme.Text)) g.FillPath(b, path);
                using (var grad = new LinearGradientBrush(new RectangleF(b2.X, b2.Y, Math.Max(1, b2.Width), Math.Max(1, b2.Height)), Theme.Accent, Theme.Accent2, LinearGradientMode.Horizontal))
                    g.FillPath(grad, path2);
            }
            g.Restore(state);

            TextRenderer.DrawText(g, "Small comforts for GTA VI story mode: sprint indoors, fast travel in hotels.", tag,
                new Point((int)(x + Theme.Pf(this, 2)), (int)(y + h + Theme.Pf(this, 12))), Theme.Muted);

            // Version chip, top right.
            Chip.DrawRightAligned(g, this, "v" + ModFiles.Version, chip, Theme.Muted, Width - 1, y + h / 2, dot: false);
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing) { word.Dispose(); tag.Dispose(); chip.Dispose(); }
            base.Dispose(disposing);
        }
    }

}

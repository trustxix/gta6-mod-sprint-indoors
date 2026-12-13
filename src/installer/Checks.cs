using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Linq;
using System.Windows.Forms;

namespace SprintIndoorsHotelFastTravelSetup
{
    enum CheckState { Idle, Searching, Ok, Warn, Error }

    /// <summary>
    /// One line of the setup check (GTA VI, ViceHook): a status mark, a caption over a title and a detail line, an
    /// optional chip, and its buttons on the right.
    /// </summary>
    sealed class CheckRow : Control
    {
        public string Caption = "", Title = "", Detail = "", Chip = "";
        public CheckState State;
        public readonly List<FlatButton> Buttons;
        readonly Font caption = Theme.Body(8f, FontStyle.Bold);
        readonly Font main = Theme.Body(10.5f, FontStyle.Bold);
        readonly Font sub = Theme.Body(8.75f);
        readonly Font chipFont = Theme.Body(8.25f, FontStyle.Bold);
        int buttonsLeft;

        public CheckRow(string captionText, params FlatButton[] buttons)
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.ResizeRedraw, true);
            Caption = captionText;
            BackColor = Theme.Surface; // what the buttons clear to
            Buttons = buttons.ToList();
            Controls.AddRange(buttons);
        }

        public Color StateColor =>
            State == CheckState.Ok ? Theme.Accent : State == CheckState.Warn ? Theme.Warn :
            State == CheckState.Error ? Theme.Error : State == CheckState.Searching ? Theme.Muted : Theme.Faint;

        /// <summary>Sets what the row says, shows only the buttons given, and repaints.</summary>
        public void Set(CheckState state, string title, string detail, string chip = "", params FlatButton[] show)
        {
            State = state;
            Title = title;
            Detail = detail;
            Chip = chip;
            foreach (var b in Buttons) b.Visible = show.Contains(b);
            PerformLayout();
            Invalidate();
        }

        protected override void OnLayout(LayoutEventArgs e)
        {
            int x = Width - Theme.Px(this, 16);
            foreach (var b in Enumerable.Reverse(Buttons))
            {
                b.BackColor = Theme.Surface;
                if (!b.Visible) continue;
                b.Height = Theme.Px(this, 34);
                b.FitWidth(b.Kind == ButtonKind.Ghost ? 0 : 90);
                x -= b.Width;
                b.Location = new Point(x, (Height - b.Height) / 2);
                x -= Theme.Px(this, 6);
            }
            buttonsLeft = x;
            base.OnLayout(e);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(BackColor);
            Theme.Smooth(g);
            Color state = StateColor;
            float pad = Theme.Pf(this, 16), cy = Height / 2f, d = Theme.Pf(this, 36);
            var badge = new RectangleF(pad, cy - d / 2, d, d);
            using (var path = Theme.Round(badge, Theme.Pf(this, 10)))
            using (var b = new SolidBrush(Theme.Alpha(state, 34))) g.FillPath(b, path);
            DrawGlyph(g, badge, state);

            float tx = badge.Right + Theme.Pf(this, 14);
            float right = buttonsLeft - Theme.Pf(this, 4);
            if (Chip != "") right = Chip_(g, right, cy, state) - Theme.Pf(this, 8);
            int tw = (int)(right - tx);
            if (tw < 20) return;
            TextRenderer.DrawText(g, Caption, caption, new Rectangle((int)tx, (int)(cy - Theme.Pf(this, 27)), tw, (int)Theme.Pf(this, 16)), Theme.Faint,
                TextFormatFlags.Left | TextFormatFlags.SingleLine | TextFormatFlags.NoPrefix);
            TextRenderer.DrawText(g, Title, main, new Rectangle((int)tx, (int)(cy - Theme.Pf(this, 12)), tw, (int)Theme.Pf(this, 22)), Theme.Text,
                TextFormatFlags.Left | TextFormatFlags.SingleLine | TextFormatFlags.NoPrefix | TextFormatFlags.PathEllipsis);
            TextRenderer.DrawText(g, Detail, sub, new Rectangle((int)tx, (int)(cy + Theme.Pf(this, 9)), tw, (int)Theme.Pf(this, 18)), Theme.Muted,
                TextFormatFlags.Left | TextFormatFlags.SingleLine | TextFormatFlags.NoPrefix | TextFormatFlags.EndEllipsis);
        }

        float Chip_(Graphics g, float right, float cy, Color color) => SprintIndoorsHotelFastTravelSetup.Chip.DrawRightAligned(g, this, Chip, chipFont, color, right, cy);

        void DrawGlyph(Graphics g, RectangleF r, Color c)
        {
            using (var p = new Pen(c, Theme.Pf(this, 2.2f)) { StartCap = LineCap.Round, EndCap = LineCap.Round, LineJoin = LineJoin.Round })
            {
                float cx = r.X + r.Width / 2, cy = r.Y + r.Height / 2, s = r.Width * 0.22f;
                switch (State)
                {
                    case CheckState.Searching: // a magnifier
                        g.DrawEllipse(p, cx - s, cy - s, s * 1.6f, s * 1.6f);
                        g.DrawLine(p, cx + s * 0.5f, cy + s * 0.5f, cx + s, cy + s);
                        break;
                    case CheckState.Ok: // a check mark
                        g.DrawLines(p, new[] { new PointF(cx - s, cy), new PointF(cx - s * 0.25f, cy + s * 0.75f), new PointF(cx + s, cy - s * 0.7f) });
                        break;
                    case CheckState.Warn:
                    case CheckState.Error: // an exclamation mark
                        g.DrawLine(p, cx, cy - s, cx, cy + s * 0.2f);
                        using (var b = new SolidBrush(c)) g.FillEllipse(b, cx - Theme.Pf(this, 1.6f), cy + s * 0.7f, Theme.Pf(this, 3.2f), Theme.Pf(this, 3.2f));
                        break;
                    default: // a dash
                        g.DrawLine(p, cx - s, cy, cx + s, cy);
                        break;
                }
            }
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing) { caption.Dispose(); main.Dispose(); sub.Dispose(); chipFont.Dispose(); }
            base.Dispose(disposing);
        }
    }

    /// <summary>The setup check: one card with a row per requirement, divided by thin lines.</summary>
    sealed class ChecksCard : Control
    {
        public readonly CheckRow[] Rows;

        public ChecksCard(params CheckRow[] rows)
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.ResizeRedraw, true);
            Rows = rows;
            Controls.AddRange(rows);
            Height = 10 + rows.Length * 76 + 12; // the gap below, and the rows inside a 6 px inset
        }

        // Rows sit inside the rounded corners, with a 1 px gap between them for the divider.
        int Inset => Theme.Px(this, 6);
        float Gap => Theme.Pf(this, 10);

        protected override void OnLayout(LayoutEventArgs e)
        {
            int inset = Inset, bottom = Height - (int)Gap - inset, y = inset;
            for (int i = 0; i < Rows.Length; i++)
            {
                int rh = (bottom - y) / (Rows.Length - i);
                Rows[i].Bounds = new Rectangle(inset, y, Width - inset * 2, rh - (i < Rows.Length - 1 ? 1 : 0));
                y += rh;
            }
            base.OnLayout(e);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Parent?.BackColor ?? Theme.Bg);
            Theme.Smooth(g);
            var r = new RectangleF(0.5f, 0.5f, Width - 1.5f, Height - Gap - 1);
            using (var path = Theme.Round(r, Theme.Pf(this, 12)))
            {
                using (var b = new SolidBrush(Theme.Surface)) g.FillPath(b, path);
                using (var p = new Pen(Theme.Border, Theme.Pf(this, 1))) g.DrawPath(p, path);
            }
            using (var p = new Pen(Theme.Border, Theme.Pf(this, 1)))
                for (int i = 1; i < Rows.Length; i++)
                    g.DrawLine(p, Theme.Pf(this, 20), Rows[i].Top - 1, Width - Theme.Pf(this, 20), Rows[i].Top - 1);
        }
    }
}

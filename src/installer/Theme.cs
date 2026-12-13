using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.Linq;
using System.Runtime.InteropServices;
using System.Windows.Forms;

namespace SprintIndoorsHotelFastTravelSetup
{
    /// <summary>The setup's look: deep slate surfaces, a mint-to-cyan "speed" accent, slanted headings.</summary>
    static class Theme
    {
        public static readonly Color Bg = Hex("#0D1117");
        public static readonly Color Surface = Hex("#151B23");
        public static readonly Color SurfaceHover = Hex("#1B232D");
        public static readonly Color Border = Hex("#252F3B");
        public static readonly Color Text = Hex("#E6EDF3");
        public static readonly Color Muted = Hex("#8A96A5");
        public static readonly Color Faint = Hex("#56616E");
        public static readonly Color Accent = Hex("#34E0A1");       // mint
        public static readonly Color Accent2 = Hex("#1FB6EE");      // cyan, the far end of the speed gradient
        public static readonly Color OnAccent = Hex("#04221A");
        public static readonly Color Warn = Hex("#F2B84B");
        public static readonly Color Error = Hex("#FF6E6E");

        static readonly string BodyFamily = Installed("Segoe UI Variable Text") ? "Segoe UI Variable Text" : "Segoe UI";
        static readonly string HeadFamily = Installed("Bahnschrift") ? "Bahnschrift" : "Segoe UI";

        public static Font Body(float pt, FontStyle style = FontStyle.Regular) => new Font(BodyFamily, pt, style);
        public static Font Head(float pt, FontStyle style = FontStyle.Bold) => new Font(HeadFamily, pt, style);

        static bool Installed(string family)
        {
            using (var fonts = new InstalledFontCollection())
                return fonts.Families.Any(f => string.Equals(f.Name, family, StringComparison.OrdinalIgnoreCase));
        }

        public static Color Hex(string hex)
        {
            hex = hex.TrimStart('#');
            return Color.FromArgb(Convert.ToInt32(hex.Substring(0, 2), 16), Convert.ToInt32(hex.Substring(2, 2), 16), Convert.ToInt32(hex.Substring(4, 2), 16));
        }

        public static Color Alpha(Color c, int a) => Color.FromArgb(a, c);

        public static Color Mix(Color a, Color b, float t) => Color.FromArgb(
            (int)(a.R + (b.R - a.R) * t), (int)(a.G + (b.G - a.G) * t), (int)(a.B + (b.B - a.B) * t));

        /// <summary>Scales a 96-DPI length to the control's DPI.</summary>
        public static int Px(Control c, float v) => (int)Math.Round(v * (c?.DeviceDpi ?? 96) / 96f);
        public static float Pf(Control c, float v) => v * (c?.DeviceDpi ?? 96) / 96f;

        public static GraphicsPath Round(RectangleF r, float radius)
        {
            var p = new GraphicsPath();
            float d = Math.Min(radius * 2, Math.Min(r.Width, r.Height));
            if (d <= 0.5f) { p.AddRectangle(r); return p; }
            p.AddArc(r.X, r.Y, d, d, 180, 90);
            p.AddArc(r.Right - d, r.Y, d, d, 270, 90);
            p.AddArc(r.Right - d, r.Bottom - d, d, d, 0, 90);
            p.AddArc(r.X, r.Bottom - d, d, d, 90, 90);
            p.CloseFigure();
            return p;
        }

        public static void Smooth(Graphics g)
        {
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.PixelOffsetMode = PixelOffsetMode.HighQuality;
            g.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;
        }

        /// <summary>The three slanted speed stripes, the mod's mark.</summary>
        public static void DrawStripes(Graphics g, RectangleF r)
        {
            float w = r.Width / 4.2f, slant = r.Height * 0.45f;
            using (var brush = new LinearGradientBrush(new RectangleF(r.X, r.Y, r.Width + slant, r.Height), Accent, Accent2, LinearGradientMode.Horizontal))  // wide enough for the slanted tips
            {
                for (int i = 0; i < 3; i++)
                {
                    float x = r.X + i * w * 1.35f;
                    float top = r.Y + r.Height * (0.18f * (2 - i)) * 0.5f;
                    var pts = new[]
                    {
                        new PointF(x + slant, top), new PointF(x + slant + w, top),
                        new PointF(x + w, r.Bottom), new PointF(x, r.Bottom),
                    };
                    using (var path = new GraphicsPath()) { path.AddPolygon(pts); g.FillPath(brush, path); }
                }
            }
        }

        /// <summary>A window icon drawn from the mark.</summary>
        public static Icon MakeIcon(int size = 64)
        {
            using (var bmp = new Bitmap(size, size))
            {
                using (var g = Graphics.FromImage(bmp))
                {
                    Smooth(g);
                    using (var path = Round(new RectangleF(0, 0, size - 1, size - 1), size * 0.22f))
                    using (var bg = new SolidBrush(Surface)) g.FillPath(bg, path);
                    DrawStripes(g, new RectangleF(size * 0.14f, size * 0.26f, size * 0.66f, size * 0.48f));
                }
                IntPtr h = bmp.GetHicon();
                try { return (Icon)Icon.FromHandle(h).Clone(); }
                finally { DestroyIcon(h); }
            }
        }

        // ---- Native touches: a dark title bar in the theme's colour, dark scroll bars -------------------

        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr hwnd, int attr, ref int value, int size);
        [DllImport("uxtheme.dll", CharSet = CharSet.Unicode)] static extern int SetWindowTheme(IntPtr hwnd, string app, string idList);
        [DllImport("user32.dll")] static extern bool DestroyIcon(IntPtr h);

        static int Bgr(Color c) => c.R | (c.G << 8) | (c.B << 16);

        public static void StyleTitleBar(Form f)
        {
            try
            {
                int on = 1;
                DwmSetWindowAttribute(f.Handle, 20, ref on, 4);           // DWMWA_USE_IMMERSIVE_DARK_MODE
                int caption = Bgr(Bg), text = Bgr(Text), border = Bgr(Border), round = 2;
                DwmSetWindowAttribute(f.Handle, 35, ref caption, 4);      // DWMWA_CAPTION_COLOR (Windows 11)
                DwmSetWindowAttribute(f.Handle, 36, ref text, 4);         // DWMWA_TEXT_COLOR
                DwmSetWindowAttribute(f.Handle, 34, ref border, 4);       // DWMWA_BORDER_COLOR
                DwmSetWindowAttribute(f.Handle, 33, ref round, 4);        // DWMWA_WINDOW_CORNER_PREFERENCE = round
            }
            catch { }
        }

        public static void DarkScrollBars(Control c)
        {
            try { SetWindowTheme(c.Handle, "DarkMode_Explorer", null); } catch { }
        }
    }

    /// <summary>Dark menus for the game picker.</summary>
    sealed class DarkMenuRenderer : ToolStripProfessionalRenderer
    {
        public DarkMenuRenderer() : base(new Colors()) { RoundedEdges = false; }

        protected override void OnRenderItemText(ToolStripItemTextRenderEventArgs e)
        {
            e.TextColor = e.Item.Enabled ? Theme.Text : Theme.Faint;
            base.OnRenderItemText(e);
        }

        sealed class Colors : ProfessionalColorTable
        {
            public override Color ToolStripDropDownBackground => Theme.Surface;
            public override Color ImageMarginGradientBegin => Theme.Surface;
            public override Color ImageMarginGradientMiddle => Theme.Surface;
            public override Color ImageMarginGradientEnd => Theme.Surface;
            public override Color MenuBorder => Theme.Border;
            public override Color MenuItemBorder => Theme.Alpha(Theme.Accent, 90);
            public override Color MenuItemSelected => Theme.SurfaceHover;
            public override Color SeparatorDark => Theme.Border;
            public override Color SeparatorLight => Theme.Border;
        }
    }
}

# Renders the setup's header (speed stripes and the slanted wordmark, as drawn in src/installer/Widgets.cs
# Header.OnPaint and Theme.DrawStripes) to a PNG for the README. Run: powershell -File tools\make-logo.ps1
param([string]$Out = "$PSScriptRoot\..\docs\images\logo.png", [float]$Scale = 3)

Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Drawing.Text;
using System.Linq;

public static class Logo
{
    static Color Hex(string h) { h = h.TrimStart('#'); return Color.FromArgb(Convert.ToInt32(h.Substring(0, 2), 16), Convert.ToInt32(h.Substring(2, 2), 16), Convert.ToInt32(h.Substring(4, 2), 16)); }
    static readonly Color Bg = Hex("#0D1117"), Text = Hex("#E6EDF3"), Muted = Hex("#8A96A5"), Accent = Hex("#34E0A1"), Accent2 = Hex("#1FB6EE");

    static string Family(string want, string fallback)
    {
        using (var f = new InstalledFontCollection())
            return f.Families.Any(x => string.Equals(x.Name, want, StringComparison.OrdinalIgnoreCase)) ? want : fallback;
    }

    // Theme.DrawStripes
    static void Stripes(Graphics g, RectangleF r)
    {
        float w = r.Width / 4.2f, slant = r.Height * 0.45f;
        using (var brush = new LinearGradientBrush(new RectangleF(r.X, r.Y, r.Width + slant, r.Height), Accent, Accent2, LinearGradientMode.Horizontal))  // wide enough for the slanted tips
            for (int i = 0; i < 3; i++)
            {
                float x = r.X + i * w * 1.35f, top = r.Y + r.Height * (0.18f * (2 - i)) * 0.5f;
                var pts = new[] { new PointF(x + slant, top), new PointF(x + slant + w, top), new PointF(x + w, r.Bottom), new PointF(x, r.Bottom) };
                using (var p = new GraphicsPath()) { p.AddPolygon(pts); g.FillPath(brush, p); }
            }
    }

    public static void Render(string path, float s)
    {
        string head = Family("Bahnschrift", "Segoe UI"), body = Family("Segoe UI Variable Text", "Segoe UI");
        float pad = 22 * s, em = 24f * 96f / 72f * s;
        // Measure the wordmark first (Header.OnPaint lays it out the same way, at 96 DPI).
        var word = new FontFamily(head);
        var p1 = new GraphicsPath(FillMode.Winding); var p2 = new GraphicsPath(FillMode.Winding);  // Winding: overlapping glyph outlines stay filled
        p1.AddString("SPRINT INDOORS", word, (int)FontStyle.Bold, em, new PointF(6 * s, -2 * s), StringFormat.GenericTypographic);
        var b1 = p1.GetBounds();
        p2.AddString("& HOTEL FAST TRAVEL", word, (int)FontStyle.Bold, em, new PointF(b1.Right + 10 * s, -2 * s), StringFormat.GenericTypographic);
        var b2 = p2.GetBounds();
        float h = 34 * s, markW = 50 * s, gap = 14 * s;
        var tagFont = new Font(body, 9.75f * s * 96f / 72f, GraphicsUnit.Pixel);
        const string tagline = "Small comforts for GTA VI story mode: sprint indoors, fast travel in hotels.";
        SizeF tagSize;
        using (var tmp = new Bitmap(1, 1)) using (var tg = Graphics.FromImage(tmp)) tagSize = tg.MeasureString(tagline, tagFont);
        int width = (int)Math.Ceiling(pad + markW + gap + Math.Max(b2.Right + 8 * s, tagSize.Width) + pad);
        int height = (int)Math.Ceiling(pad + h + 12 * s + tagSize.Height + pad * 0.8f);

        using (var bmp = new Bitmap(width, height, PixelFormat.Format32bppArgb))
        using (var g = Graphics.FromImage(bmp))
        {
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.PixelOffsetMode = PixelOffsetMode.HighQuality;
            g.TextRenderingHint = TextRenderingHint.AntiAliasGridFit;
            g.Clear(Color.Transparent);
            // A dark rounded panel, so the light text reads on light pages too.
            float r = 14 * s;
            using (var panel = new GraphicsPath())
            {
                panel.AddArc(0, 0, r * 2, r * 2, 180, 90); panel.AddArc(width - 1 - r * 2, 0, r * 2, r * 2, 270, 90);
                panel.AddArc(width - 1 - r * 2, height - 1 - r * 2, r * 2, r * 2, 0, 90); panel.AddArc(0, height - 1 - r * 2, r * 2, r * 2, 90, 90);
                panel.CloseFigure();
                using (var b = new SolidBrush(Bg)) g.FillPath(b, panel);
            }
            float y = pad;
            var mark = new RectangleF(pad, y + 2 * s, markW, h - 4 * s);
            Stripes(g, mark);
            float x = mark.Right + gap;
            var state = g.Save();
            g.TranslateTransform(x, y);
            using (var m = new Matrix(1, 0, -0.2f, 1, 0, 0)) g.MultiplyTransform(m);
            using (var b = new SolidBrush(Text)) g.FillPath(b, p1);
            using (var grad = new LinearGradientBrush(new RectangleF(b2.X, b2.Y, Math.Max(1, b2.Width), Math.Max(1, b2.Height)), Accent, Accent2, LinearGradientMode.Horizontal))
                g.FillPath(grad, p2);
            g.Restore(state);
            using (var b = new SolidBrush(Muted)) g.DrawString(tagline, tagFont, b, x + 2 * s, y + h + 12 * s);
            bmp.Save(path, ImageFormat.Png);
        }
    }
}
'@

$full = [System.IO.Path]::GetFullPath($Out)
[Logo]::Render($full, $Scale)
Write-Host "Wrote $full"

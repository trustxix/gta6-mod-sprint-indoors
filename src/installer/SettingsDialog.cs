using System;
using System.Collections.Generic;
using System.Drawing;
using System.Windows.Forms;

namespace SprintIndoorsHotelFastTravelSetup
{
    /// <summary>One setting: a title and a line about it, with a switch on the right. Click anywhere to flip it.</summary>
    sealed class SettingRow : Control
    {
        readonly string title, detail;
        bool on, hover;
        readonly Font titleFont = Theme.Body(10f, FontStyle.Bold);
        readonly Font detailFont = Theme.Body(8.75f);
        public event EventHandler Changed;

        public SettingRow(string title, string detail)
        {
            this.title = title;
            this.detail = detail;
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw | ControlStyles.Selectable, true);
            Cursor = Cursors.Hand;
            TabStop = true;
        }

        public bool On
        {
            get => on;
            set { if (on == value) return; on = value; Invalidate(); Changed?.Invoke(this, EventArgs.Empty); }
        }

        protected override void OnEnabledChanged(EventArgs e) { Cursor = Enabled ? Cursors.Hand : Cursors.Default; Invalidate(); base.OnEnabledChanged(e); }
        protected override void OnMouseEnter(EventArgs e) { hover = true; Invalidate(); base.OnMouseEnter(e); }
        protected override void OnMouseLeave(EventArgs e) { hover = false; Invalidate(); base.OnMouseLeave(e); }
        protected override void OnGotFocus(EventArgs e) { Invalidate(); base.OnGotFocus(e); }
        protected override void OnLostFocus(EventArgs e) { Invalidate(); base.OnLostFocus(e); }
        protected override void OnMouseClick(MouseEventArgs e) { if (e.Button == MouseButtons.Left && Enabled) { Focus(); On = !On; } base.OnMouseClick(e); }
        protected override bool IsInputKey(Keys k) => k == Keys.Space || base.IsInputKey(k);
        protected override void OnKeyDown(KeyEventArgs e) { if (e.KeyCode == Keys.Space && Enabled) { On = !On; e.Handled = true; } base.OnKeyDown(e); }

        /// <summary>Height that fits the text at WIDTH.</summary>
        public int Measure(int width)
        {
            int textW = width - Theme.Px(this, 32 + 60);
            int h = TextRenderer.MeasureText(title, titleFont).Height +
                    TextRenderer.MeasureText(detail, detailFont, new Size(textW, 0), TextFormatFlags.WordBreak).Height;
            return h + Theme.Px(this, 26);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Parent?.BackColor ?? Theme.Surface);
            Theme.Smooth(g);
            var r = new RectangleF(0.5f, 0.5f, Width - 1.5f, Height - 1.5f);
            if ((hover && Enabled) || Focused)
                using (var path = Theme.Round(r, Theme.Pf(this, 10)))
                {
                    using (var b = new SolidBrush(Theme.SurfaceHover)) g.FillPath(b, path);
                    if (Focused && ShowFocusCues) using (var p = new Pen(Theme.Alpha(Theme.Accent, 110), 1)) g.DrawPath(p, path);
                }
            int pad = Theme.Px(this, 16);
            var track = new RectangleF(Width - pad - Theme.Pf(this, 38), Height / 2f - Theme.Pf(this, 10), Theme.Pf(this, 38), Theme.Pf(this, 20));
            ToggleSwitch.Paint(g, this, track, on, hover && Enabled, Enabled);
            int textW = (int)track.X - pad - Theme.Px(this, 16);
            int titleH = TextRenderer.MeasureText(title, titleFont).Height;
            int detailH = TextRenderer.MeasureText(detail, detailFont, new Size(textW, 0), TextFormatFlags.WordBreak).Height;
            int top = (Height - titleH - detailH) / 2;
            TextRenderer.DrawText(g, title, titleFont, new Rectangle(pad, top, textW, titleH), Enabled ? Theme.Text : Theme.Faint,
                TextFormatFlags.Left | TextFormatFlags.SingleLine);
            TextRenderer.DrawText(g, detail, detailFont, new Rectangle(pad, top + titleH, textW, detailH), Enabled ? Theme.Muted : Theme.Faint,
                TextFormatFlags.Left | TextFormatFlags.WordBreak);
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing) { titleFont.Dispose(); detailFont.Dispose(); }
            base.Dispose(disposing);
        }
    }

    /// <summary>A button that, once clicked, takes the next key pressed. Esc cancels.</summary>
    sealed class KeyPicker : Control
    {
        string keyName = "none";
        bool listening, hover;
        readonly Font font = Theme.Body(9.5f, FontStyle.Bold);
        public event EventHandler KeyChanged;

        public KeyPicker()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw | ControlStyles.Selectable, true);
            Cursor = Cursors.Hand;
            TabStop = true;
        }

        public string KeyName
        {
            get => keyName;
            set { keyName = string.IsNullOrWhiteSpace(value) ? "none" : value; Invalidate(); KeyChanged?.Invoke(this, EventArgs.Empty); }
        }

        void Listen(bool value) { listening = value; Invalidate(); }

        protected override void OnMouseEnter(EventArgs e) { hover = true; Invalidate(); base.OnMouseEnter(e); }
        protected override void OnMouseLeave(EventArgs e) { hover = false; Invalidate(); base.OnMouseLeave(e); }
        protected override void OnLostFocus(EventArgs e) { Listen(false); base.OnLostFocus(e); }
        protected override void OnGotFocus(EventArgs e) { Invalidate(); base.OnGotFocus(e); }
        protected override void OnMouseClick(MouseEventArgs e) { if (e.Button == MouseButtons.Left) { Focus(); Listen(!listening); } base.OnMouseClick(e); }

        protected override bool IsInputKey(Keys k) => listening || k == Keys.Space || k == Keys.Enter || base.IsInputKey(k);

        protected override bool ProcessCmdKey(ref Message msg, Keys keyData)
        {
            if (!listening) return base.ProcessCmdKey(ref msg, keyData);
            Keys key = keyData & Keys.KeyCode;
            if (key == Keys.ShiftKey || key == Keys.ControlKey || key == Keys.Menu) return true;   // wait for a real key
            if (key == Keys.Escape) { Listen(false); return true; }
            string name = ModSettings.KeyName(key);
            if (name == null) { System.Media.SystemSounds.Beep.Play(); return true; }
            Listen(false);
            KeyName = name;
            return true;
        }

        protected override void OnKeyDown(KeyEventArgs e)
        {
            if (!listening && (e.KeyCode == Keys.Space || e.KeyCode == Keys.Enter)) { Listen(true); e.Handled = true; }
            base.OnKeyDown(e);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Parent?.BackColor ?? Theme.Surface);
            Theme.Smooth(g);
            var r = new RectangleF(0.5f, 0.5f, Width - 1.5f, Height - 1.5f);
            using (var path = Theme.Round(r, Theme.Pf(this, 8)))
            {
                using (var b = new SolidBrush(listening ? Theme.Alpha(Theme.Accent, 26) : hover ? Theme.SurfaceHover : Theme.Bg)) g.FillPath(b, path);
                Color border = listening ? Theme.Accent : hover || Focused ? Theme.Alpha(Theme.Accent, 140) : Theme.Border;
                using (var p = new Pen(border, Theme.Pf(this, listening ? 1.4f : 1))) g.DrawPath(p, path);
            }
            bool none = keyName.Equals("none", StringComparison.OrdinalIgnoreCase);
            string text = listening ? "Press a key..." : ModSettings.KeyLabel(keyName);
            TextRenderer.DrawText(g, text, font, Rectangle.Round(r), listening ? Theme.Accent : none ? Theme.Muted : Theme.Text,
                TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.SingleLine);
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing) font.Dispose();
            base.Dispose(disposing);
        }
    }

    /// <summary>A title and a line about it on the left, controls on the right (laid out right to left).</summary>
    sealed class ControlRow : Control
    {
        readonly string title;
        string detail;
        readonly Control[] right;
        readonly Font titleFont = Theme.Body(10f, FontStyle.Bold);
        readonly Font detailFont = Theme.Body(8.75f);

        public ControlRow(string title, string detail, params Control[] right)
        {
            this.title = title;
            this.detail = detail;
            this.right = right;
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.ResizeRedraw, true);
            Controls.AddRange(right);
        }

        public string Detail { get => detail; set { detail = value; Invalidate(); } }

        // Whether each control is meant to show (Control.Visible reads false until the window shows).
        readonly HashSet<Control> hidden = new HashSet<Control>();

        public void SetShown(Control c, bool shown)
        {
            if (shown) hidden.Remove(c); else hidden.Add(c);
            c.Visible = shown;
            PerformLayout();
            Invalidate();
        }

        protected override void OnSizeChanged(EventArgs e) { base.OnSizeChanged(e); PerformLayout(); }

        protected override void OnEnabledChanged(EventArgs e) { Invalidate(); base.OnEnabledChanged(e); }

        int TextLeft => Theme.Px(this, 16);

        int ControlsLeft()
        {
            int x = Width - Theme.Px(this, 16);
            foreach (var c in right) if (!hidden.Contains(c)) x -= c.Width + Theme.Px(this, 4);
            return x;
        }

        public int Measure(int width)
        {
            Width = width;
            OnLayout(new LayoutEventArgs(this, ""));
            int textW = Math.Max(40, ControlsLeft() - TextLeft - Theme.Px(this, 12));
            int h = TextRenderer.MeasureText(title, titleFont).Height +
                    TextRenderer.MeasureText(detail, detailFont, new Size(textW, 0), TextFormatFlags.WordBreak).Height;
            return Math.Max(h + Theme.Px(this, 26), Theme.Px(this, 62));
        }

        protected override void OnLayout(LayoutEventArgs e)
        {
            int x = Width - Theme.Px(this, 16);
            foreach (var c in right)
            {
                if (hidden.Contains(c)) continue;
                x -= c.Width;
                c.Location = new Point(x, (Height - c.Height) / 2);
                x -= Theme.Px(this, 4);
            }
            base.OnLayout(e);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Parent?.BackColor ?? Theme.Surface);
            int textW = Math.Max(40, ControlsLeft() - TextLeft - Theme.Px(this, 12));
            int th = TextRenderer.MeasureText(title, titleFont).Height;
            int dh = TextRenderer.MeasureText(detail, detailFont, new Size(textW, 0), TextFormatFlags.WordBreak).Height;
            int top = (Height - th - dh) / 2;
            TextRenderer.DrawText(g, title, titleFont, new Rectangle(TextLeft, top, textW, th), Enabled ? Theme.Text : Theme.Faint,
                TextFormatFlags.Left | TextFormatFlags.SingleLine);
            TextRenderer.DrawText(g, detail, detailFont, new Rectangle(TextLeft, top + th, textW, dh), Enabled ? Theme.Muted : Theme.Faint,
                TextFormatFlags.Left | TextFormatFlags.WordBreak);
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing) { titleFont.Dispose(); detailFont.Dispose(); }
            base.Dispose(disposing);
        }
    }

    /// <summary>The mod's settings, so nobody has to open SprintIndoorsHotelFastTravel.ini.</summary>
    sealed class SettingsDialog : Form
    {
        public ModSettings Result { get; private set; }

        readonly string scope;

        // General.
        readonly SettingRow enabled = new SettingRow("Mod on", "The master switch. Off leaves the game as it is.");
        readonly SettingRow sprint = new SettingRow("Sprint indoors", "Run and sprint inside interiors and safe houses.");
        readonly SettingRow shops = new SettingRow("Run in shops", "Lift the walking speed limit in shops.");
        readonly SettingRow speedCap = new SettingRow("Lift the indoor speed cap",
            "Indoors, raise your top speed to sprint every frame, in case a game script caps it. Turn this off if it clashes with another mod.");
        readonly SettingRow notes = new SettingRow("Notifications",
            "Show the settings hint in game after loading in, and a message when the hotkey turns it on or off.");
        readonly KeyPicker hotkey = new KeyPicker();
        readonly FlatButton clearKey = new FlatButton { Text = "Clear", Kind = ButtonKind.Ghost };
        readonly ControlRow hotkeyRow;
        readonly Label keyWarn = new Label { AutoSize = false, ForeColor = Theme.Warn };

        // Hotel fast travel.
        readonly SettingRow travel = new SettingRow("Hotel fast travel",
            "Walk into a hotel lobby and a prompt lets you jump to your room. Walk out of the room and it offers the lobby.");
        readonly KeyPicker travelKey = new KeyPicker();
        readonly FlatButton clearTravelKey = new FlatButton { Text = "Clear", Kind = ButtonKind.Ghost };
        readonly ControlRow travelKeyRow;
        readonly FlatButton padButton = new FlatButton { Kind = ButtonKind.Secondary };
        readonly ControlRow padRow;
        readonly Label travelHelp = new Label { AutoSize = false, ForeColor = Theme.Muted };
        readonly ContextMenuStrip padMenu = new ContextMenuStrip { Renderer = new DarkMenuRenderer(), ShowImageMargin = false };
        string padName = "DPAD_DOWN";

        readonly Panel generalCard = new Panel { BackColor = Theme.Surface };
        readonly Panel travelCard = new Panel { BackColor = Theme.Surface, Visible = false };
        readonly FlatButton tabGeneral = new FlatButton { Text = "General", Kind = ButtonKind.Secondary };
        readonly FlatButton tabTravel = new FlatButton { Text = "Hotel fast travel", Kind = ButtonKind.Ghost };
        readonly FlatButton save = new FlatButton { Text = "Save", Kind = ButtonKind.Primary, DialogResult = DialogResult.OK };
        readonly FlatButton cancel = new FlatButton { Text = "Cancel", Kind = ButtonKind.Secondary, DialogResult = DialogResult.Cancel };
        readonly FlatButton defaults = new FlatButton { Text = "Reset to defaults", Kind = ButtonKind.Ghost };
        readonly Font headFont = Theme.Head(16f, FontStyle.Bold);
        readonly Font bodyFont = Theme.Body(9f);

        public SettingsDialog(ModSettings start, string scope)
        {
            this.scope = scope;
            Text = "Sprint Indoors & Hotel Fast Travel Settings";
            FormBorderStyle = FormBorderStyle.FixedDialog;
            MaximizeBox = MinimizeBox = false;
            ShowInTaskbar = false;
            StartPosition = FormStartPosition.CenterParent;
            BackColor = Theme.Bg;
            ForeColor = Theme.Text;
            Font = Theme.Body(9.5f);
            AutoScaleMode = AutoScaleMode.Dpi;
            AutoScaleDimensions = new SizeF(96f, 96f);
            DoubleBuffered = true;
            try { Icon = Theme.MakeIcon(); } catch { }

            hotkeyRow = new ControlRow("On/off hotkey", "Turns the mod on and off in game.", hotkey, clearKey);
            travelKeyRow = new ControlRow("Keyboard key", "", travelKey, clearTravelKey);
            padRow = new ControlRow("Controller button", "Xbox pads, and PlayStation pads under larp ports.", padButton);
            keyWarn.Font = Theme.Body(8.75f);
            travelHelp.Font = Theme.Body(8.75f);

            generalCard.Controls.AddRange(new Control[] { enabled, sprint, shops, speedCap, notes, hotkeyRow, keyWarn });
            travelCard.Controls.AddRange(new Control[] { travel, travelKeyRow, padRow, travelHelp });
            generalCard.Paint += (s, e) => Divider(e.Graphics, hotkeyRow.Top);
            travelCard.Paint += (s, e) => Divider(e.Graphics, travelHelp.Top - Theme.Px(this, 8));
            Controls.AddRange(new Control[] { tabGeneral, tabTravel, generalCard, travelCard, defaults, cancel, save });
            AcceptButton = save;
            CancelButton = cancel;

            foreach (var b in ModSettings.PadButtons)
            {
                var item = new ToolStripMenuItem(b.label) { Tag = b.name };
                item.Click += (s, e) => { padName = (string)((ToolStripItem)s).Tag; UpdateTravel(); };
                padMenu.Items.Add(item);
            }
            padMenu.Font = Theme.Body(9.5f);

            Fill(start);
            enabled.Changed += (s, e) => UpdateEnabled();
            travel.Changed += (s, e) => UpdateEnabled();
            hotkey.KeyChanged += (s, e) => UpdateKey();
            travelKey.KeyChanged += (s, e) => { UpdateTravel(); UpdateKey(); };
            clearKey.Click += (s, e) => hotkey.KeyName = "none";
            clearTravelKey.Click += (s, e) => travelKey.KeyName = "none";
            padButton.Click += (s, e) => padMenu.Show(padButton, new Point(0, padButton.Height + Theme.Px(this, 2)));
            tabGeneral.Click += (s, e) => ShowTab(false);
            tabTravel.Click += (s, e) => ShowTab(true);
            defaults.Click += (s, e) => Fill(new ModSettings());
            save.Click += (s, e) => Result = Read();
        }

        void ShowTab(bool travelTab)
        {
            generalCard.Visible = !travelTab;
            travelCard.Visible = travelTab;
            tabGeneral.Kind = travelTab ? ButtonKind.Ghost : ButtonKind.Secondary;
            tabTravel.Kind = travelTab ? ButtonKind.Secondary : ButtonKind.Ghost;
            tabGeneral.Invalidate();
            tabTravel.Invalidate();
        }

        /// <summary>Opens on the hotel fast travel tab.</summary>
        public void StartOnTravelTab() => ShowTab(true);

        void Fill(ModSettings s)
        {
            enabled.On = s.Enabled;
            sprint.On = s.SprintIndoors;
            shops.On = s.RunInShops;
            speedCap.On = s.LiftIndoorSpeedCap;
            notes.On = s.Notifications;
            hotkey.KeyName = s.ToggleKey;
            travel.On = s.FastTravel;
            travelKey.KeyName = s.FastTravelKey;
            padName = s.FastTravelButton;
            UpdateEnabled();
            UpdateTravel();
        }

        ModSettings Read() => new ModSettings
        {
            Enabled = enabled.On, SprintIndoors = sprint.On, RunInShops = shops.On, LiftIndoorSpeedCap = speedCap.On,
            Notifications = notes.On, ToggleKey = hotkey.KeyName,
            FastTravel = travel.On, FastTravelKey = travelKey.KeyName, FastTravelButton = padName,
        };

        void UpdateEnabled()
        {
            sprint.Enabled = shops.Enabled = speedCap.Enabled = enabled.On;
            travel.Enabled = enabled.On;
            travelKeyRow.Enabled = padRow.Enabled = travelHelp.Enabled = enabled.On && travel.On;
            travelHelp.ForeColor = travelHelp.Enabled ? Theme.Muted : Theme.Faint;
        }

        void UpdateKey()
        {
            string clash = !hotkey.KeyName.Equals("none", StringComparison.OrdinalIgnoreCase) &&
                           hotkey.KeyName.Equals(travelKey.KeyName, StringComparison.OrdinalIgnoreCase)
                ? "Hotel fast travel uses this key too. Pick a different one for either."
                : ModSettings.KeyClash(hotkey.KeyName);
            keyWarn.Text = clash == null ? "" : "\u26A0  " + clash;
            hotkeyRow.SetShown(clearKey, !hotkey.KeyName.Equals("none", StringComparison.OrdinalIgnoreCase));
        }

        void UpdateTravel()
        {
            bool noKey = travelKey.KeyName.Equals("none", StringComparison.OrdinalIgnoreCase);
            string key = ModSettings.KeyLabel(travelKey.KeyName);
            travelKeyRow.SetShown(clearTravelKey, !noKey);
            travelKeyRow.Detail = noKey ? "No key: the keyboard can't fast travel." : $"Press {key} while the prompt is up.";
            padButton.Text = ModSettings.PadLabel(padName) + "  \u25BE";
            padButton.FitWidth(150);
            travelHelp.Text = "Walk into a hotel's lobby, facing in, and a prompt offers to take you up to your room.\n" +
                              "Walk out of your room (or up to an elevator or stair door) and it offers the lobby.\n" +
                              "The prompt stays while you stand there. In game, Ctrl+F (or RB+R3) opens the settings.\n" +
                              "Built in: Bayside Apartments, The Y Hotel, Pegassi Residences.";
            travelKeyRow.PerformLayout();
            padRow.PerformLayout();
        }

        protected override void OnHandleCreated(EventArgs e)
        {
            base.OnHandleCreated(e);
            Theme.StyleTitleBar(this);
            DoLayout();
        }

        void DoLayout()
        {
            int pad = Theme.Px(this, 24), width = Theme.Px(this, 600), inner = width - pad * 2, rowPad = Theme.Px(this, 6);
            int rowW = inner - rowPad * 2;

            // Tabs under the header.
            int tabY = Theme.Px(this, 92);
            foreach (var b in new[] { tabGeneral, tabTravel }) { b.Height = Theme.Px(this, 34); b.FitWidth(); }
            tabGeneral.Location = new Point(pad, tabY);
            tabTravel.Location = new Point(tabGeneral.Right + Theme.Px(this, 6), tabY);
            int cardTop = tabY + tabGeneral.Height + Theme.Px(this, 12);

            foreach (var b in new[] { hotkey, travelKey }) b.Size = new Size(Theme.Px(this, 132), Theme.Px(this, 34));
            foreach (var b in new[] { clearKey, clearTravelKey }) { b.Height = Theme.Px(this, 30); b.FitWidth(); }
            padButton.Height = Theme.Px(this, 34);
            UpdateTravel();

            // General card.
            int y = rowPad;
            foreach (var row in new[] { enabled, sprint, shops, speedCap, notes })
            {
                row.SetBounds(rowPad, y, rowW, row.Measure(rowW));
                y += row.Height;
            }
            y += Theme.Px(this, 10);
            hotkeyRow.SetBounds(rowPad, y, rowW, hotkeyRow.Measure(rowW));
            y += hotkeyRow.Height;
            keyWarn.SetBounds(rowPad + Theme.Px(this, 16), y - Theme.Px(this, 6), rowW - Theme.Px(this, 32), Theme.Px(this, 34));
            y += Theme.Px(this, 30) + rowPad;
            int generalH = y;

            // Fast travel card.
            y = rowPad;
            travel.SetBounds(rowPad, y, rowW, travel.Measure(rowW));
            y += travel.Height;
            foreach (var row in new[] { travelKeyRow, padRow })
            {
                row.SetBounds(rowPad, y, rowW, row.Measure(rowW));
                y += row.Height;
            }
            y += Theme.Px(this, 14);
            int helpH = TextRenderer.MeasureText(travelHelp.Text, travelHelp.Font, new Size(rowW - Theme.Px(this, 32), 0), TextFormatFlags.WordBreak).Height;
            travelHelp.SetBounds(rowPad + Theme.Px(this, 16), y, rowW - Theme.Px(this, 32), helpH + Theme.Px(this, 4));
            y += travelHelp.Height + Theme.Px(this, 14);
            int travelH = y;

            int cardH = Math.Max(generalH, travelH);
            generalCard.SetBounds(pad, cardTop, inner, cardH);
            travelCard.SetBounds(pad, cardTop, inner, cardH);
            generalCard.Region = RoundRegion(generalCard.Size);
            travelCard.Region = RoundRegion(travelCard.Size);

            int by = generalCard.Bottom + Theme.Px(this, 18);
            foreach (var b in new[] { save, cancel, defaults }) b.Height = Theme.Px(this, 38);
            save.FitWidth(110);
            cancel.FitWidth(100);
            defaults.FitWidth();
            save.Location = new Point(width - pad - save.Width, by);
            cancel.Location = new Point(save.Left - Theme.Px(this, 10) - cancel.Width, by);
            defaults.Location = new Point(pad - Theme.Px(this, 6), by);
            ClientSize = new Size(width, by + save.Height + Theme.Px(this, 20));
            UpdateKey();
        }

        Region RoundRegion(Size s)
        {
            using (var path = Theme.Round(new RectangleF(0, 0, s.Width, s.Height), Theme.Pf(this, 12))) return new Region(path);
        }

        void Divider(Graphics g, int y)
        {
            using (var p = new Pen(Theme.Border)) g.DrawLine(p, Theme.Px(this, 22), y - Theme.Px(this, 5), generalCard.Width - Theme.Px(this, 22), y - Theme.Px(this, 5));
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            Theme.Smooth(g);
            int pad = Theme.Px(this, 24);
            Theme.DrawStripes(g, new RectangleF(pad, Theme.Px(this, 22), Theme.Pf(this, 30), Theme.Pf(this, 20)));
            TextRenderer.DrawText(g, "Settings", headFont, new Point(pad + Theme.Px(this, 38), Theme.Px(this, 14)), Theme.Text);
            TextRenderer.DrawText(g, scope, bodyFont,
                new Rectangle(pad + Theme.Px(this, 40), Theme.Px(this, 44), ClientSize.Width - pad * 2 - Theme.Px(this, 40), Theme.Px(this, 20)),
                Theme.Muted, TextFormatFlags.Left | TextFormatFlags.SingleLine | TextFormatFlags.EndEllipsis);
            TextRenderer.DrawText(g, "Changes apply when the game starts, or press Insert in game to reload.", bodyFont,
                new Rectangle(pad + Theme.Px(this, 40), Theme.Px(this, 64), ClientSize.Width - pad * 2 - Theme.Px(this, 40), Theme.Px(this, 20)),
                Theme.Faint, TextFormatFlags.Left | TextFormatFlags.SingleLine | TextFormatFlags.EndEllipsis);
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing) { headFont.Dispose(); bodyFont.Dispose(); padMenu.Dispose(); }
            base.Dispose(disposing);
        }
    }
}
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace SprintIndoorsHotelFastTravelSetup
{
    sealed class MainForm : Form
    {
        readonly Header header = new Header { Dock = DockStyle.Top };
        // The setup check: GTA VI and ViceHook, one row each.
        readonly FlatButton changeGame = new FlatButton { Text = "Change", Kind = ButtonKind.Secondary };
        readonly FlatButton vhDownload = new FlatButton { Text = "↓  Download latest", Kind = ButtonKind.Primary };
        readonly FlatButton vhAddFile = new FlatButton { Text = "Add from file...", Kind = ButtonKind.Secondary };
        readonly FlatButton vhPage = new FlatButton { Text = "Releases ↗", Kind = ButtonKind.Ghost };
        readonly CheckRow gameRow, viceRow;
        readonly ChecksCard checks;
        readonly ToolTip viceTip = new ToolTip();
        GameInstall game;
        bool gameScanning;
        readonly Panel portsHeader = new Panel { Dock = DockStyle.Top, Height = 40 };
        readonly Label portsTitle = new Label { Text = "PORTS ON THIS PC", AutoSize = true, ForeColor = Theme.Faint };
        readonly Label portsCount = new Label { AutoSize = true, ForeColor = Theme.Muted };
        readonly FlatButton addFolder = new FlatButton { Text = "+  Add a port folder", Kind = ButtonKind.Ghost };
        readonly FlatButton rescan = new FlatButton { Text = "\u21BB  Scan again", Kind = ButtonKind.Ghost };
        readonly ScanBar scanBar = new ScanBar { Dock = DockStyle.Top };
        readonly FlowLayoutPanel portList = new FlowLayoutPanel
        {
            Dock = DockStyle.Fill, FlowDirection = FlowDirection.TopDown, WrapContents = false, AutoScroll = true,
        };
        readonly Label emptyLabel = new Label { AutoSize = false, TextAlign = ContentAlignment.MiddleCenter, ForeColor = Theme.Muted };
        readonly Panel details = new Panel { Dock = DockStyle.Bottom, Height = 140, Visible = false };
        readonly TextBox logBox = new TextBox
        {
            Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Vertical, Dock = DockStyle.Fill,
            BorderStyle = BorderStyle.None, BackColor = Theme.Surface, ForeColor = Theme.Muted,
        };
        readonly Panel footer = new Panel { Dock = DockStyle.Bottom, Height = 84 };
        readonly ToggleSwitch keepSettings = new ToggleSwitch { Text = "Keep my settings when updating", Checked = true };
        readonly Label statusLabel = new Label { AutoSize = false, ForeColor = Theme.Muted, AutoEllipsis = true };
        readonly FlatButton detailsButton = new FlatButton { Text = "Details", Kind = ButtonKind.Ghost };
        readonly FlatButton settingsButton = new FlatButton { Text = "\u2699  Settings", Kind = ButtonKind.Secondary };
        readonly FlatButton installButton = new FlatButton { Text = "Install", Kind = ButtonKind.Primary };
        readonly FlatButton uninstallButton = new FlatButton { Text = "Uninstall", Kind = ButtonKind.Secondary };
        readonly ContextMenuStrip gameMenu = new ContextMenuStrip { Renderer = new DarkMenuRenderer(), ShowImageMargin = false };

        Detection detection;
        CancellationTokenSource scanCancel;
        readonly List<GameInstall> games = new List<GameInstall>();
        /// <summary>Settings chosen in the Settings window this session; written into every port installed to.</summary>
        ModSettings chosenSettings;
        readonly HashSet<string> userTouched = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        /// <summary>True while ViceHook is downloading: the buttons that change files wait.</summary>
        bool busy;

        public MainForm()
        {
            Text = "Sprint Indoors & Hotel Fast Travel Setup";
            BackColor = Theme.Bg;
            ForeColor = Theme.Text;
            Font = Theme.Body(9.5f);
            AutoScaleMode = AutoScaleMode.Dpi;
            AutoScaleDimensions = new SizeF(96f, 96f);
            StartPosition = FormStartPosition.CenterScreen;
            ClientSize = new Size(880, 720);
            MinimumSize = new Size(720, 600);
            DoubleBuffered = true;
            Padding = new Padding(28, 20, 28, 8);
            try { Icon = Theme.MakeIcon(); } catch { }

            portsTitle.Font = Theme.Body(8f, FontStyle.Bold);
            portsCount.Font = Theme.Body(8.5f);
            emptyLabel.Font = Theme.Body(9.5f);
            logBox.Font = new Font("Consolas", 8.75f);
            statusLabel.Font = Theme.Body(9f);

            // Ports header row.
            gameRow = new CheckRow("GTA VI", changeGame);
            viceRow = new CheckRow("VICEHOOK", vhDownload, vhAddFile, vhPage);
            checks = new ChecksCard(gameRow, viceRow) { Dock = DockStyle.Top };
            portsHeader.Controls.AddRange(new Control[] { portsTitle, portsCount, rescan, addFolder });
            portsHeader.Layout += (s, e) => LayoutPortsHeader();

            // Details (log) panel.
            var detailsCard = new Panel { Dock = DockStyle.Fill, BackColor = Theme.Surface, Padding = new Padding(14, 10, 6, 10) };
            detailsCard.Controls.Add(logBox);
            details.Padding = new Padding(0, 6, 0, 4);
            details.Controls.Add(detailsCard);

            // Footer.
            footer.Controls.AddRange(new Control[] { keepSettings, statusLabel, detailsButton, settingsButton, uninstallButton, installButton });
            footer.Layout += (s, e) => LayoutFooter();
            footer.Paint += (s, e) =>
            {
                using (var p = new Pen(Theme.Border)) e.Graphics.DrawLine(p, 0, 0, footer.Width, 0);
            };

            portList.Controls.Add(emptyLabel);
            portList.Layout += (s, e) => SizeCards();

            // Docking: the last added docks first (outermost).
            Controls.Add(portList);
            Controls.Add(details);
            Controls.Add(footer);
            Controls.Add(scanBar);
            Controls.Add(new Panel { Dock = DockStyle.Top, Height = 4 });
            Controls.Add(portsHeader);
            Controls.Add(checks);
            Controls.Add(header);

            changeGame.Click += (s, e) => ShowGameMenu();
            addFolder.Click += (s, e) => AddFolder();
            rescan.Click += (s, e) => StartScan();
            vhDownload.Click += async (s, e) => await GetViceHook(download: true);
            vhAddFile.Click += async (s, e) => await GetViceHook(download: false);
            vhPage.Click += (s, e) => OpenUrl(ViceHook.ReleasesPage);
            new ToolTip().SetToolTip(vhPage, "ViceHook's releases on GitHub");
            UpdateGameRow();
            UpdateViceHookRow();
            installButton.Click += (s, e) => DoInstall();
            uninstallButton.Click += (s, e) => DoUninstall();
            settingsButton.Click += (s, e) => OpenSettings();
            detailsButton.Click += (s, e) => { details.Visible = !details.Visible; detailsButton.Text = details.Visible ? "Hide details" : "Details"; LayoutFooter(); };
            Shown += (s, e) => StartScan();
            FormClosing += (s, e) => scanCancel?.Cancel();
            AcceptButton = installButton;

            Log($"Sprint Indoors & Hotel Fast Travel {ModFiles.Version} setup. It's a ViceHook plugin: it runs on any port with ViceHook in its mods folder.");
        }

        protected override void OnHandleCreated(EventArgs e)
        {
            base.OnHandleCreated(e);
            Theme.StyleTitleBar(this);
            Theme.DarkScrollBars(portList);
            Theme.DarkScrollBars(logBox);
        }

        // ---- Layout --------------------------------------------------------------------------------

        void LayoutPortsHeader()
        {
            int h = portsHeader.Height;
            portsTitle.Location = new Point(0, (h - portsTitle.Height) / 2);
            portsCount.Location = new Point(portsTitle.Right + Theme.Px(this, 8), (h - portsCount.Height) / 2);
            int x = portsHeader.Width;
            foreach (var b in new[] { addFolder, rescan })
            {
                b.Height = Theme.Px(this, 32);
                b.FitWidth();
                x -= b.Width;
                b.Location = new Point(x, (h - b.Height) / 2);
                x -= Theme.Px(this, 4);
            }
        }

        void LayoutFooter()
        {
            int h = footer.Height, gap = Theme.Px(this, 10);
            foreach (var b in new[] { installButton, uninstallButton, settingsButton, detailsButton }) b.Height = Theme.Px(this, b == detailsButton ? 34 : 42);
            installButton.FitWidth(150);
            uninstallButton.FitWidth(110);
            settingsButton.FitWidth(110);
            detailsButton.FitWidth();
            installButton.Location = new Point(footer.Width - installButton.Width, (h - installButton.Height) / 2);
            uninstallButton.Location = new Point(installButton.Left - gap - uninstallButton.Width, (h - uninstallButton.Height) / 2);
            settingsButton.Location = new Point(uninstallButton.Left - gap - settingsButton.Width, (h - settingsButton.Height) / 2);
            detailsButton.Location = new Point(settingsButton.Left - gap - detailsButton.Width, (h - detailsButton.Height) / 2);
            keepSettings.FitWidth();
            keepSettings.Location = new Point(0, h / 2 - keepSettings.Height - Theme.Px(this, 1));
            statusLabel.Location = new Point(Theme.Px(this, 2), h / 2 + Theme.Px(this, 4));
            statusLabel.Size = new Size(Math.Max(10, detailsButton.Left - gap - statusLabel.Left), Theme.Px(this, 20));
        }

        void SizeCards()
        {
            // Leave room for the vertical scroll bar when the cards overflow, so no horizontal one appears.
            int cardH = Theme.Px(this, 76), total = Cards().Count() * cardH;
            int w = portList.Width - portList.Padding.Horizontal - Theme.Px(this, 2) -
                    (total > portList.Height ? SystemInformation.VerticalScrollBarWidth : 0);
            foreach (Control c in portList.Controls)
            {
                c.Margin = new Padding(0);
                if (c is PortCard card) { card.Width = w; card.Height = Theme.Px(this, 76); }
            }
            emptyLabel.Size = new Size(w, Theme.Px(this, 120));
        }

        // ---- Scanning ------------------------------------------------------------------------------

        void StartScan()
        {
            scanCancel?.Cancel();
            scanCancel = new CancellationTokenSource();
            var token = scanCancel.Token;

            foreach (var card in Cards().ToList()) { portList.Controls.Remove(card); card.Dispose(); }
            var chosenGame = game?.Source == "chosen" ? game : null;
            games.Clear();
            game = null;
            if (chosenGame != null) AddGame(chosenGame);

            detection = NewDetection();
            gameScanning = true;
            UpdateGameRow();
            scanBar.Active = true;
            rescan.Enabled = false;
            SetStatus("Looking for GTA VI and ports...");
            UpdateEmptyState();
            UpdateButtons();

            var d = detection;
            Task.Run(() =>
            {
                try
                {
                    d.QuickScan();
                    d.DriveScan(token, where => Ui(() => { if (!token.IsCancellationRequested && d == detection) SetStatus("Scanning " + where); }));
                }
                catch (Exception ex) { Ui(() => Log("Scan error: " + ex.Message)); }
            }, token).ContinueWith(t => Ui(() =>
            {
                if (token.IsCancellationRequested || d != detection) return;
                scanBar.Active = false;
                rescan.Enabled = true;
                gameScanning = false;
                UpdateGameRow();
                var cards = Cards().ToList();
                SetStatus(cards.Count == 0 ? "No ports found." : $"Found {cards.Count} port(s). Pick where to install.");
                // Only one port on the PC: tick it.
                if (cards.Count == 1 && !userTouched.Contains(cards[0].Port.ModsDir)) cards[0].SetCheckedQuietly(true);
                UpdateEmptyState();
                UpdateButtons();
            }));
        }

        Detection NewDetection()
        {
            var d = new Detection();
            d.PortFound += p => Ui(() => AddCard(p));
            d.GameFound += g => Ui(() => AddGame(g));
            return d;
        }

        void Ui(Action a)
        {
            if (IsDisposed) return;
            try { if (InvokeRequired) BeginInvoke(a); else a(); } catch (ObjectDisposedException) { } catch (InvalidOperationException) { }
        }

        void AddGame(GameInstall g)
        {
            if (games.Any(x => string.Equals(x.Dir, g.Dir, StringComparison.OrdinalIgnoreCase))) return;
            games.Add(g);
            // Prefer a supported build.
            if (game == null || (!game.Supported && g.Supported)) game = g;
            UpdateGameRow();
        }

        /// <summary>The GTA VI row of the setup check: the game folder in use and its build.</summary>
        void UpdateGameRow()
        {
            if (gameRow == null) return;
            if (game == null)
                gameRow.Set(gameScanning ? CheckState.Searching : CheckState.Idle,
                    gameScanning ? "Looking for GTA VI..." : "GTA VI not found",
                    gameScanning ? "Checking launcher settings and your drives." : "That's fine: the mod installs into the ports. Change... picks the game folder.",
                    "", changeGame);
            else if (game.Supported)
                gameRow.Set(CheckState.Ok, game.Dir, "Supported game build. Found via " + game.Source + ".", "Build 1.0.2.1", changeGame);
            else
                gameRow.Set(CheckState.Warn, game.Dir, "Made for 1.0.2.1: on this build the mod looks its settings up in the game and may not work.",
                    "Build " + (game.Timestamp == 0 ? "?" : "unknown"), changeGame);
        }

        void ShowGameMenu()
        {
            gameMenu.Items.Clear();
            gameMenu.Font = Theme.Body(9.5f);
            foreach (var g in games)
            {
                var item = new ToolStripMenuItem((g == game ? "\u2713  " : "     ") + g.Dir + (g.Supported ? "" : "   (build " + g.BuildName + ")"));
                var pick = g;
                item.Click += (s, e) => { game = pick; UpdateGameRow(); };
                gameMenu.Items.Add(item);
            }
            if (games.Count > 0) gameMenu.Items.Add(new ToolStripSeparator());
            var browse = new ToolStripMenuItem("     Choose the game folder...");
            browse.Click += (s, e) => BrowseGame();
            gameMenu.Items.Add(browse);
            gameMenu.Show(changeGame, new Point(0, changeGame.Height + Theme.Px(this, 4)));
        }

        void BrowseGame()
        {
            using (var dlg = new FolderBrowserDialog { Description = "Choose the folder that contains game_scarlett_master.exe" })
            {
                if (dlg.ShowDialog(this) != DialogResult.OK) return;
                var g = GameInstall.TryRead(dlg.SelectedPath, "chosen");
                if (g == null)
                {
                    ThemedDialog.Show(this, "That isn't the game folder", "There's no game_scarlett_master.exe in that folder.", DialogTone.Warning);
                    return;
                }
                games.RemoveAll(x => string.Equals(x.Dir, g.Dir, StringComparison.OrdinalIgnoreCase));
                games.Add(g);
                game = g;
                UpdateGameRow();
            }
        }

        // ---- Ports ---------------------------------------------------------------------------------

        IEnumerable<PortCard> Cards() => portList.Controls.OfType<PortCard>();

        void AddCard(Port p)
        {
            if (Cards().Any(c => string.Equals(c.Port.ModsDir, p.ModsDir, StringComparison.OrdinalIgnoreCase))) return;
            var card = new PortCard(p);
            RefreshCard(card);
            // Tick the ports that can run it now: those with a new enough ViceHook (or VISE).
            card.SetCheckedQuietly(!p.NeedsViceHook);
            var vh = p.ViceHookFound;
            Log($"Found {p.Label}: " + (!vh.Present ? (p.HasVise ? "VISE, no ViceHook" : "no ViceHook")
                : vh.Version == null ? "ViceHook (version unreadable)"
                : $"ViceHook {vh.VersionText} ({(vh.Exact ? "from ViceHook.log" : "from its exports")})" +
                  (vh.TooOld ? $", older than {ViceHook.Minimum.ToString(3)}" : "")));
            card.CheckedChanged += (s, e) => { userTouched.Add(p.ModsDir); UpdateButtons(); };
            new ToolTip().SetToolTip(card, "Mods folder: " + p.ModsDir);
            portList.Controls.Add(card);
            SizeCards();
            UpdateEmptyState();
            UpdateButtons();
        }

        void RefreshCard(PortCard card)
        {
            var p = card.Port;
            string v = p.InstalledVersion;
            if (v == "")
            {
                if (ModFiles.IsInstalled(p)) { card.Status = "Installed (VISE)"; card.StatusColor = Theme.Accent; }
                else { card.Status = "Not installed"; card.StatusColor = Theme.Muted; }
            }
            else if (v == ModFiles.Version) { card.Status = "Installed " + v; card.StatusColor = Theme.Accent; }
            else { card.Status = v == "?" ? "Update available" : $"Update {v} \u2192 {ModFiles.Version}"; card.StatusColor = Theme.Warn; }
            card.Invalidate();
        }

        void UpdateEmptyState()
        {
            bool none = !Cards().Any();
            emptyLabel.Visible = none;
            emptyLabel.Text = scanBar.Active ? "Looking for ports..." :
                "No ports found.\nUse \u201C+ Add a port folder\u201D to pick your port's folder.";
            int n = Cards().Count();
            portsCount.Text = n == 0 ? "" : n.ToString();
            LayoutPortsHeader();
            UpdateViceHookRow();
        }

        // ---- ViceHook ------------------------------------------------------------------------------

        /// <summary>
        /// The ticked ports that need ViceHook (none there and no VISE to run the Luau script, or one older than the
        /// minimum): where the ViceHook row's buttons put it.
        /// </summary>
        List<Port> ViceHookTargets() => CheckedPorts().Where(p => p.NeedsViceHook).ToList();

        /// <summary>
        /// The ViceHook row of the setup check. Only the ticked ports count: an error with Download / Add from file
        /// while one of them needs ViceHook, "Ready to install" when they all have it, a hint while none is ticked.
        /// </summary>
        void UpdateViceHookRow()
        {
            if (viceRow == null) return;
            var ticked = CheckedPorts();
            var missing = ViceHookTargets();
            string min = ViceHook.Minimum.ToString(3);
            if (missing.Count > 0)
            {
                var old = missing.Where(p => p.ViceHookFound.Present).ToList();
                int none = missing.Count - old.Count;
                string title = old.Count == missing.Count ? $"ViceHook {min} or newer is required" : "ViceHook is required";
                string detail;
                if (missing.Count == 1)
                    detail = old.Count == 0
                        ? $"{missing[0].Label} has none in its mods folder."
                        : $"{missing[0].Label} has {old[0].ViceHookFound.VersionText}.";
                else if (old.Count == 0)
                    detail = $"{none} ticked ports have none in their mods folders.";
                else if (none == 0)
                    detail = $"{old.Count} ticked ports have an older one.";
                else
                    detail = $"Ticked ports: {none} without ViceHook, {old.Count} with an older one.";
                viceRow.Set(CheckState.Error, title, detail, "", vhDownload, vhAddFile, vhPage);
                viceTip.SetToolTip(viceRow, $"The mod starts only where ViceHook is in the port's mods folder, and needs {min} or newer " +
                    "to keep the prompt's keys (arrows, 1-4, Backspace) from reaching the game.");
            }
            else if (ticked.Count > 0)
            {
                var vh = ticked[0].ViceHookFound;
                string detail = ticked.Count > 1
                    ? $"All {ticked.Count} ticked ports have ViceHook {min} or newer (or VISE)."
                    : vh.Present ? $"{ticked[0].Label} has ViceHook {vh.VersionText}." : $"{ticked[0].Label} has VISE.";
                string chip = ticked.Count == 1 && vh.Present && vh.Version != null ? "ViceHook " + vh.VersionText : "";
                viceRow.Set(CheckState.Ok, "Ready to install", detail, chip);
                viceTip.SetToolTip(viceRow, "");
            }
            else if (scanBar.Active && !Cards().Any())
                viceRow.Set(CheckState.Searching, "Looking for ports...", "ViceHook is checked in each port you tick.");
            else
                viceRow.Set(CheckState.Idle, "Tick a port to check it",
                    $"The mod runs on ViceHook {min} or newer, in the mods folder of each port you install to.", "", vhPage);
            foreach (var b in new[] { vhDownload, vhAddFile }) b.Enabled = !busy;
        }

        /// <summary>
        /// Puts ViceHook into TARGETS (default: the ViceHook row's targets): the latest release from GitHub when
        /// DOWNLOAD, else a ViceHook.dll or release zip the user picks. Returns true when every port got it.
        /// </summary>
        async Task<bool> GetViceHook(bool download, List<Port> targets = null)
        {
            if (busy) return false;
            targets = targets ?? ViceHookTargets();
            if (targets.Count == 0) return false;

            ViceHook.Source src;
            if (!download)
            {
                using (var dlg = new OpenFileDialog
                {
                    Title = "Choose ViceHook.dll, or the ViceHook release zip",
                    Filter = "ViceHook (ViceHook.dll or release .zip)|ViceHook.dll;*.zip|All files (*.*)|*.*",
                })
                {
                    if (dlg.ShowDialog(this) != DialogResult.OK) return false;
                    try { src = ViceHook.FromFile(dlg.FileName); }
                    catch (Exception ex)
                    {
                        ThemedDialog.Show(this, "That isn't ViceHook", Explain(ex), DialogTone.Warning);
                        return false;
                    }
                }
            }
            else
            {
                // ViceHook isn't ours: say so, say where it comes from, and ask first.
                var where = string.Join("\n", targets.Select(p => "•  " + p.Label + "  (" + p.ModsDir + ")"));
                var answer = ThemedDialog.Show(this, "Download ViceHook?",
                    "ViceHook is a third-party mod by 0x000NULL. It isn't part of Sprint Indoors & Hotel Fast Travel, " +
                    "and its files are downloaded from another source: the latest release on ViceHook's GitHub page.\n\n" +
                    ViceHook.ReleasesPage + "\n\n" +
                    "Setup checks the download against the checksum published with it (no checksum, no install), then puts " +
                    "ViceHook.dll and ViceMenu.asi in:\n\n" +
                    where,
                    DialogTone.Info,
                    ("Download", DialogResult.Yes, ButtonKind.Primary),
                    ("Open the page", DialogResult.Retry, ButtonKind.Secondary),
                    ("Cancel", DialogResult.Cancel, ButtonKind.Ghost));
                if (answer == DialogResult.Retry) OpenUrl(ViceHook.ReleasesPage);
                if (answer != DialogResult.Yes) return false;

                SetBusy(true);
                try { src = await ViceHook.DownloadLatestAsync(line => Ui(() => SetStatus(line))); }
                catch (Exception ex)
                {
                    SetBusy(false);
                    Log("");
                    Log("ViceHook download FAILED: " + ex.Message);
                    SetStatus("ViceHook wasn't downloaded. See Details.", Theme.Error);
                    if (ThemedDialog.Show(this, "Couldn't download ViceHook",
                            ex.Message + "\n\nCheck your internet connection and try again, or get the release zip from GitHub yourself " +
                            "and use “Add from file...”.", DialogTone.Warning,
                            ("Open the release page", DialogResult.OK, ButtonKind.Primary),
                            ("Close", DialogResult.Cancel, ButtonKind.Secondary)) == DialogResult.OK)
                        OpenUrl(ViceHook.ReleasesPage);
                    return false;
                }
                SetBusy(false);
            }

            using (src)
            {
                Log("");
                Log("Adding " + src.Origin);
                int ok = 0, failed = 0;
                foreach (var p in targets)
                {
                    Log($"{p.Label}  ({p.ModsDir})");
                    try
                    {
                        foreach (var line in ViceHook.InstallInto(src, p.ModsDir)) Log("    " + line);
                        ok++;
                    }
                    catch (Exception ex) { failed++; Log("    FAILED: " + Explain(ex)); }
                }
                // The ports that have it now can run the mod: tick them.
                foreach (var c in Cards())
                    if (targets.Contains(c.Port) && !c.Port.NeedsViceHook) c.SetCheckedQuietly(true);
                RefreshAll();
                string name = "ViceHook" + (src.Version != "" ? " " + src.Version : "");
                if (failed == 0) SetStatus($"{name} added to {ok} port(s).", Theme.Accent);
                else
                {
                    SetStatus($"{name} added to {ok}, failed in {failed}. See Details.", Theme.Error);
                    if (!details.Visible) detailsButton.PerformClick();
                }
                return failed == 0;
            }
        }

        void SetBusy(bool value)
        {
            busy = value;
            UseWaitCursor = value;
            UpdateButtons();
        }

        void AddFolder()
        {
            using (var dlg = new FolderBrowserDialog { Description = "Choose a port's folder (the one with its .exe), or its mods folder" })
            {
                if (dlg.ShowDialog(this) != DialogResult.OK) return;
                if (detection == null) detection = NewDetection();
                int before = Cards().Count();
                if (!detection.AddPortFolder(dlg.SelectedPath, allowCustom: true))
                {
                    ThemedDialog.Show(this, "That doesn't look like a port",
                        "There's no vodka.exe, MiniXS.exe or bin\\larp.exe there, and it isn't a mods folder.\n\n" +
                        "Choose the port's own folder, or the mods folder that holds ViceHook.dll.", DialogTone.Info);
                    return;
                }
                foreach (var card in Cards())
                {
                    if (dlg.SelectedPath.StartsWith(card.Port.Folder, StringComparison.OrdinalIgnoreCase) ||
                        card.Port.ModsDir.StartsWith(dlg.SelectedPath, StringComparison.OrdinalIgnoreCase))
                    {
                        card.SetCheckedQuietly(true);
                        userTouched.Add(card.Port.ModsDir);
                        portList.ScrollControlIntoView(card);
                    }
                }
                if (Cards().Count() == before) SetStatus("That port is already in the list.");
                UpdateButtons();
            }
        }

        List<Port> CheckedPorts() => Cards().Where(c => c.Checked).Select(c => c.Port).ToList();

        void UpdateButtons()
        {
            var chosen = CheckedPorts();
            installButton.Enabled = chosen.Count > 0 && !busy;
            uninstallButton.Enabled = chosen.Any(ModFiles.IsInstalled) && !busy;
            settingsButton.Enabled = !busy;
            bool update = chosen.Count > 0 && chosen.All(ModFiles.IsInstalled);
            string verb = update ? "Update" : "Install";
            installButton.Text = chosen.Count > 1 ? $"{verb} {chosen.Count} ports" : verb;
            LayoutFooter();
            UpdateViceHookRow();
        }

        void RefreshAll()
        {
            foreach (var c in Cards()) RefreshCard(c);
            UpdateButtons();
        }

        // ---- Install / uninstall --------------------------------------------------------------------

        async void DoInstall()
        {
            var chosen = CheckedPorts();
            if (chosen.Count == 0 || busy) return;

            var without = chosen.Where(p => p.NeedsViceHook).ToList();
            if (without.Count > 0)
            {
                string min = ViceHook.Minimum.ToString(3);
                var names = string.Join("\n", without.Select(p => "\u2022  " + p.Label + "  (" +
                    (p.ViceHookFound.Present ? "ViceHook " + p.ViceHookFound.VersionText : "no ViceHook") + ")"));
                var answer = ThemedDialog.Show(this, "ViceHook is required",
                    $"These ports don't have ViceHook {min} or newer in their mods folder:\n\n" + names + "\n\n" +
                    "Sprint Indoors & Hotel Fast Travel only starts once ViceHook is there, and needs " + min + " or newer to " +
                    "keep the prompt's keys from reaching the game. Download the latest ViceHook from GitHub and put it there too?",
                    DialogTone.Question,
                    ("Download ViceHook too", DialogResult.Yes, ButtonKind.Primary),
                    ("Install without it", DialogResult.No, ButtonKind.Secondary),
                    ("Cancel", DialogResult.Cancel, ButtonKind.Ghost));
                if (answer == DialogResult.Cancel) return;
                if (answer == DialogResult.Yes && !await GetViceHook(download: true, targets: without)) return;
            }

            int ok = 0, failed = 0;
            Log("");
            foreach (var p in chosen)
            {
                Log($"{p.Label}  ({p.Folder})");
                try
                {
                    // A port that keeps its own settings keeps them: settings picked in Settings are for new installs
                    // (and ports whose settings are reset), and were already saved to the installed ports ticked then.
                    bool keepsOwn = keepSettings.Checked && File.Exists(ModFiles.IniPath(p));
                    Log("    " + ModFiles.Install(p, keepSettings.Checked, Log));
                    if (chosenSettings != null && !keepsOwn)
                    {
                        chosenSettings.Save(ModFiles.IniPath(p));
                        Log("    applied the settings you picked");
                    }
                    ok++;
                }
                catch (Exception ex)
                {
                    failed++;
                    Log("    FAILED: " + Explain(ex));
                }
            }
            RefreshAll();
            if (failed == 0)
            {
                SetStatus($"Installed in {ok} port(s).", Theme.Accent);
                ThemedDialog.Show(this, "You're set",
                    $"Sprint Indoors & Hotel Fast Travel {ModFiles.Version} is installed in {ok} port(s).\n\n" +
                    "Start the game: once you're in the world, a notification shows how to open the settings. If the game is already running, " +
                    "press Insert in game so ViceHook reloads its plugins.\n\n" +
                    "Settings are in SprintIndoorsHotelFastTravel.ini in each port's mods folder.",
                    DialogTone.Success);
            }
            else
            {
                SetStatus($"Installed in {ok}, failed in {failed}. See Details.", Theme.Error);
                if (!details.Visible) detailsButton.PerformClick();
                ThemedDialog.Show(this, "Some installs failed", $"Installed in {ok} port(s), failed in {failed}. Details shows why.", DialogTone.Warning);
            }
        }

        void DoUninstall()
        {
            var chosen = CheckedPorts().Where(ModFiles.IsInstalled).ToList();
            if (chosen.Count == 0) return;
            if (ThemedDialog.Show(this, "Remove Sprint Indoors & Hotel Fast Travel?",
                    $"This removes Sprint Indoors & Hotel Fast Travel and its settings from {chosen.Count} port(s).", DialogTone.Question,
                    ("Remove", DialogResult.Yes, ButtonKind.Primary), ("Cancel", DialogResult.Cancel, ButtonKind.Secondary)) != DialogResult.Yes)
                return;
            Log("");
            int failed = 0;
            foreach (var p in chosen)
            {
                Log($"{p.Label}  ({p.Folder})");
                try { ModFiles.Uninstall(p, Log); }
                catch (Exception ex) { failed++; Log("    FAILED: " + Explain(ex)); }
            }
            RefreshAll();
            if (failed == 0) SetStatus($"Removed from {chosen.Count} port(s).");
            else { SetStatus($"Couldn't remove it from {failed} port(s). See Details.", Theme.Error); if (!details.Visible) detailsButton.PerformClick(); }
        }

        void OpenSettings()
        {
            var ticked = CheckedPorts();
            var installed = ticked.Where(ModFiles.IsInstalled).ToList();
            var others = ticked.Except(installed).ToList();
            string Names(List<Port> ports) => string.Join(", ", ports.Select(p => p.Label));

            // Start from the first installed port's file, else what this session picked for new installs, else the
            // defaults. Installed ports get only what's changed here, so each keeps its own values for the rest.
            ModSettings start;
            try
            {
                start = installed.Count > 0 ? ModSettings.Load(ModFiles.IniPath(installed[0])) : chosenSettings?.Clone() ?? new ModSettings();
            }
            catch (Exception ex)
            {
                SetStatus($"Couldn't read the settings of {installed[0].Label}: {Explain(ex)}", Theme.Error);
                return;
            }
            string scope =
                ticked.Count == 0 ? "No ports are ticked: these are used for the ports you install to." :
                installed.Count == 0 ? "Used when you install to " + Names(others) + "." :
                (installed.Count > 1 ? $"Shows {installed[0].Label}'s settings. What you change saves to " : "Saves to ") +
                Names(installed) + (others.Count > 0 ? ", and is used when you install to the others." : ".");

            ModSettings result;
            using (var dlg = new SettingsDialog(start, scope))
            {
                if (dlg.ShowDialog(this) != DialogResult.OK || dlg.Result == null) return;
                result = dlg.Result;
            }
            // Kept for installs only when the dialog said so (no installed port ticked, or some not installed yet).
            if (installed.Count == 0 || others.Count > 0) chosenSettings = result.Clone();
            if (installed.Count == 0)
            {
                SetStatus("Settings saved for the next install.", Theme.Accent);
                return;
            }
            var changed = result.ChangedFrom(start);
            if (changed.Count == 0)
            {
                SetStatus("No settings changed.");
                return;
            }
            Log("");
            int failed = 0;
            foreach (var p in installed)
            {
                try { result.Save(ModFiles.IniPath(p), changed); Log($"Settings saved ({string.Join(", ", changed)}): {p.Label}  ({ModFiles.IniPath(p)})"); }
                catch (Exception ex) { failed++; Log($"Settings FAILED: {p.Label}: {Explain(ex)}"); }
            }
            if (failed == 0) SetStatus($"Settings saved to {installed.Count} port(s). Press Insert in game to reload.", Theme.Accent);
            else { SetStatus($"Couldn't save settings to {failed} port(s). See Details.", Theme.Error); if (!details.Visible) detailsButton.PerformClick(); }
        }

        static string Explain(Exception ex)
        {
            if (ex is UnauthorizedAccessException)
                return "Windows didn't allow writing there. Close the game, or run this setup as administrator (right-click it > Run as administrator).";
            if (ex is IOException)
                return ex.Message + " Close the game and try again.";
            return ex.Message;
        }

        void SetStatus(string text, Color? color = null)
        {
            statusLabel.Text = text;
            statusLabel.ForeColor = color ?? Theme.Muted;
        }

        void Log(string line)
        {
            if (logBox.TextLength > 0) logBox.AppendText(Environment.NewLine);
            logBox.AppendText(line);
        }

        static void OpenUrl(string url)
        {
            try { Process.Start(new ProcessStartInfo(url) { UseShellExecute = true }); } catch { }
        }
    }
}

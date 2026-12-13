using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Text.RegularExpressions;
using System.Threading;

namespace SprintIndoorsHotelFastTravelSetup
{
    /// <summary>A GTA VI PC port, and the mods folder it loads ViceHook (and so this plugin) from.</summary>
    sealed class Port
    {
        public string Kind;      // vodka, larp, minixs, victory, darner, larp-shared, custom
        public string Label;     // shown to the user
        public string Folder;    // the port's own folder (shown)
        public string ModsDir;   // where SprintIndoorsHotelFastTravel.asi goes, beside ViceHook.dll
        public string ScriptsDir; // where VISE reads Luau scripts

        public bool HasViceHook => File.Exists(Path.Combine(ModsDir, "ViceHook.dll"));
        public bool HasVise => File.Exists(Path.Combine(ModsDir, "vise-luau.asi"));

        ViceHook.Found viceHook;
        DateTime viceHookStamp;

        /// <summary>The ViceHook here and its version; read again whenever ViceHook.dll changes.</summary>
        public ViceHook.Found ViceHookFound
        {
            get
            {
                string dll = Path.Combine(ModsDir, ViceHook.DllName);
                DateTime stamp = DateTime.MinValue;
                try { if (File.Exists(dll)) stamp = File.GetLastWriteTimeUtc(dll); } catch { }
                if (viceHook == null || stamp != viceHookStamp)
                {
                    viceHook = ViceHook.Detect(ModsDir);
                    viceHookStamp = stamp;
                }
                return viceHook;
            }
        }

        /// <summary>True when the mod can't run here as it should: no ViceHook (and no VISE), or one older than ViceHook.Minimum.</summary>
        public bool NeedsViceHook => ViceHookFound.Present ? ViceHookFound.TooOld : !HasVise;
        public string AsiPath => Path.Combine(ModsDir, ModFiles.AsiName);

        /// <summary>The installed plugin's version, "" when it isn't installed, "?" when unreadable.</summary>
        public string InstalledVersion
        {
            get
            {
                if (!File.Exists(AsiPath)) return "";
                try
                {
                    var v = FileVersionInfo.GetVersionInfo(AsiPath).ProductVersion;
                    return string.IsNullOrWhiteSpace(v) ? "?" : v.Trim();
                }
                catch { return "?"; }
            }
        }
    }

    /// <summary>A folder with game_scarlett_master.exe.</summary>
    sealed class GameInstall
    {
        public const uint Build1021 = 1794606036; // PE timestamp of game_scarlett_master.exe 1.0.2.1
        public string Dir;
        public uint Timestamp;
        public string Source;

        public bool Supported => Timestamp == Build1021;
        public string BuildName => Timestamp == Build1021 ? "1.0.2.1" : Timestamp == 0 ? "unreadable" : $"unknown (PE timestamp {Timestamp})";

        public static GameInstall TryRead(string dir, string source)
        {
            if (string.IsNullOrWhiteSpace(dir)) return null;
            try
            {
                dir = Path.GetFullPath(dir.Trim().Trim('"'));
                var exe = Path.Combine(dir, Detection.GameExe);
                if (!File.Exists(exe))
                {
                    // Some tools store the folder above "game".
                    var sub = Path.Combine(dir, "game", Detection.GameExe);
                    if (!File.Exists(sub)) return null;
                    dir = Path.Combine(dir, "game");
                    exe = sub;
                }
                return new GameInstall { Dir = dir.TrimEnd('\\'), Timestamp = ReadPeTimestamp(exe), Source = source };
            }
            catch { return null; }
        }

        static uint ReadPeTimestamp(string exe)
        {
            try
            {
                using (var f = new FileStream(exe, FileMode.Open, FileAccess.Read, FileShare.ReadWrite))
                using (var r = new BinaryReader(f))
                {
                    if (r.ReadUInt16() != 0x5A4D) return 0; // MZ
                    f.Position = 0x3C;
                    uint pe = r.ReadUInt32();
                    if (pe > 0x1000) return 0;
                    f.Position = pe;
                    if (r.ReadUInt32() != 0x00004550) return 0; // PE\0\0
                    f.Position = pe + 8;
                    return r.ReadUInt32();
                }
            }
            catch { return 0; }
        }
    }

    /// <summary>Finds the ports and game installs on this PC.</summary>
    sealed class Detection
    {
        public const string GameExe = "game_scarlett_master.exe";

        readonly object gate = new object();
        readonly List<Port> ports = new List<Port>();
        readonly List<GameInstall> games = new List<GameInstall>();

        public event Action<Port> PortFound;
        public event Action<GameInstall> GameFound;

        public List<Port> Ports { get { lock (gate) return ports.ToList(); } }
        public List<GameInstall> Games { get { lock (gate) return games.ToList(); } }

        static string Local => Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        static string Roaming => Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData);
        static string Home => Environment.GetFolderPath(Environment.SpecialFolder.UserProfile);

        static string Norm(string p)
        {
            try { return Path.GetFullPath(p).TrimEnd('\\'); } catch { return p?.TrimEnd('\\'); }
        }

        void AddPort(string kind, string label, string folder, string mods, string scripts)
        {
            var port = new Port { Kind = kind, Label = label, Folder = Norm(folder), ModsDir = Norm(mods), ScriptsDir = Norm(scripts) };
            lock (gate)
            {
                if (ports.Any(p => string.Equals(p.ModsDir, port.ModsDir, StringComparison.OrdinalIgnoreCase))) return;
                ports.Add(port);
            }
            PortFound?.Invoke(port);
        }

        void AddGame(string dir, string source)
        {
            var g = GameInstall.TryRead(dir, source);
            if (g == null) return;
            lock (gate)
            {
                if (games.Any(x => string.Equals(x.Dir, g.Dir, StringComparison.OrdinalIgnoreCase))) return;
                games.Add(g);
            }
            GameFound?.Invoke(g);
        }

        static bool Has(string dir, string file) => File.Exists(Path.Combine(dir, file));

        static bool HasLarpExe(string bin)
        {
            try { return Directory.Exists(bin) && Directory.EnumerateFiles(bin, "larp*.exe").Any(); }
            catch { return false; }
        }

        static string LarpLabel(string root)
        {
            string name = (Path.GetFileName(root) + " " + Path.GetFileName(Path.GetDirectoryName(root) ?? "")).ToLowerInvariant();
            string exeNames = "";
            try { exeNames = string.Join(" ", Directory.EnumerateFiles(Path.Combine(root, "bin"), "larp*.exe").Select(Path.GetFileName)).ToLowerInvariant(); }
            catch { }
            if (File.Exists(Path.Combine(Path.GetDirectoryName(root) ?? root, "Nerr Launcher.exe"))) return "Nerr (larp)";
            if (name.Contains("xmem") || exeNames.Contains("xmem")) return "larp-xmem";
            if (name.Contains("amd") || exeNames.Contains("amd")) return "larp-amd";
            if (name.Contains("gim") || Has(root, "play.cmd")) return "Gimmzy (larp)";
            return "LarpCity / larp";
        }

        /// <summary>
        /// Works out which port FOLDER is (its own folder, its bin folder, its mods folder or an .exe in it) and adds it.
        /// Returns true when it was recognised.
        /// </summary>
        public bool AddPortFolder(string folder, bool allowCustom = false)
        {
            if (string.IsNullOrWhiteSpace(folder)) return false;
            folder = folder.Trim().Trim('"');
            if (File.Exists(folder)) folder = Path.GetDirectoryName(folder);
            if (!Directory.Exists(folder)) return false;
            folder = Norm(folder);
            string leaf = Path.GetFileName(folder);
            string parent = Path.GetDirectoryName(folder);

            // VODKA: vodka.exe (older releases: larp.exe beside vodka-launcher.exe). Mods beside the exe.
            if (Has(folder, "vodka.exe") || (Has(folder, "larp.exe") && Has(folder, "vodka-launcher.exe")))
            {
                AddPort("vodka", "VODKA", folder, Path.Combine(folder, "mods"), Path.Combine(folder, "scripts"));
                return true;
            }
            // MiniXS: <exe folder>\mods and, from a bin folder, <folder above>\mods. Prefer one already set up.
            if (Has(folder, "MiniXS.exe"))
            {
                string own = Path.Combine(folder, "mods"), up = parent != null ? Path.Combine(parent, "mods") : own;
                string use = own;
                if (string.Equals(leaf, "bin", StringComparison.OrdinalIgnoreCase) && Has(up, "ViceHook.dll") && !Has(own, "ViceHook.dll")) use = up;
                AddPort("minixs", "MiniXS", folder, use, Path.Combine(folder, "scripts"));
                return true;
            }
            // The larp family (LarpCity, Gimmzy, larp-amd, larp-xmem, Nerr): <root>\bin\larp*.exe, mods in <root>\mods.
            foreach (var root in new[] { folder, Path.Combine(folder, "runtime") })
            {
                if (!HasLarpExe(Path.Combine(root, "bin"))) continue;
                AddPort("larp", LarpLabel(root), root, Path.Combine(root, "mods"), Path.Combine(root, "bin", "scripts"));
                AddGame(ReadFirstLine(Path.Combine(root, "game-dir.txt")), "game-dir.txt of " + LarpLabel(root));
                return true;
            }
            // Its bin folder, or its mods folder: look one folder up.
            if (parent != null && (string.Equals(leaf, "bin", StringComparison.OrdinalIgnoreCase) || string.Equals(leaf, "mods", StringComparison.OrdinalIgnoreCase)))
            {
                if (AddPortFolder(parent)) return true;
            }
            if (allowCustom && (string.Equals(leaf, "mods", StringComparison.OrdinalIgnoreCase) || Has(folder, "ViceHook.dll")))
            {
                AddPort("custom", "Other port (" + leaf + ")", parent ?? folder, folder, Path.Combine(parent ?? folder, "scripts"));
                return true;
            }
            return false;
        }

        static string ReadFirstLine(string file)
        {
            try { return File.Exists(file) ? File.ReadLines(file).FirstOrDefault(l => !string.IsNullOrWhiteSpace(l))?.Trim().Trim('"') : null; }
            catch { return null; }
        }

        /// <summary>The fast places: launcher settings, remembered folders, running ports, per-user folders.</summary>
        public void QuickScan()
        {
            // VODKA's launcher: paths.larpExe and paths.gameDir in launcher-config.json.
            try
            {
                var cfg = Path.Combine(Roaming, "app.skuza.vodka", "launcher-config.json");
                if (File.Exists(cfg))
                {
                    string json = File.ReadAllText(cfg);
                    var exe = JsonString(json, "larpExe");
                    if (exe != null) AddPortFolder(exe);
                    AddGame(JsonString(json, "gameDir"), "VODKA launcher");
                }
            }
            catch { }

            // Folders Kerosene's installer remembered.
            foreach (var memo in new[] { "installer-vodka-folder.txt", "installer-larp-folder.txt" })
            {
                var line = ReadFirstLine(Path.Combine(Local, "Kerosene", memo));
                if (line != null) AddPortFolder(line);
            }

            // Running ports.
            foreach (var proc in SafeProcesses())
            {
                try
                {
                    string n = proc.ProcessName.ToLowerInvariant();
                    if (n == "vodka" || n.StartsWith("larp") || n.StartsWith("minixs") || n.StartsWith("victory") || n == "darner")
                        AddPortFolder(Path.GetDirectoryName(proc.MainModule.FileName));
                }
                catch { }
                finally { proc.Dispose(); }
            }

            // Per-user mods folders.
            var victory = Path.Combine(Local, "victory");
            if (Directory.Exists(victory)) AddPort("victory", "victory-bogdy / VIctory", victory, Path.Combine(victory, "mods"), Path.Combine(victory, "scripts"));
            var darner = Path.Combine(Local, "darner");
            if (Directory.Exists(darner)) AddPort("darner", "darner", darner, Path.Combine(darner, "mods"), Path.Combine(darner, "scripts"));
            var larpShared = Path.Combine(Local, "larp", "mods");
            if (Directory.Exists(larpShared)) AddPort("larp-shared", "All larp-based ports (shared)", Path.Combine(Local, "larp"), larpShared, Path.Combine(Local, "larp", "scripts"));
        }

        static IEnumerable<Process> SafeProcesses()
        {
            try { return Process.GetProcesses(); } catch { return Enumerable.Empty<Process>(); }
        }

        static string JsonString(string json, string key)
        {
            var m = Regex.Match(json, "\"" + Regex.Escape(key) + "\"\\s*:\\s*\"((?:[^\"\\\\]|\\\\.)*)\"");
            if (!m.Success) return null;
            return Regex.Unescape(m.Groups[1].Value);
        }

        static readonly HashSet<string> SkipNames = new HashSet<string>(StringComparer.OrdinalIgnoreCase)
        {
            "Windows", "Program Files", "Program Files (x86)", "ProgramData", "$Recycle.Bin", "System Volume Information",
            "Recovery", "PerfLogs", "AppData", "node_modules", ".git", "cache", "shader-replace", "D3D12", "dlss", "fsr",
            "xess", "streamline", "data", "logs", "Saves", "WinSxS", "Microsoft", "Steam", "steamapps",
        };

        /// <summary>
        /// Looks through the user's folders and every fixed drive, MAXDEPTH folders deep, for ports and the game.
        /// </summary>
        public void DriveScan(CancellationToken cancel, Action<string> progress, int maxDepth = 4)
        {
            var roots = new List<string>();
            foreach (var sub in new[] { "Desktop", "Downloads", "Documents", "Games" }) roots.Add(Path.Combine(Home, sub));
            var oneDrive = Environment.GetEnvironmentVariable("OneDrive");
            if (!string.IsNullOrEmpty(oneDrive)) { roots.Add(Path.Combine(oneDrive, "Desktop")); roots.Add(Path.Combine(oneDrive, "Documents")); }
            try
            {
                foreach (var d in DriveInfo.GetDrives())
                    if (d.DriveType == DriveType.Fixed && d.IsReady) roots.Add(d.RootDirectory.FullName);
            }
            catch { }

            var seen = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            foreach (var root in roots)
            {
                if (cancel.IsCancellationRequested) return;
                if (!Directory.Exists(root)) continue;
                progress?.Invoke(root);
                var queue = new Queue<(string dir, int depth)>();
                queue.Enqueue((root, 0));
                while (queue.Count > 0)
                {
                    if (cancel.IsCancellationRequested) return;
                    var (dir, depth) = queue.Dequeue();
                    if (!seen.Add(Norm(dir))) continue;
                    Visit(dir);
                    if (depth >= maxDepth) continue;
                    IEnumerable<string> subs;
                    try { subs = Directory.EnumerateDirectories(dir).ToList(); }
                    catch { continue; }
                    foreach (var s in subs)
                    {
                        string name = Path.GetFileName(s);
                        if (SkipNames.Contains(name) || name.StartsWith(".")) continue;
                        try { if ((File.GetAttributes(s) & FileAttributes.ReparsePoint) != 0) continue; } catch { continue; }
                        queue.Enqueue((s, depth + 1));
                    }
                }
            }
        }

        void Visit(string dir)
        {
            try
            {
                if (Has(dir, GameExe)) AddGame(dir, "found on disk");
                if (Has(dir, "vodka.exe") || Has(dir, "MiniXS.exe") || HasLarpExe(Path.Combine(dir, "bin")) ||
                    HasLarpExe(Path.Combine(dir, "runtime", "bin")))
                    AddPortFolder(dir);
            }
            catch { }
        }
    }
}

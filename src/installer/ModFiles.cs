using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;

namespace SprintIndoorsHotelFastTravelSetup
{
    /// <summary>The mod's files, carried inside this setup program, and putting them in place.</summary>
    static class ModFiles
    {
        public const string AsiName = "SprintIndoorsHotelFastTravel.asi";
        public const string IniName = "SprintIndoorsHotelFastTravel.ini";
        /// <summary>The player's saved hotel spots for fast travel: written by the mod in game, never replaced.</summary>
        public const string HotelsName = "SprintIndoorsHotelFastTravel-hotels.ini";
        public const string LuauName = "sprint_indoors_hotel_fast_travel.luau";

        public static string Version
        {
            get
            {
                var v = Assembly.GetExecutingAssembly().GetName().Version;
                return $"{v.Major}.{v.Minor}.{v.Build}";
            }
        }

        /// <summary>The default SprintIndoorsHotelFastTravel.ini text carried in this program.</summary>
        public static string DefaultIni()
        {
            using (var s = Assembly.GetExecutingAssembly().GetManifestResourceStream("payload/" + IniName))
            {
                if (s == null) throw new InvalidOperationException($"{IniName} is missing from this setup program (a broken build).");
                using (var r = new StreamReader(s)) return r.ReadToEnd();
            }
        }

        public static string IniPath(Port port) => Path.Combine(port.ModsDir, IniName);

        static void Extract(string name, string dest)
        {
            using (var s = Assembly.GetExecutingAssembly().GetManifestResourceStream("payload/" + name))
            {
                if (s == null) throw new InvalidOperationException($"{name} is missing from this setup program (a broken build).");
                // Write beside it first, then swap, so a failed copy never leaves half a file.
                string tmp = dest + ".new";
                try
                {
                    using (var f = File.Create(tmp)) s.CopyTo(f);
                    if (File.Exists(dest)) File.Delete(dest);  // fails while the game has the .asi loaded
                    File.Move(tmp, dest);
                }
                catch
                {
                    try { File.Delete(tmp); } catch { }  // no stray .new file left behind
                    throw;
                }
            }
        }

        /// <summary>Installs into one port. Returns lines for the log.</summary>
        public static string Install(Port port, bool keepSettings, Action<string> log)
        {
            Directory.CreateDirectory(port.ModsDir);
            string result = "installed";
            bool vise = port.HasVise;
            bool viceHook = port.HasViceHook;

            if (viceHook || !vise)
            {
                Extract(AsiName, Path.Combine(port.ModsDir, AsiName));
                log($"    {AsiName} -> {port.ModsDir}");
                string ini = Path.Combine(port.ModsDir, IniName);
                if (File.Exists(ini) && keepSettings)
                {
                    log($"    kept your {IniName}");
                }
                else
                {
                    Extract(IniName, ini);
                    log($"    {IniName} -> {port.ModsDir}");
                }
                string hotels = Path.Combine(port.ModsDir, HotelsName);
                if (File.Exists(hotels))
                {
                    log($"    kept your saved hotel spots ({HotelsName})");
                }
                else
                {
                    Extract(HotelsName, hotels);
                    log($"    {HotelsName} -> {port.ModsDir}");
                }
            }
            // The VISE edition only where ViceHook isn't: the .asi does all it does, and both running would mean
            // turning one off leaves the other on. An earlier install's copy goes.
            string luau = Path.Combine(port.ScriptsDir, LuauName);
            if (vise && !viceHook)
            {
                Directory.CreateDirectory(port.ScriptsDir);
                Extract(LuauName, luau);
                log($"    {LuauName} -> {port.ScriptsDir} (VISE)");
            }
            else if (viceHook && File.Exists(luau))
            {
                File.Delete(luau);
                log($"    removed {luau} (the ViceHook plugin covers it)");
            }
            if (!viceHook && !vise) result = "installed (waits for ViceHook)";
            return result;
        }

        public static void Uninstall(Port port, Action<string> log)
        {
            foreach (var path in new[] {
                Path.Combine(port.ModsDir, AsiName), Path.Combine(port.ModsDir, IniName), Path.Combine(port.ScriptsDir, LuauName) })
            {
                if (!File.Exists(path)) continue;
                File.Delete(path);
                log($"    removed {path}");
            }
            // Hotel spots take a walk through the game to save: keep them unless there are none.
            string hotels = Path.Combine(port.ModsDir, HotelsName);
            if (File.Exists(hotels))
            {
                if (HasSavedHotels(hotels))
                    log($"    kept {hotels} (your saved hotel spots; delete it yourself if you don't need them)");
                else
                {
                    File.Delete(hotels);
                    log($"    removed {hotels}");
                }
            }
        }

        static bool HasSavedHotels(string path)
        {
            try
            {
                foreach (var line in File.ReadAllLines(path))
                {
                    string t = line.Trim();
                    if (t.StartsWith("[") && t.EndsWith("]")) return true;
                }
            }
            catch (IOException) { return true; }
            return false;
        }

        public static bool IsInstalled(Port port) =>
            File.Exists(Path.Combine(port.ModsDir, AsiName)) || File.Exists(Path.Combine(port.ScriptsDir, LuauName));
    }
}
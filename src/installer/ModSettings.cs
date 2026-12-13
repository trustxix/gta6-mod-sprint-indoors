using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows.Forms;

namespace SprintIndoorsHotelFastTravelSetup
{
    /// <summary>The settings in SprintIndoorsHotelFastTravel.ini, read and written the way the plugin reads them.</summary>
    sealed class ModSettings
    {
        const string Section = "SprintIndoorsHotelFastTravel";

        public bool Enabled = true;
        public bool SprintIndoors = true;
        public bool RunInShops = true;
        public bool LiftIndoorSpeedCap = true;
        public bool Notifications = true;
        /// <summary>The key's name as the plugin reads it (F9, NUMPAD5, K, ...), or "none".</summary>
        public string ToggleKey = "none";
        public bool FastTravel = true;
        /// <summary>Keyboard key for the hotel fast travel prompt (Ctrl + it saves spots), or "none".</summary>
        public string FastTravelKey = "J";
        /// <summary>Pad button for the prompt: A, B, X, Y, LB, RB, LT, RT, DPAD_*, MENU, VIEW, LS, RS or "none".</summary>
        public string FastTravelButton = "DPAD_DOWN";
        public bool OffDuringMissions = true;
        public string FastTravelUpKey = "K";
        public string FastTravelUpButton = "DPAD_UP";
        public string PromptStyle = "minimal";    // minimal | card
        public string TravelFade = "game";        // game | overlay | off
        public bool OverlayOnTop = true;
        public bool DeveloperMode = false;
        public string DevMenuKey = "F1";

        public static readonly (string name, string label)[] PromptStyles = { ("minimal", "Minimal"), ("card", "Card") };
        public static readonly (string name, string label)[] TravelFades = { ("game", "Game"), ("overlay", "Overlay"), ("off", "Off") };

        public ModSettings Clone() => (ModSettings)MemberwiseClone();

        /// <summary>Reads PATH; values that are missing or unreadable keep their defaults.</summary>
        public static ModSettings Load(string path)
        {
            var s = new ModSettings();
            if (!File.Exists(path)) return s;
            var values = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
            bool inSection = false;
            foreach (var raw in File.ReadAllLines(path))
            {
                string line = raw.Trim();
                if (line.StartsWith("[")) { inSection = line.Equals("[" + Section + "]", StringComparison.OrdinalIgnoreCase); continue; }
                if (!inSection || line.StartsWith(";") || line.StartsWith("#")) continue;
                int eq = line.IndexOf('=');
                if (eq > 0) values[line.Substring(0, eq).Trim()] = StripComment(line.Substring(eq + 1));
            }
            s.Enabled = Bool(values, "Enabled", s.Enabled);
            s.SprintIndoors = Bool(values, "SprintIndoors", s.SprintIndoors);
            s.RunInShops = Bool(values, "RunInShops", s.RunInShops);
            s.LiftIndoorSpeedCap = Bool(values, "LiftIndoorSpeedCap", s.LiftIndoorSpeedCap);
            s.Notifications = Bool(values, "Notifications", s.Notifications);
            if (values.TryGetValue("ToggleKey", out var key) && key.Length > 0) s.ToggleKey = key;
            s.FastTravel = Bool(values, "FastTravel", s.FastTravel);
            if (values.TryGetValue("FastTravelKey", out var ftKey) && ftKey.Length > 0) s.FastTravelKey = ftKey;
            if (values.TryGetValue("FastTravelButton", out var ftPad) && ftPad.Length > 0) s.FastTravelButton = ftPad.ToUpperInvariant();
            s.OffDuringMissions = Bool(values, "OffDuringMissions", s.OffDuringMissions);
            if (values.TryGetValue("FastTravelUpKey", out var upKey) && upKey.Length > 0) s.FastTravelUpKey = upKey;
            if (values.TryGetValue("FastTravelUpButton", out var upPad) && upPad.Length > 0) s.FastTravelUpButton = upPad.ToUpperInvariant();
            // Same reading as the plugin: only "card" is the card; off/none turn the fade off, overlay is the mod's own.
            if (values.TryGetValue("PromptStyle", out var style))
                s.PromptStyle = style.Equals("card", StringComparison.OrdinalIgnoreCase) ? "card" : "minimal";
            if (values.TryGetValue("TravelFade", out var fade) && fade.Length > 0)
                s.TravelFade = fade.Equals("off", StringComparison.OrdinalIgnoreCase) || fade.Equals("none", StringComparison.OrdinalIgnoreCase) ? "off"
                             : fade.Equals("overlay", StringComparison.OrdinalIgnoreCase) ? "overlay" : "game";
            s.OverlayOnTop = Bool(values, "OverlayOnTop", s.OverlayOnTop);
            s.DeveloperMode = Bool(values, "DeveloperMode", s.DeveloperMode);
            if (values.TryGetValue("DevMenuKey", out var devKey) && devKey.Length > 0) s.DevMenuKey = devKey;
            return s;
        }

        // Like GetPrivateProfileString, which the plugin uses: the whole value, trimmed (an inline ; is part of it).
        static string StripComment(string v) => v.Trim().Trim('"');

        // Same rule as the plugin: 1/true/yes/on are on, anything else is off.
        static bool Bool(Dictionary<string, string> values, string key, bool def)
        {
            if (!values.TryGetValue(key, out var v) || v.Length == 0) return def;
            return v == "1" || v.Equals("true", StringComparison.OrdinalIgnoreCase) || v.Equals("yes", StringComparison.OrdinalIgnoreCase) ||
                   v.Equals("on", StringComparison.OrdinalIgnoreCase);
        }

        /// <summary>The ini keys whose values differ between FROM and this.</summary>
        public HashSet<string> ChangedFrom(ModSettings from)
        {
            var mine = Values().ToDictionary(kv => kv.Key, kv => kv.Value, StringComparer.OrdinalIgnoreCase);
            var changed = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            foreach (var kv in from.Values())
                if (!string.Equals(mine[kv.Key], kv.Value, StringComparison.OrdinalIgnoreCase)) changed.Add(kv.Key);
            return changed;
        }

        /// <summary>
        /// Writes these settings into the ini at PATH, keeping its comments and other keys (a missing file starts
        /// from the default one). With ONLY, writes just those keys, so each port keeps its own values for the rest.
        /// </summary>
        public void Save(string path, ICollection<string> only = null)
        {
            var lines = (File.Exists(path) ? File.ReadAllText(path) : ModFiles.DefaultIni())
                .Replace("\r\n", "\n").Split('\n').ToList();
            var wanted = Values().Where(kv => only == null || only.Contains(kv.Key)).ToList();
            if (wanted.Count == 0) return;
            SaveLines(path, lines, wanted);
        }

        List<KeyValuePair<string, string>> Values()
        {
            return new List<KeyValuePair<string, string>>
            {
                Pair("Enabled", Enabled), Pair("SprintIndoors", SprintIndoors), Pair("RunInShops", RunInShops),
                Pair("LiftIndoorSpeedCap", LiftIndoorSpeedCap),
                new KeyValuePair<string, string>("ToggleKey", string.IsNullOrWhiteSpace(ToggleKey) ? "none" : ToggleKey),
                Pair("Notifications", Notifications),
                Pair("FastTravel", FastTravel),
                new KeyValuePair<string, string>("FastTravelKey", string.IsNullOrWhiteSpace(FastTravelKey) ? "none" : FastTravelKey),
                new KeyValuePair<string, string>("FastTravelButton", string.IsNullOrWhiteSpace(FastTravelButton) ? "none" : FastTravelButton),
                Pair("OffDuringMissions", OffDuringMissions),
                new KeyValuePair<string, string>("FastTravelUpKey", string.IsNullOrWhiteSpace(FastTravelUpKey) ? "none" : FastTravelUpKey),
                new KeyValuePair<string, string>("FastTravelUpButton", string.IsNullOrWhiteSpace(FastTravelUpButton) ? "none" : FastTravelUpButton),
                new KeyValuePair<string, string>("PromptStyle", PromptStyle == "card" ? "card" : "minimal"),
                new KeyValuePair<string, string>("TravelFade", string.IsNullOrWhiteSpace(TravelFade) ? "game" : TravelFade),
                Pair("OverlayOnTop", OverlayOnTop),
                Pair("DeveloperMode", DeveloperMode),
                new KeyValuePair<string, string>("DevMenuKey", string.IsNullOrWhiteSpace(DevMenuKey) ? "none" : DevMenuKey),
            };
        }

        static void SaveLines(string path, List<string> lines, List<KeyValuePair<string, string>> wanted)
        {
            var done = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            int sectionStart = -1, sectionEnd = lines.Count;
            for (int i = 0; i < lines.Count; i++)
            {
                string t = lines[i].Trim();
                if (t.StartsWith("["))
                {
                    if (sectionStart >= 0) { sectionEnd = i; break; }
                    if (t.Equals("[" + Section + "]", StringComparison.OrdinalIgnoreCase)) sectionStart = i;
                    continue;
                }
                if (sectionStart < 0 || t.StartsWith(";") || t.StartsWith("#")) continue;
                foreach (var kv in wanted)
                {
                    var m = Regex.Match(lines[i], @"^(\s*" + kv.Key + @"\s*=[ \t]*)(.*)$", RegexOptions.IgnoreCase);
                    if (!m.Success) continue;
                    lines[i] = m.Groups[1].Value + kv.Value;
                    done.Add(kv.Key);
                }
            }
            if (sectionStart < 0)
            {
                if (lines.Count > 0 && lines[lines.Count - 1].Trim().Length > 0) lines.Add("");
                lines.Add("[" + Section + "]");
                sectionEnd = lines.Count;
            }
            // Keys the file didn't have go at the end of the section, before any blank lines.
            int at = sectionEnd;
            while (at > 0 && lines[at - 1].Trim().Length == 0 && at - 1 > sectionStart) at--;
            foreach (var kv in wanted.Where(kv => !done.Contains(kv.Key)))
                lines.Insert(at++, kv.Key + " = " + kv.Value);

            string text = string.Join("\r\n", lines);
            if (!text.EndsWith("\r\n")) text += "\r\n";
            Directory.CreateDirectory(Path.GetDirectoryName(path));
            string tmp = path + ".new";
            File.WriteAllText(tmp, text, new UTF8Encoding(false));
            if (File.Exists(path)) File.Delete(path);
            File.Move(tmp, path);
        }

        static KeyValuePair<string, string> Pair(string k, bool v) => new KeyValuePair<string, string>(k, v ? "true" : "false");

        // ---- Hotkey names --------------------------------------------------------------------------

        /// <summary>The plugin's name for KEY, or null when the plugin can't use it.</summary>
        public static string KeyName(Keys key)
        {
            if (key >= Keys.F1 && key <= Keys.F24) return "F" + (key - Keys.F1 + 1);
            if (key >= Keys.NumPad0 && key <= Keys.NumPad9) return "NUMPAD" + (key - Keys.NumPad0);
            if (key >= Keys.A && key <= Keys.Z) return ((char)('A' + (key - Keys.A))).ToString();
            if (key >= Keys.D0 && key <= Keys.D9) return ((char)('0' + (key - Keys.D0))).ToString();
            switch (key)
            {
                case Keys.Insert: return "INSERT";
                case Keys.Delete: return "DELETE";
                case Keys.Home: return "HOME";
                case Keys.End: return "END";
                case Keys.PageUp: return "PAGEUP";
                case Keys.PageDown: return "PAGEDOWN";
                case Keys.Pause: return "PAUSE";
                case Keys.Scroll: return "SCROLLLOCK";
                case Keys.Multiply: return "MULTIPLY";
                case Keys.Add: return "ADD";
                case Keys.Subtract: return "SUBTRACT";
                case Keys.Divide: return "DIVIDE";
                case Keys.Decimal: return "DECIMAL";
            }
            return null;
        }

        /// <summary>How the key reads on screen.</summary>
        public static string KeyLabel(string name)
        {
            if (string.IsNullOrWhiteSpace(name) || name.Equals("none", StringComparison.OrdinalIgnoreCase)) return "None";
            string n = name.ToUpperInvariant();
            if (n.StartsWith("NUMPAD")) return "Num " + n.Substring(6);
            switch (n)
            {
                case "PAGEUP": return "Page Up";
                case "PAGEDOWN": return "Page Down";
                case "SCROLLLOCK": return "Scroll Lock";
                case "MULTIPLY": return "Num *";
                case "ADD": return "Num +";
                case "SUBTRACT": return "Num -";
                case "DIVIDE": return "Num /";
                case "DECIMAL": return "Num .";
                case "INSERT": return "Insert";
                case "DELETE": return "Delete";
                case "HOME": return "Home";
                case "END": return "End";
                case "PAUSE": return "Pause";
            }
            return name;
        }

        /// <summary>Pad buttons the mod reads: (ini name, label).</summary>
        public static readonly (string name, string label)[] PadButtons =
        {
            ("none", "None"), ("A", "A / Cross"), ("B", "B / Circle"), ("X", "X / Square"), ("Y", "Y / Triangle"),
            ("LB", "LB / L1"), ("RB", "RB / R1"), ("LT", "LT / L2"), ("RT", "RT / R2"),
            ("DPAD_UP", "D-pad Up"), ("DPAD_DOWN", "D-pad Down"), ("DPAD_LEFT", "D-pad Left"), ("DPAD_RIGHT", "D-pad Right"),
            ("VIEW", "View / Share"), ("MENU", "Menu / Options"), ("LS", "Left stick press"), ("RS", "Right stick press"),
        };

        public static string PadLabel(string name)
        {
            string n = (name ?? "").ToUpperInvariant();
            if (n == "START") n = "MENU";
            if (n == "BACK") n = "VIEW";
            foreach (var p in PadButtons)
                if (p.name.Equals(n, StringComparison.OrdinalIgnoreCase)) return p.label;
            return "None";
        }

        /// <summary>Why KEY is a poor choice, or null.</summary>
        public static string KeyClash(string name)
        {
            switch ((name ?? "").ToUpperInvariant())
            {
                case "INSERT": return "ViceHook reloads its plugins with Insert, so this would do both.";
                case "F5": case "F6": case "F7": case "F8": case "F9": case "F10": return "VODKA uses F5 to F10 for its own menus.";
                case "F2": case "F3": case "F4": case "F11": case "F12": return "Kerosene uses F2 to F4, F11 and F12.";
            }
            if (name != null && name.Length == 1 && char.IsLetterOrDigit(name[0]))
                return "Letters and digits also fire while you play (W, A, S, D, ...). A key like Num 9 or F13 is safer.";
            return null;
        }
    }
}

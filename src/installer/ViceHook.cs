using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Security.Cryptography;
using System.Text.RegularExpressions;
using System.Threading.Tasks;

namespace SprintIndoorsHotelFastTravelSetup
{
    /// <summary>
    /// ViceHook, the plugin loader the mod runs on: getting its latest release from GitHub, or taking a copy the user
    /// already has, and putting ViceHook.dll (and ViceMenu.asi, which comes with it) into a port's mods folder.
    /// </summary>
    static class ViceHook
    {
        public const string Page = "https://github.com/0x000NULL/vicehook";
        public const string ReleasesPage = Page + "/releases/latest";
        const string LatestApi = "https://api.github.com/repos/0x000NULL/vicehook/releases/latest";
        const string DownloadPrefix = Page + "/releases/download/";

        public const string DllName = "ViceHook.dll";

        /// <summary>
        /// The oldest ViceHook the mod is fully at home on: 0.7.0 added blockGameKey, which keeps the prompt's keys
        /// (arrows, 1-4, Backspace) from reaching the game. 0.7.0 and 0.8.0 only shipped inside 0.9.0.
        /// </summary>
        public static readonly Version Minimum = new Version(0, 7, 0);

        /// <summary>
        /// Exports by the release that added them, newest first, from the export tables of every release on GitHub and
        /// ViceHook's changelog. ViceHook.dll has no version resource, so this is how a copy's version is told apart.
        /// </summary>
        static readonly (string export, Version since)[] Markers =
        {
            ("pluginsReload", new Version(0, 9, 0)),
            ("blockGameKey", new Version(0, 7, 0)),
            ("flowRun", new Version(0, 6, 0)),
            ("addStoryCash", new Version(0, 5, 0)),
            ("spawnObject", new Version(0, 3, 0)),
            ("showNotification", new Version(0, 2, 0)),
        };

        /// <summary>What's known about the ViceHook in a mods folder.</summary>
        public sealed class Found
        {
            public bool Present;
            /// <summary>The version, or the oldest it can be when not Exact; null when the DLL couldn't be read.</summary>
            public Version Version;
            /// <summary>True when ViceHook.log named the version; false when it was worked out from the exports.</summary>
            public bool Exact;

            public bool TooOld => Present && Version != null && Version < Minimum;
            public string VersionText => Version == null ? "" : Exact ? Version.ToString(3) : Version.ToString(3) + "+";
        }

        /// <summary>
        /// Finds the ViceHook in MODSDIR and its version: ViceHook.log's first line when the log is newer than the DLL
        /// and agrees with its exports, else the oldest release with all of its exports.
        /// </summary>
        public static Found Detect(string modsDir)
        {
            string dll = Path.Combine(modsDir, DllName);
            if (!File.Exists(dll)) return new Found();
            var found = new Found { Present = true };

            var exports = ExportNames(dll);
            if (exports.Count == 0) return found; // unreadable: unknown, not flagged
            Version floor = new Version(0, 1, 0), ceiling = null;
            foreach (var m in Markers)
            {
                if (exports.Contains(m.export)) { floor = m.since; break; }
                ceiling = m.since; // an export it lacks: it is older than this release
            }
            found.Version = floor;

            try
            {
                string log = Path.Combine(modsDir, "ViceHook.log");
                if (File.Exists(log) && File.GetLastWriteTimeUtc(log) >= File.GetLastWriteTimeUtc(dll))
                {
                    string first;
                    using (var f = new FileStream(log, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
                    using (var r = new StreamReader(f)) first = r.ReadLine() ?? "";
                    var m = Regex.Match(first, @"ViceHook (\d+\.\d+\.\d+)");
                    if (m.Success && Version.TryParse(m.Groups[1].Value, out var v) && v >= floor && (ceiling == null || v < ceiling))
                    {
                        found.Version = v;
                        found.Exact = true;
                    }
                }
            }
            catch { }
            return found;
        }
        /// <summary>The files a ViceHook release puts in the mods folder. ViceMenu.ini (its settings) is never touched.</summary>
        static readonly string[] Files = { DllName, "ViceMenu.asi" };

        /// <summary>A ViceHook ready to copy: a folder holding ViceHook.dll (and maybe ViceMenu.asi).</summary>
        public sealed class Source : IDisposable
        {
            public string Dir;
            public string Version;   // "0.9.0", or "" when unknown (a copy the user picked)
            public string Origin;    // for the log
            internal string TempDir; // deleted on Dispose

            public void Dispose()
            {
                if (TempDir == null) return;
                try { Directory.Delete(TempDir, true); } catch { }
                TempDir = null;
            }
        }

        static string NewTempDir()
        {
            var dir = Path.Combine(Path.GetTempPath(), "SprintIndoorsHotelFastTravel-Setup", Guid.NewGuid().ToString("N"));
            Directory.CreateDirectory(dir);
            return dir;
        }

        static WebClient NewClient()
        {
            var web = new WebClient();
            web.Headers[HttpRequestHeader.UserAgent] = "SprintIndoorsHotelFastTravel-Setup";
            return web;
        }

        /// <summary>
        /// Downloads the latest ViceHook release from GitHub, checks it against the .sha256 published with it, and
        /// unpacks it. PROGRESS gets short status lines.
        /// </summary>
        public static async Task<Source> DownloadLatestAsync(Action<string> progress)
        {
            string temp = NewTempDir();
            try
            {
                using (var web = NewClient())
                {
                    progress?.Invoke("Asking GitHub for the latest ViceHook...");
                    web.Headers[HttpRequestHeader.Accept] = "application/vnd.github+json";
                    string json = await web.DownloadStringTaskAsync(LatestApi);

                    string tag = Regex.Match(json, "\"tag_name\"\\s*:\\s*\"([^\"]+)\"").Groups[1].Value;
                    string version = tag.TrimStart('v', 'V');
                    var urls = Regex.Matches(json, "\"browser_download_url\"\\s*:\\s*\"([^\"]+)\"").Cast<Match>()
                        .Select(m => m.Groups[1].Value)
                        .Where(u => u.StartsWith(DownloadPrefix, StringComparison.OrdinalIgnoreCase))
                        .ToList();
                    string zipUrl = urls.FirstOrDefault(u => Regex.IsMatch(u, @"/ViceHook-[^/]*-windows-x64\.zip$", RegexOptions.IgnoreCase));
                    if (zipUrl == null)
                        throw new InvalidDataException($"ViceHook {tag} has no Windows download on GitHub.");
                    string shaUrl = urls.FirstOrDefault(u => string.Equals(u, zipUrl + ".sha256", StringComparison.OrdinalIgnoreCase));
                    // No published checksum, no download: setup never installs a ViceHook it couldn't check.
                    if (shaUrl == null)
                        throw new InvalidDataException(
                            $"ViceHook {tag} on GitHub has no published checksum, so setup can't check the download and " +
                            "won't install it.");

                    string zip = Path.Combine(temp, Path.GetFileName(new Uri(zipUrl).LocalPath));
                    web.Headers.Remove(HttpRequestHeader.Accept);
                    int lastPercent = -1;
                    web.DownloadProgressChanged += (s, e) =>
                    {
                        if (e.ProgressPercentage == lastPercent) return;
                        lastPercent = e.ProgressPercentage;
                        progress?.Invoke($"Downloading ViceHook {version}... {e.ProgressPercentage}%");
                    };
                    await web.DownloadFileTaskAsync(zipUrl, zip);

                    progress?.Invoke($"Checking ViceHook {version}...");
                    string expected = (await web.DownloadStringTaskAsync(shaUrl)).Trim().Split(' ', '\t', '*')[0].ToLowerInvariant();
                    string actual = Sha256(zip);
                    if (expected.Length != 64 || actual != expected)
                        throw new InvalidDataException("The ViceHook download doesn't match its published checksum. Try again later.");

                    var src = Unzip(zip, temp);
                    src.Version = version;
                    src.Origin = $"ViceHook {version} from GitHub";
                    return src;
                }
            }
            catch
            {
                try { Directory.Delete(temp, true); } catch { }
                throw;
            }
        }

        /// <summary>
        /// A ViceHook the user picked: ViceHook.dll itself (ViceMenu.asi beside it comes too), or a release .zip.
        /// </summary>
        public static Source FromFile(string path)
        {
            if (string.Equals(Path.GetExtension(path), ".zip", StringComparison.OrdinalIgnoreCase))
            {
                string temp = NewTempDir();
                try
                {
                    var src = Unzip(path, temp);
                    var m = Regex.Match(Path.GetFileName(path), @"ViceHook-(\d+(?:\.\d+)+)", RegexOptions.IgnoreCase);
                    src.Version = m.Success ? m.Groups[1].Value : "";
                    src.Origin = Path.GetFileName(path);
                    return src;
                }
                catch
                {
                    try { Directory.Delete(temp, true); } catch { }
                    throw;
                }
            }
            if (!string.Equals(Path.GetFileName(path), DllName, StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("Pick ViceHook.dll, or the ViceHook release .zip.");
            CheckDll(path);
            return new Source { Dir = Path.GetDirectoryName(path), Version = "", Origin = path };
        }

        /// <summary>Unpacks the ViceHook files from a release zip (they are in bin\) into TEMP.</summary>
        static Source Unzip(string zip, string temp)
        {
            string outDir = Path.Combine(temp, "bin");
            Directory.CreateDirectory(outDir);
            using (var archive = ZipFile.OpenRead(zip))
            {
                var dll = archive.Entries.Where(e => string.Equals(e.Name, DllName, StringComparison.OrdinalIgnoreCase))
                                         .OrderBy(e => e.FullName.Length).FirstOrDefault();
                if (dll == null) throw new InvalidDataException("There's no ViceHook.dll in " + Path.GetFileName(zip) + ".");
                string folder = dll.FullName.Substring(0, dll.FullName.Length - dll.Name.Length);
                foreach (var name in Files)
                {
                    var entry = archive.Entries.FirstOrDefault(e =>
                        string.Equals(e.FullName, folder + name, StringComparison.OrdinalIgnoreCase));
                    entry?.ExtractToFile(Path.Combine(outDir, name), true);
                }
            }
            CheckDll(Path.Combine(outDir, DllName));
            return new Source { Dir = outDir, TempDir = temp };
        }

        /// <summary>Throws unless FILE is a 64-bit Windows DLL.</summary>
        static void CheckDll(string file)
        {
            using (var f = new FileStream(file, FileMode.Open, FileAccess.Read, FileShare.ReadWrite))
            using (var r = new BinaryReader(f))
            {
                bool ok = f.Length > 0x40 && r.ReadUInt16() == 0x5A4D;
                if (ok)
                {
                    f.Position = 0x3C;
                    uint pe = r.ReadUInt32();
                    ok = pe < f.Length - 6;
                    if (ok)
                    {
                        f.Position = pe;
                        ok = r.ReadUInt32() == 0x00004550 && r.ReadUInt16() == 0x8664; // PE\0\0, x64
                    }
                }
                if (!ok) throw new InvalidDataException(Path.GetFileName(file) + " isn't a 64-bit Windows DLL.");
            }
        }

        /// <summary>The names a 64-bit DLL exports, read from its export table without loading it. Empty when unreadable.</summary>
        public static HashSet<string> ExportNames(string file)
        {
            var names = new HashSet<string>(StringComparer.Ordinal);
            try
            {
                using (var f = new FileStream(file, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
                using (var r = new BinaryReader(f))
                {
                    if (r.ReadUInt16() != 0x5A4D) return names;
                    f.Position = 0x3C;
                    long pe = r.ReadUInt32();
                    f.Position = pe;
                    if (r.ReadUInt32() != 0x00004550) return names;
                    f.Position = pe + 6;
                    int sections = r.ReadUInt16();
                    f.Position = pe + 20;
                    int optSize = r.ReadUInt16();
                    long opt = pe + 24;
                    f.Position = opt;
                    if (r.ReadUInt16() != 0x20B) return names; // PE32+
                    f.Position = opt + 112;                     // data directory 0: exports
                    uint exportRva = r.ReadUInt32();
                    if (exportRva == 0) return names;

                    var table = new List<(uint va, uint size, uint raw)>();
                    f.Position = opt + optSize;
                    for (int i = 0; i < sections; i++)
                    {
                        long s = f.Position;
                        f.Position = s + 8;
                        uint vsize = r.ReadUInt32(), va = r.ReadUInt32(), rawSize = r.ReadUInt32(), raw = r.ReadUInt32();
                        table.Add((va, Math.Max(vsize, rawSize), raw));
                        f.Position = s + 40;
                    }
                    long Offset(uint rva)
                    {
                        foreach (var t in table)
                            if (rva >= t.va && rva < t.va + t.size) return rva - t.va + t.raw;
                        throw new InvalidDataException();
                    }

                    f.Position = Offset(exportRva) + 24;
                    uint count = r.ReadUInt32();
                    f.Position = Offset(exportRva) + 32;
                    uint namesRva = r.ReadUInt32();
                    if (count > 100000) return names;
                    long namesAt = Offset(namesRva);
                    for (uint i = 0; i < count; i++)
                    {
                        f.Position = namesAt + i * 4;
                        f.Position = Offset(r.ReadUInt32());
                        var sb = new System.Text.StringBuilder();
                        for (int c; (c = f.ReadByte()) > 0 && sb.Length < 256;) sb.Append((char)c);
                        names.Add(sb.ToString());
                    }
                }
            }
            catch { names.Clear(); }
            return names;
        }

        static string Sha256(string file)
        {
            using (var sha = SHA256.Create())
            using (var f = File.OpenRead(file))
                return BitConverter.ToString(sha.ComputeHash(f)).Replace("-", "").ToLowerInvariant();
        }

        /// <summary>Copies the ViceHook files from SRC into MODSDIR. Returns one log line per file.</summary>
        public static List<string> InstallInto(Source src, string modsDir)
        {
            Directory.CreateDirectory(modsDir);
            var lines = new List<string>();
            foreach (var name in Files)
            {
                string from = Path.Combine(src.Dir, name), to = Path.Combine(modsDir, name);
                if (!File.Exists(from)) continue;
                string state = !File.Exists(to) ? "added" : Sha256(to) == Sha256(from) ? "already this version" : "replaced";
                if (state != "already this version")
                {
                    File.Copy(from, to, true);
                    // Newer than any ViceHook.log the old copy wrote, so that log isn't taken for this one's version.
                    File.SetLastWriteTimeUtc(to, DateTime.UtcNow);
                }
                lines.Add($"{name,-16} {state}");
            }
            return lines;
        }
    }
}

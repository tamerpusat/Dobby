using System;
using System.Diagnostics;
using System.IO;
using System.Net;
using System.Reflection;
using System.Security.Cryptography;
using System.Threading;
using System.Windows.Forms;

namespace Dobby
{
    /// <summary>Looks at the number of the newest release on GitHub and, when asked, puts it in the place of this one.</summary>
    public sealed class Updater
    {
        readonly SynchronizationContext ui; readonly string source = Environment.GetEnvironmentVariable("DOBBY_KAYNAK") ?? "https://github.com/tamerpusat/Dobby/releases/latest/download";
        public Version Newest { get; private set; } public bool Busy { get; private set; } public event Action Checked;
        public static Version Mine { get { Version v = Assembly.GetExecutingAssembly().GetName().Version; return new Version(v.Major, v.Minor, Math.Max(0, v.Build)); } }
        public bool Available { get { return Newest != null && Newest > Mine; } }
        public Updater() { ui = SynchronizationContext.Current ?? new WindowsFormsSynchronizationContext(); ServicePointManager.SecurityProtocol |= (SecurityProtocolType)3072; Clean(); }   // 3072: TLS 1.2
        static string Me { get { return Application.ExecutablePath; } }
        static void Clean() { try { File.Delete(Me + ".eski"); } catch (IOException) { } catch (UnauthorizedAccessException) { } }

        public void Check(Action<bool> done = null)
        {
            ThreadPool.QueueUserWorkItem(x =>
            {
                Version v = null; try { using (var web = new WebClient()) { Version p; string s = web.DownloadString(source + "/surum.txt").Trim(); if (s.Length < 20 && Version.TryParse(s, out p)) v = new Version(p.Major, p.Minor, Math.Max(0, p.Build)); } } catch (WebException) { }
                ui.Post(y => { if (v != null) { Newest = v; if (Checked != null) Checked(); } if (done != null) done(v != null); }, null);
            });
        }
        /// <summary>A program that runs can be renamed, but not overwritten: so the old one steps aside.</summary>
        public void Install(Action started)
        {
            if (Busy) return; Busy = true;
            ThreadPool.QueueUserWorkItem(x =>
            {
                bool good = false; string fresh = Me + ".yeni", old = Me + ".eski";
                try
                {
                    string want; using (var web = new WebClient()) { web.DownloadFile(source + "/Dobby.exe", fresh); want = web.DownloadString(source + "/Dobby.exe.sha256").Trim().Split(' ')[0]; }
                    string have; using (var h = SHA256.Create()) using (var f = File.OpenRead(fresh)) have = BitConverter.ToString(h.ComputeHash(f)).Replace("-", "");
                    if (string.Equals(want, have, StringComparison.OrdinalIgnoreCase)) { File.Delete(old); File.Move(Me, old); try { File.Move(fresh, Me); good = true; } catch (IOException) { File.Move(old, Me); } }
                }
                catch (WebException) { } catch (IOException) { } catch (UnauthorizedAccessException) { }
                ui.Post(y =>
                {
                    Busy = false; if (!good) { try { File.Delete(fresh); } catch (IOException) { } MessageBox.Show(Words.Say("Dobby eski hâliyle duruyor. İnternet bağlantını kontrol edip tekrar dener misin?"), Words.Say("Güncellenemedi")); return; }
                    var start = new ProcessStartInfo(Me, "--guncellendi") { UseShellExecute = false }; start.EnvironmentVariables.Remove("DOBBY_DENEME"); Process.Start(start); started();
                }, null);
            });
        }
    }
}

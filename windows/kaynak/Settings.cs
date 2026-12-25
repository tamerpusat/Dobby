using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using Microsoft.Win32;

namespace Dobby
{
    /// <summary>What the person chose. A small text file in the user's own folder; nothing leaves the computer.</summary>
    public sealed class Settings
    {
        const string RunKey = @"Software\Microsoft\Windows\CurrentVersion\Run"; readonly string path;
        public string Style = "gercekci", Clothes = "kazak", Size = "kucuk"; public string Own = ""; /* Own: a cat that the person made; empty: Dobby */ public bool House = true; public bool Breaks = true; /* Breaks: he asks for a break after working long */ public double HouseAt = .80; public bool Sound = true, Quiet; public string SpecialDay = "";   // "dd.mm"
        public Settings(string folder = null) { path = Path.Combine(folder ?? Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "Dobby"), "ayarlar.txt"); New = !File.Exists(path); Load(); }
        public readonly bool New;   // the first time on this computer
        public double Factor { get { return Size == "kucuk" ? .42 : Size == "buyuk" ? .86 : .60; } }
        bool second;   // written by 2.0 or later; the medium size left over from 1.0 becomes small
        void Load()
        {
            try
            {
                foreach (string line in File.ReadAllLines(path)) { string[] p = line.Split(new[] { '=' }, 2); if (p.Length < 2) continue; double v; if (p[0] == "stil" && (p[1] == "piksel" || p[1] == "pixelart" || p[1] == "gercekci" || p[1] == "detayli")) Style = p[1]; else if (p[0] == "kiyafet" && Array.IndexOf(new[] { "kazak", "cizgili", "haki", "orgu", "sade" }, p[1]) >= 0) Clothes = p[1]; else if (p[0] == "kedi") Own = p[1]; else if (p[0] == "surum") second = true; else if (p[0] == "boyut" && (p[1] == "kucuk" || p[1] == "orta" && second || p[1] == "buyuk")) Size = p[1]; else if (p[0] == "ev") House = p[1] != "0"; else if (p[0] == "ses") Sound = p[1] != "0"; else if (p[0] == "sessiz") Quiet = p[1] == "1"; else if (p[0] == "mola") Breaks = p[1] == "1"; else if (p[0] == "ozelgun") SpecialDay = p[1]; else if (p[0] == "evyeri" && double.TryParse(p[1], NumberStyles.Float, CultureInfo.InvariantCulture, out v)) HouseAt = Math.Max(0, Math.Min(1, v)); }
            }
            catch (IOException) { } catch (UnauthorizedAccessException) { }
        }
        public void Save()
        {
            try { Directory.CreateDirectory(Path.GetDirectoryName(path)); File.WriteAllLines(path, new List<string> { "surum=2", "stil=" + Style, "kiyafet=" + Clothes, "kedi=" + Own, "boyut=" + Size, "ev=" + (House ? "1" : "0"), "ses=" + (Sound ? "1" : "0"), "sessiz=" + (Quiet ? "1" : "0"), "mola=" + (Breaks ? "1" : "0"), "ozelgun=" + SpecialDay, "evyeri=" + HouseAt.ToString("0.####", CultureInfo.InvariantCulture) }.ToArray()); }
            catch (IOException) { } catch (UnauthorizedAccessException) { }
        }
        /// <summary>Starts Dobby with Windows, for this user only. The menu turns it on and off.</summary>
        public bool WithWindows
        {
            get { try { using (RegistryKey k = Registry.CurrentUser.OpenSubKey(RunKey)) return k != null && k.GetValue("Dobby") != null; } catch (Exception) { return false; } }
            set { using (RegistryKey k = Registry.CurrentUser.CreateSubKey(RunKey)) if (value) k.SetValue("Dobby", "\"" + System.Windows.Forms.Application.ExecutablePath + "\""); else k.DeleteValue("Dobby", false); }
        }
    }
}

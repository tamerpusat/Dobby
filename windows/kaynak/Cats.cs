using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;

namespace Dobby
{
    /// <summary>A cat that the person made: its name, the line for the drawing program, and its clothes.</summary>
    public sealed class Cat
    {
        public string Id, Name, Look; public int Clothes;
        public string Folder { get { return Path.Combine(Cats.Root, Id); } }
        public void Write(string folder) { File.WriteAllLines(Path.Combine(folder, "kedi.txt"), new[] { "ad=" + Name, "ozellik=" + Look, "kiyafet=" + Clothes }); }
        public static Cat Read(string id)
        {
            try
            {
                var c = new Cat { Id = id }; foreach (string l in File.ReadAllLines(Path.Combine(Cats.Root, id, "kedi.txt"))) { string[] p = l.Split(new[] { '=' }, 2); if (p.Length < 2) continue; if (p[0] == "ad") c.Name = p[1]; else if (p[0] == "ozellik") c.Look = p[1]; else if (p[0] == "kiyafet") int.TryParse(p[1], out c.Clothes); }
                return c.Name == null || c.Look == null ? null : c;
            }
            catch (IOException) { return null; } catch (UnauthorizedAccessException) { return null; }
        }
    }

    /// <summary>The folder with the person's own cats, and the program that draws them on this computer.</summary>
    public static class Cats
    {
        public const int AllFrames = 1182;
        public static string Root { get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Dobby", "Kediler"); } }
        public static List<Cat> All() { try { return Directory.Exists(Root) ? Directory.GetDirectories(Root).Where(d => File.Exists(Path.Combine(d, "kareler.txt"))).OrderBy(d => d, StringComparer.Ordinal).Select(d => Cat.Read(Path.GetFileName(d))).Where(c => c != null).ToList() : new List<Cat>(); } catch (IOException) { return new List<Cat>(); } }
        public static void Delete(string id) { if (string.IsNullOrEmpty(id) || id.IndexOfAny(new[] { '/', '\\', '.' }) >= 0) return; Remove(Path.Combine(Root, id)); }
        public static void Remove(string folder) { try { if (Directory.Exists(folder)) Directory.Delete(folder, true); } catch (IOException) { } catch (UnauthorizedAccessException) { } }
        static string painter;
        public static string Painter
        {
            get
            {
                if (painter != null) return painter; string f = Path.Combine(Path.GetDirectoryName(Root), "kediyap.exe"); Directory.CreateDirectory(Path.GetDirectoryName(f));
                using (Stream s = Assembly.GetExecutingAssembly().GetManifestResourceStream("kediyap.exe")) { if (!File.Exists(f) || new FileInfo(f).Length != s.Length) using (var o = File.Create(f)) s.CopyTo(o); } return painter = f;
            }
        }
        public static Process Paint(params string[] args) { var p = new Process { StartInfo = new ProcessStartInfo(Painter, string.Join(" ", args.Select(a => "\"" + a + "\"").ToArray())) { UseShellExecute = false, CreateNoWindow = true } }; p.Start(); try { p.PriorityClass = ProcessPriorityClass.BelowNormal; } catch (InvalidOperationException) { } catch (System.ComponentModel.Win32Exception) { } return p; }

        /// <summary>A photo, turned the right way and at most 900 pixels.</summary>
        public static Bitmap Load(string file)
        {
            try
            {
                using (var i = Image.FromFile(file))
                {
                    if (Array.IndexOf(i.PropertyIdList, 0x112) >= 0) { int o = i.GetPropertyItem(0x112).Value[0]; if (o == 3) i.RotateFlip(RotateFlipType.Rotate180FlipNone); else if (o == 6) i.RotateFlip(RotateFlipType.Rotate90FlipNone); else if (o == 8) i.RotateFlip(RotateFlipType.Rotate270FlipNone); }
                    double k = Math.Min(1, 900.0 / Math.Max(i.Width, i.Height)); var b = new Bitmap(Math.Max(1, (int)(i.Width * k)), Math.Max(1, (int)(i.Height * k)), PixelFormat.Format32bppArgb); using (Graphics g = Graphics.FromImage(b)) { g.InterpolationMode = InterpolationMode.HighQualityBicubic; g.DrawImage(i, 0, 0, b.Width, b.Height); } return b;
                }
            }
            catch (OutOfMemoryException) { return null; } catch (IOException) { return null; } catch (ArgumentException) { return null; } catch (ExternalException) { return null; }   // no picture
        }

        /// <summary>A rough guess of colours and pattern, from the middle of the photos. The person corrects the rest. The same as ortak/tahmin.c.</summary>
        public static string Guess(IList<Bitmap> photos)
        {
            var x = new List<float[]>(); var dice = new Random(7);
            foreach (Bitmap b in photos) for (int i = 0; i < 24000 / photos.Count; i++) { double u = dice.NextDouble() * 2 - 1, v = dice.NextDouble() * 2 - 1; if (u * u + v * v > 1) continue; Color c = b.GetPixel((int)(b.Width / 2 + u * b.Width * .22), (int)(b.Height / 2 + v * b.Height * .22)); if (c.A < 200) continue; x.Add(new float[] { c.R, c.G, c.B }); }
            if (x.Count < 200) return null; const int K = 4; var m = new float[K][]; var n = new int[K]; Func<float[], float[], float> far = (a, b) => (a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]);
            for (int k = 0; k < K; k++) { float best = -1; for (int t = 0; t < x.Count; t += 7) { float d = k > 0 ? 1e9f : Math.Abs(x[t][0] + x[t][1] + x[t][2] - 380); for (int j = 0; j < k; j++) d = Math.Min(d, far(x[t], m[j])); if (d > best) { best = d; m[k] = (float[])x[t].Clone(); } } }
            for (int round = 0; round < 20; round++) { var s = new double[K, 4]; foreach (var p in x) { int e = 0; for (int k = 1; k < K; k++) if (far(p, m[k]) < far(p, m[e])) e = k; for (int c = 0; c < 3; c++) s[e, c] += p[c]; s[e, 3]++; } for (int k = 0; k < K; k++) { n[k] = (int)s[k, 3]; if (n[k] > 0) for (int c = 0; c < 3; c++) m[k][c] = (float)(s[k, c] / s[k, 3]); } }
            Func<int, float> light = k => .3f * m[k][0] + .59f * m[k][1] + .11f * m[k][2], strong = k => m[k].Max() - m[k].Min(); int[] by = Enumerable.Range(0, K).OrderByDescending(k => n[k]).ToArray(); int white = -1, black = -1, orange = -1;
            for (int k = 0; k < K; k++) if (n[k] > x.Count * .10) { if (light(k) > 175 && strong(k) < 60) white = k; if (light(k) < 75) black = k; if (m[k][0] > m[k][2] + 60 && light(k) > 80 && light(k) < 185) orange = k; }
            int pattern = 1, a1 = by[0], a2 = by[1], a3 = by[2]; for (int k = 0; k < K; k++) if (k != a1 && n[k] > x.Count * .05 && light(k) < light(a2) && light(k) < light(a1) - 22) a2 = k; if (white >= 0 && black >= 0 && orange >= 0) { pattern = 4; a1 = white; a2 = black; a3 = orange; } else if (white >= 0 && black >= 0) { pattern = 3; a1 = black; a2 = white; } else if (light(a1) > 150 && black >= 0 && n[black] < x.Count * .35) { pattern = 5; a2 = black; } else if (Math.Abs(light(a1) - light(a2)) > 22) { pattern = 2; if (light(a2) > light(a1)) { int t = a1; a1 = a2; a2 = t; } }
            Func<int, string> hex = k => ((int)m[k][0]).ToString("x2") + ((int)m[k][1]).ToString("x2") + ((int)m[k][2]).ToString("x2"); return "tuy=1 desen=" + pattern + " kulak=0.74 k1=" + hex(a1) + " k2=" + hex(a2) + " k3=" + hex(a3) + " goz=9aa84a burun=b9736a";
        }
    }
}

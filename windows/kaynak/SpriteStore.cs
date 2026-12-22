using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Threading;

namespace Dobby
{
    /// <summary>One movement, scaled for the screen: premultiplied pixels, ready to be shown.</summary>
    public sealed class Clip { public int[][] Pixels; public int Width, Height, PivotX, PivotY; public long LastUse; }
    sealed class ClipMeta { public string File; public bool Outside; public int Frames, Columns, W, H, PivotX, PivotY; public double Fps; public bool Loop; }

    /// <summary>Loads the sprite sheets in the background and keeps only the ones in use in memory.</summary>
    public sealed class SpriteStore : IClipInfo
    {
        const int Keep = 9;
        public static readonly HashSet<string> HouseClips = new HashSet<string> { "house", "hin", "hpeek", "hchin", "harm", "hside", "hcene", "hyan", "hdon" };
        readonly Dictionary<string, ClipMeta> meta = new Dictionary<string, ClipMeta>(); readonly Dictionary<string, Clip> loaded = new Dictionary<string, Clip>();
        readonly List<string> wanted = new List<string>(); readonly AutoResetEvent work = new AutoResetEvent(false); readonly object gate = new object(); long clock; bool closing;
        public string Style { get; private set; } public double Scale { get; private set; }

        public SpriteStore(string style, double scale)
        {
            Style = style; Scale = scale;
            using (var r = new StreamReader(Open("kareler.txt"))) Read(r, null); ReadCats();
            new Thread(Work) { IsBackground = true, Priority = ThreadPriority.BelowNormal, Name = "sprites" }.Start();
            foreach (string c in new[] { "stand", "walk", "sit", "sitdown", "turn", "held" }) { Ready(c, 1); Ready(c, -1); }
        }
        /// <summary>One line for each clip. cat: the folder of a cat that the person made, or null for Dobby, who lies in this program.</summary>
        void Read(TextReader r, Cat cat)
        {
            for (string line; (line = r.ReadLine()) != null;)
                {   // style clip direction frames fps loop columns width height pivotX pivotY
                    string[] p = line.Split(' '); if (p.Length < 11) continue; Func<int, int> n = i => int.Parse(p[i], CultureInfo.InvariantCulture);
                    string style = cat == null ? p[0] : p[0] + "/" + cat.Id; lock (gate) meta[style + "/" + p[1] + "_" + p[2]] = new ClipMeta { Outside = cat != null, File = cat == null ? p[0].Replace('/', '.') + "." + p[1] + "_" + p[2] + ".png" : Path.Combine(cat.Folder, p[0], p[1] + "_" + p[2] + ".png"), Frames = n(3), Fps = double.Parse(p[4], CultureInfo.InvariantCulture), Loop = p[5] == "1", Columns = n(6), W = n(7), H = n(8), PivotX = n(9), PivotY = n(10) };
                }
        }
        public void ReadCats() { foreach (Cat c in Cats.All()) try { using (var r = new StreamReader(Path.Combine(c.Folder, "kareler.txt"))) Read(r, c); } catch (IOException) { } }
        static Stream Open(string name) { return Assembly.GetExecutingAssembly().GetManifestResourceStream("kareler." + name); }
        string Key(string clip, int direction) { string k = Style + "/" + clip + "_"; return direction < 0 && meta.ContainsKey(k + "l") ? k + "l" : k + "r"; }
        ClipMeta Meta(string clip) { return meta[Style + "/" + clip + "_r"]; }
        public bool Has(string style) { return meta.ContainsKey(style + "/stand_r"); } public bool Crisp { get { return Dot(Style) > 0; } }
        /// <summary>How many units one pixel of the picture covers; 0 for the realistic look, which has no visible pixels.</summary>
        public static double Dot(string style) { return style.StartsWith("pixelart") ? 240 / 72.0 : style.StartsWith("piksel") ? 4 : 0; }
        public int Frames(string clip) { return Meta(clip).Frames; }
        public double Fps(string clip) { return Meta(clip).Fps; }
        public bool Ready(string clip, int direction) { return Get(clip, direction) != null; }
        public Clip Get(string clip, int direction)
        {
            string k; lock (gate) k = Key(clip, direction);
            lock (gate) { Clip c; if (loaded.TryGetValue(k, out c)) { c.LastUse = ++clock; return c; } if (!wanted.Contains(k)) wanted.Add(k); }
            work.Set(); return null;
        }
        public void Change(string style, double scale) { lock (gate) { Style = style; Scale = scale; loaded.Clear(); wanted.Clear(); } }
        public void Close() { closing = true; work.Set(); }

        void Work()
        {
            while (!closing)
            {
                string k = null; double s = 0; lock (gate) if (wanted.Count > 0) { k = wanted[0]; s = Scale; }
                if (k == null) { work.WaitOne(); continue; }
                Clip c = Load(meta[k], s, Dot(k));
                lock (gate)
                {
                    wanted.Remove(k); if (s != Scale || !k.StartsWith(Style + "/")) continue; c.LastUse = ++clock; loaded[k] = c;
                    while (loaded.Count > Keep + 6) { string old = null; foreach (var e in loaded) if (old == null || e.Value.LastUse < loaded[old].LastUse) old = e.Key; loaded.Remove(old); }
                }
            }
        }
        static Clip Load(ClipMeta m, double scale, double dot)
        {
            bool crisp = dot > 0; if (crisp) scale = Math.Max(1, Math.Round(scale * dot));   // whole steps, so that each pixel stays a square
            int w = Math.Max(1, (int)Math.Ceiling(m.W * scale)), h = Math.Max(1, (int)Math.Ceiling(m.H * scale)); var clip = new Clip { Width = w, Height = h, PivotX = (int)Math.Round(m.PivotX * scale), PivotY = (int)Math.Round(m.PivotY * scale), Pixels = new int[m.Frames][] };
            using (Stream st = m.Outside ? File.OpenRead(m.File) : Open(m.File)) using (var sheet = new Bitmap(st)) using (var frame = new Bitmap(w, h, PixelFormat.Format32bppPArgb)) using (Graphics g = Graphics.FromImage(frame)) using (var wrap = new ImageAttributes())
            {
                wrap.SetWrapMode(WrapMode.TileFlipXY); g.CompositingMode = CompositingMode.SourceCopy; g.PixelOffsetMode = PixelOffsetMode.HighQuality; g.InterpolationMode = crisp ? InterpolationMode.NearestNeighbor : InterpolationMode.HighQualityBicubic;
                for (int i = 0; i < m.Frames; i++)
                {
                    g.DrawImage(sheet, new Rectangle(0, 0, w, h), i % m.Columns * m.W, i / m.Columns * m.H, m.W, m.H, GraphicsUnit.Pixel, wrap); g.Flush();
                    BitmapData d = frame.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.ReadOnly, PixelFormat.Format32bppPArgb); var px = new int[w * h]; for (int y = 0; y < h; y++) Marshal.Copy(new IntPtr(d.Scan0.ToInt64() + (long)y * d.Stride), px, y * w, w); frame.UnlockBits(d); clip.Pixels[i] = px;
                }
            }
            return clip;
        }
    }
}

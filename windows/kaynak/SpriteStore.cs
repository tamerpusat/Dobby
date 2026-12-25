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
        public static readonly HashSet<string> PerchClips = new HashSet<string> { "wup", "wsit", "wlook", "wback", "wkus", "kup", "kuyku", "kbak" };   // at the window and in the bed on the radiator: these follow each other directly
        static readonly HashSet<string> OnPerch = new HashSet<string> { "wsit", "wlook", "wback", "wkus", "kuyku", "kbak" };   // these hold only what differs from the empty perch, "window"
        readonly Dictionary<string, ClipMeta> meta = new Dictionary<string, ClipMeta>(); readonly Dictionary<string, Clip> loaded = new Dictionary<string, Clip>();
        readonly List<string> wanted = new List<string>(); readonly AutoResetEvent work = new AutoResetEvent(false); readonly object gate = new object(); long clock; bool closing;
        public string Style { get; private set; } public double Scale { get; private set; }

        public SpriteStore()
        {
            using (var r = new StreamReader(Open("kareler.txt"))) Read(r, null); ReadCats();
            new Thread(Work) { IsBackground = true, Priority = ThreadPriority.BelowNormal, Name = "sprites" }.Start();
        }
        /// <summary>One line for each clip. cat: the folder of a cat that the person made, or null for Dobby, who lies in this program.</summary>
        void Read(TextReader r, Cat cat, bool onlyDetail = false)
        {
            for (string line; (line = r.ReadLine()) != null;)
                {   // style clip direction frames fps loop columns width height pivotX pivotY
                    string[] p = line.Split(' '); if (p.Length < 11) continue; Func<int, int> n = i => int.Parse(p[i], CultureInfo.InvariantCulture);
                    bool detail = cat == null && p[0].StartsWith("detayli/"); if (onlyDetail && !detail) continue;
                    string style = cat == null ? p[0] : p[0] + "/" + cat.Id, file = cat == null ? p[0].Replace('/', '.') + "." + p[1] + "_" + p[2] + ".png" : Path.Combine(cat.Folder, p[0], p[1] + "_" + p[2] + ".png"); bool outside = cat != null;
                    if (detail && Assembly.GetExecutingAssembly().GetManifestResourceInfo("kareler." + file) == null)   // the extra realistic frames come apart, once
                    { if (!Directory.Exists(DetailFolder)) continue; file = Path.Combine(DetailFolder, p[0].Substring(8), p[1] + "_" + p[2] + ".png"); outside = true; }
                    lock (gate) meta[style + "/" + p[1] + "_" + p[2]] = new ClipMeta { Outside = outside, File = file, Frames = n(3), Fps = double.Parse(p[4], CultureInfo.InvariantCulture), Loop = p[5] == "1", Columns = n(6), W = n(7), H = n(8), PivotX = n(9), PivotY = n(10) };
                }
        }
        /// <summary>Which frames of the extra realistic look this program needs, and how large the download is: from kareler.detayli.ozet.</summary>
        public static string DetailSum { get { string[] p = DetailInfo(); return p.Length > 0 ? p[0] : ""; } }
        static string[] DetailInfo() { using (var s = Open("detayli.ozet")) { if (s == null) return new string[0]; using (var r = new StreamReader(s)) return r.ReadToEnd().Split(new[] { ' ', '\r', '\n' }, StringSplitOptions.RemoveEmptyEntries); } }
        public static string DetailFolder { get { return Path.Combine(Path.GetDirectoryName(Cats.Root), "detayli", DetailSum); } }
        public bool DetailThere { get { return Drawn("detayli/kazak"); } }
        /// <summary>After the download: only those lines are added, the others stay.</summary>
        public void ReadDetail() { using (var r = new StreamReader(Open("kareler.txt"))) Read(r, null, true); }
        public void ReadCats() { foreach (Cat c in Cats.All()) try { using (var r = new StreamReader(Path.Combine(c.Folder, "kareler.txt"))) Read(r, c); } catch (IOException) { } }
        static Stream Open(string name) { return Assembly.GetExecutingAssembly().GetManifestResourceStream("kareler." + name); }
        string Key(string clip, int direction) { string k = Style + "/" + clip + "_"; return direction < 0 && meta.ContainsKey(k + "l") ? k + "l" : k + "r"; }
        ClipMeta Meta(string clip) { ClipMeta m; lock (gate) meta.TryGetValue(Style + "/" + clip + "_r", out m); return m; }
        /// <summary>Is this look drawn at all? "detayli/kazak", "gercekci/" and a cat of the person</summary>
        public bool Drawn(string look) { lock (gate) return meta.ContainsKey(look + "/stand_r"); }
        /// <summary>Is this movement drawn in the current look? A cat that the person made does not sit at the window, for example.</summary>
        public bool Has(string clip) { return Meta(clip) != null; } public bool Crisp { get { return Dot(Style) > 0; } }
        /// <summary>How many units one pixel of the picture covers; 0 for the realistic look, which has no visible pixels.</summary>
        public static double Dot(string style) { return style.StartsWith("pixelart") ? 240 / 72.0 : style.StartsWith("piksel") ? 4 : 0; }
        public int Frames(string clip) { ClipMeta m = Meta(clip); return m == null ? 1 : m.Frames; }   // the brain asks from C: never an exception
        public double Fps(string clip) { ClipMeta m = Meta(clip); return m == null ? 1 : m.Fps; }
        public bool Ready(string clip, int direction) { return Get(clip, direction) != null; }
        public Clip Get(string clip, int direction)
        {
            lock (gate)
            {
                string k = Key(clip, direction); if (!meta.ContainsKey(k)) return null;
                Clip c; if (loaded.TryGetValue(k, out c)) { c.LastUse = ++clock; return c; } if (!wanted.Contains(k)) wanted.Add(k);
            }
            work.Set(); return null;
        }
        /// <summary>Another look or size: forget what is loaded and fetch the everyday movements.</summary>
        public void Change(string style, double scale)
        {
            lock (gate) { Style = style; Scale = scale; loaded.Clear(); wanted.Clear(); }
            foreach (string c in new[] { "stand", "walk", "sit", "sitdown", "turn", "held" }) { Ready(c, 1); Ready(c, -1); }
        }
        public void Close() { closing = true; work.Set(); }

        void Work()
        {
            while (!closing)
            {
                string k = null; double s = 0; lock (gate) if (wanted.Count > 0) { k = wanted[0]; s = Scale; }
                if (k == null) { work.WaitOne(); continue; }
                string folder = k.Substring(0, k.LastIndexOf('/') + 1), name = k.Substring(folder.Length); ClipMeta one, under = null; lock (gate) { one = meta[k]; if (OnPerch.Contains(name.Substring(0, name.LastIndexOf('_')))) meta.TryGetValue(folder + "window_r", out under); }
                Clip c = Load(one, under, s, Dot(k));
                lock (gate)
                {
                    wanted.Remove(k); if (s != Scale || !k.StartsWith(Style + "/")) continue; c.LastUse = ++clock; loaded[k] = c;
                    while (loaded.Count > Keep + 6) { string old = null; foreach (var e in loaded) if (old == null || e.Value.LastUse < loaded[old].LastUse) old = e.Key; loaded.Remove(old); }
                }
            }
        }
        static Stream Source(ClipMeta m) { return m.Outside ? File.OpenRead(m.File) : Open(m.File); }
        /// <summary>under: the empty perch, which lies behind each picture; both are put together before they are scaled, so that they cannot slip against each other.</summary>
        static Clip Load(ClipMeta m, ClipMeta under, double scale, double dot)
        {
            bool crisp = dot > 0; if (crisp) scale = Math.Max(1, Math.Round(scale * dot));   // whole steps, so that each pixel stays a square
            int left = m.PivotX, top = m.PivotY, right = m.W - m.PivotX, bottom = m.H - m.PivotY;   // how far the picture reaches from the pivot
            if (under != null) { left = Math.Max(left, under.PivotX); top = Math.Max(top, under.PivotY); right = Math.Max(right, under.W - under.PivotX); bottom = Math.Max(bottom, under.H - under.PivotY); }
            int cw = left + right, ch = top + bottom, w = Math.Max(1, (int)Math.Ceiling(cw * scale)), h = Math.Max(1, (int)Math.Ceiling(ch * scale)); var clip = new Clip { Width = w, Height = h, PivotX = (int)Math.Round(left * scale), PivotY = (int)Math.Round(top * scale), Pixels = new int[m.Frames][] };
            using (Stream st = Source(m)) using (var sheet = new Bitmap(st)) using (Stream bs = under == null ? null : Source(under)) using (Bitmap behind = under == null ? null : new Bitmap(bs))
            using (Bitmap both = under == null ? null : new Bitmap(cw, ch, PixelFormat.Format32bppPArgb)) using (var frame = new Bitmap(w, h, PixelFormat.Format32bppPArgb)) using (Graphics g = Graphics.FromImage(frame)) using (var wrap = new ImageAttributes())
            {
                wrap.SetWrapMode(WrapMode.TileFlipXY); g.CompositingMode = CompositingMode.SourceCopy; g.PixelOffsetMode = PixelOffsetMode.HighQuality; g.InterpolationMode = crisp ? InterpolationMode.NearestNeighbor : InterpolationMode.HighQualityBicubic;
                for (int i = 0; i < m.Frames; i++)
                {
                    Bitmap from = sheet; int x = i % m.Columns * m.W, y = i / m.Columns * m.H, sw = m.W, sh = m.H;
                    if (under != null)
                        using (Graphics b = Graphics.FromImage(both))
                        {
                            b.PixelOffsetMode = PixelOffsetMode.Half; b.InterpolationMode = InterpolationMode.NearestNeighbor; b.Clear(Color.Transparent);
                            b.DrawImage(behind, new Rectangle(left - under.PivotX, top - under.PivotY, under.W, under.H), 0, 0, under.W, under.H, GraphicsUnit.Pixel);
                            b.DrawImage(sheet, new Rectangle(left - m.PivotX, top - m.PivotY, m.W, m.H), x, y, m.W, m.H, GraphicsUnit.Pixel); from = both; x = y = 0; sw = cw; sh = ch;
                        }
                    g.DrawImage(from, new Rectangle(0, 0, w, h), x, y, sw, sh, GraphicsUnit.Pixel, wrap); g.Flush();
                    BitmapData d = frame.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.ReadOnly, PixelFormat.Format32bppPArgb); var px = new int[w * h]; for (int row = 0; row < h; row++) Marshal.Copy(new IntPtr(d.Scan0.ToInt64() + (long)row * d.Stride), px, row * w, w); frame.UnlockBits(d); clip.Pixels[i] = px;
                }
            }
            return clip;
        }
    }
}

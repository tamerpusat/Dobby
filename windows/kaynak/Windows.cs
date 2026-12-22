using System;
using System.Collections.Generic;
using System.Drawing;
using System.Windows.Forms;

namespace Dobby
{
    /// <summary>A layered window that can be clicked or carried. It tells what happened, and decides nothing.</summary>
    public abstract class Actor : LayeredWindow
    {
        Point down; bool pressed, carried;
        public event Action Clicked, Lifted, Dropped; public event Action<Point> Carried;
        protected override void OnMouseDown(MouseEventArgs e) { base.OnMouseDown(e); if (e.Button == MouseButtons.Left) { down = Cursor.Position; pressed = true; carried = false; Capture = true; } }
        protected override void OnMouseMove(MouseEventArgs e)
        {
            base.OnMouseMove(e); if (!pressed) return; Point p = Cursor.Position;
            if (!carried && Math.Abs(p.X - down.X) + Math.Abs(p.Y - down.Y) > 7) { carried = true; if (Lifted != null) Lifted(); }
            if (carried && Carried != null) Carried(p);
        }
        protected override void OnMouseUp(MouseEventArgs e) { base.OnMouseUp(e); if (e.Button == MouseButtons.Left) Release(!carried); }
        protected override void OnMouseCaptureChanged(EventArgs e) { base.OnMouseCaptureChanged(e); if (!Capture && pressed && carried) Release(false); }
        void Release(bool click) { if (!pressed) return; pressed = false; Capture = false; if (click) { if (Clicked != null) Clicked(); } else if (carried) { carried = false; if (Dropped != null) Dropped(); } }
        protected static Layer Place(Clip c, int frame, int pivotX, int pivotY, double alpha) { return new Layer { Pixels = c.Pixels[Math.Min(frame, c.Pixels.Length - 1)], X = pivotX - c.PivotX, Y = pivotY - c.PivotY, Width = c.Width, Height = c.Height, Alpha = alpha }; }
    }

    /// <summary>Shows one clip at a time, and lets the last picture fade into the next movement.</summary>
    public sealed class Stage : Actor
    {
        readonly SpriteStore store; readonly int width, height, pivotX, pivotY; const double Fade = .16;
        Clip clip, before; string name; int direction, frame, frameBefore; double fade; string shown = ""; public int Light; public string Sign; public static readonly double HeartX = -126, HeartY = -244;   // the light in the heart of the house: 1 green, up to date; 2 red, there is a newer one
        public Stage(SpriteStore s, string title, int canvasWidth, int canvasHeight, int pivotFromLeft, int pivotFromTop) { store = s; Text = title; width = canvasWidth; height = canvasHeight; pivotX = pivotFromLeft; pivotY = pivotFromTop; }
        public void Draw(string clipName, int clipFrame, int dir, double x, double y, double scale, double dt)
        {
            Clip c = store.Get(clipName, dir); if (c == null) { if (clip == null) return; } else if (c != clip) { bool cross = (name != null && name != clipName || direction != dir) && clipName != "leap" && clipName != "land"; before = cross && !store.Crisp ? clip : null; frameBefore = frame; fade = before != null ? 1 : 0; clip = c; name = clipName; direction = dir; }
            if (c != null) frame = clipFrame; if (fade > 0) { fade -= dt / Fade; if (fade <= 0) before = null; }
            int px = (int)Math.Round(pivotX * scale), py = (int)Math.Round(pivotY * scale), left = (int)Math.Round(x) - px, top = (int)Math.Round(y) - py; string key = name + direction + "/" + frame + "@" + left + "," + top + (before != null ? "~" + fade : "") + scale + "*" + Light; Seen = Math.Min(1, Seen + dt / .22); key += "%" + Seen; if (key == shown && Visible) return; shown = key;
            if (!Visible) Show(); int w = (int)Math.Ceiling(width * scale), h = (int)Math.Ceiling(height * scale);
            var layers = new List<Layer>(); if (before != null) layers.Add(Place(before, frameBefore, px, py, 1)); layers.Add(Place(clip, frame, px, py, before != null ? 1 - Math.Max(0, fade) : 1)); if (Sign != null) layers.Add(Board(Sign, scale, px + 144 * scale, py - 40 * scale)); if (Light > 0) { double dot = SpriteStore.Dot(store.Style) * scale, lx = px + HeartX * scale, ly = py + HeartY * scale, lr = Math.Max(2, 5.5 * scale); if (dot > 0) { lx = (Math.Floor(lx / dot) + .5) * dot; ly = (Math.Floor(ly / dot) + .5) * dot; lr = 1.5 * dot; } layers.Add(Lamp(lx, ly, lr, Light == 2 ? Color.FromArgb(255, 69, 58) : Color.FromArgb(76, 217, 100), store.Crisp)); } last = layers.ToArray(); at = new Rectangle(left, top, w, h); Present(left, top, w, h, last);
        }
        Layer board; double boardScale;
        /// <summary>The small sign on the wall of the house.</summary>
        Layer Board(string text, double s, double x, double y)
        {
            if (board.Pixels == null || boardScale != s)
            {
                boardScale = s; using (var font = new Font(SystemFonts.MessageBoxFont.FontFamily, (float)Math.Max(7, 13.5 * s), GraphicsUnit.Pixel)) using (var small = new Bitmap(1, 1)) using (Graphics m = Graphics.FromImage(small))
                {
                    SizeF t = m.MeasureString(text, font, 1000, StringFormat.GenericTypographic); int w = (int)Math.Ceiling(t.Width + 14 * s) + 2, h = (int)Math.Ceiling(t.Height + 3 * s) + 2; using (var b = new Bitmap(w, h, System.Drawing.Imaging.PixelFormat.Format32bppPArgb)) using (Graphics g = Graphics.FromImage(b)) using (var pen = new Pen(Color.FromArgb(128, 105, 84), (float)Math.Max(1, 1.4 * s))) using (var fill = new SolidBrush(Color.FromArgb(242, 235, 219))) using (var ink = new SolidBrush(Color.FromArgb(69, 51, 38)))
                    { g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.AntiAlias; g.FillRectangle(fill, 1, 1, w - 2, h - 2); g.DrawRectangle(pen, 1, 1, w - 3, h - 3); g.DrawString(text, font, ink, (w - t.Width) / 2, (h - t.Height) / 2, StringFormat.GenericTypographic); g.Flush(); var d = b.LockBits(new Rectangle(0, 0, w, h), System.Drawing.Imaging.ImageLockMode.ReadOnly, b.PixelFormat); var px = new int[w * h]; for (int j = 0; j < h; j++) System.Runtime.InteropServices.Marshal.Copy(new IntPtr(d.Scan0.ToInt64() + (long)j * d.Stride), px, j * w, w); b.UnlockBits(d); board = new Layer { Pixels = px, Width = w, Height = h, Alpha = 1 }; }
                }
            }
            board.X = (int)Math.Round(x - board.Width / 2.0); board.Y = (int)Math.Round(y - board.Height / 2.0); return board;
        }
        static Layer Lamp(double x, double y, double r, Color c, bool square)
        {
            int half = (int)Math.Ceiling(r * 1.8) + 1, size = 2 * half, left = (int)Math.Floor(x) - half, top = (int)Math.Floor(y) - half; var px = new int[size * size];
            for (int j = 0; j < size; j++) for (int i = 0; i < size; i++)
                { double dx = left + i + .5 - x, dy = top + j + .5 - y, d = square ? Math.Max(Math.Abs(dx), Math.Abs(dy)) : Math.Sqrt(dx * dx + dy * dy), a = Math.Max(Math.Max(0, Math.Min(1, r - d + .5)), square ? 0 : .35 * Math.Max(0, Math.Min(1, r * 1.8 - d + .5))); px[j * size + i] = (int)(255 * a) << 24 | (int)(c.R * a) << 16 | (int)(c.G * a) << 8 | (int)(c.B * a); }
            return new Layer { Pixels = px, X = left, Y = top, Width = size, Height = size, Alpha = 1 };
        }
        Layer[] last; Rectangle at;
        /// <summary>At the door of his house he does not disappear at once.</summary>
        public void Dissolve(double dt) { if (!Visible) return; Seen -= dt / .22; if (Seen <= 0 || last == null) Vanish(); else { shown = ""; Present(at.X, at.Y, at.Width, at.Height, last); } }
        public void Vanish() { Seen = 0; if (Visible) { Hide(); shown = ""; before = null; } }
        public void Forget() { clip = before = null; name = null; shown = ""; }
    }
}

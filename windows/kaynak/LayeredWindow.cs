using System;
using System.Drawing;
using System.Runtime.InteropServices;
using System.Windows.Forms;

namespace Dobby
{
    /// <summary>A window with no frame that shows pixels with their own transparency. Clicks beside the drawing go to what lies behind.</summary>
    public class LayeredWindow : Form
    {
        IntPtr dc, bitmap, old, bits; int[] canvas = new int[0]; int cw, ch;
        public LayeredWindow() { FormBorderStyle = FormBorderStyle.None; ShowInTaskbar = false; TopMost = true; StartPosition = FormStartPosition.Manual; }
        protected override bool ShowWithoutActivation { get { return true; } }
        protected override CreateParams CreateParams { get { CreateParams p = base.CreateParams; p.ExStyle |= 0x80000 | 0x80 | 0x8000000 | 0x8; return p; } }   // layered, tool window, never active, topmost

        /// <summary>Lays the clips over each other (the last one on top) and puts the picture at a place on the screen.</summary>
        protected double Seen;   // 0: not to be seen .. 1: whole
        protected void Present(int left, int top, int width, int height, params Layer[] layers)
        {
            if (!IsHandleCreated || width < 1 || height < 1) return; Reserve(width, height); Array.Clear(canvas, 0, canvas.Length);
            foreach (Layer l in layers) if (l.Pixels != null && l.Alpha > 0) Blend(l);
            Marshal.Copy(canvas, 0, bits, canvas.Length); var p = new Point(left, top); var s = new Size(cw, ch); var o = new Point(0, 0); var f = new BlendFunction { SourceConstantAlpha = (byte)(255 * Math.Max(0, Math.Min(1, Seen))), AlphaFormat = 1 };
            UpdateLayeredWindow(Handle, IntPtr.Zero, ref p, ref s, dc, ref o, 0, ref f, 2);
        }
        void Blend(Layer l)
        {
            int k = (int)(l.Alpha * 256); for (int y = Math.Max(0, -l.Y); y < l.Height && y + l.Y < ch; y++) for (int x = Math.Max(0, -l.X), i = y * l.Width + x, j = (y + l.Y) * cw + x + l.X; x < l.Width && x + l.X < cw; x++, i++, j++)
                {
                    int s = l.Pixels[i]; if (s == 0) continue; if (k < 256) s = (int)((((uint)s >> 8 & 0xff00ff) * (uint)k & 0xff00ff00) | (((uint)s & 0xff00ff) * (uint)k >> 8 & 0xff00ff));
                    int a = (int)((uint)s >> 24), d = canvas[j]; if (a == 255 || d == 0) { canvas[j] = s; continue; } uint q = (uint)(256 - a); canvas[j] = s + (int)((((uint)d >> 8 & 0xff00ff) * q & 0xff00ff00) | (((uint)d & 0xff00ff) * q >> 8 & 0xff00ff));
                }
        }
        void Reserve(int w, int h)
        {
            if (w == cw && h == ch) return; Free(); cw = w; ch = h; canvas = new int[w * h]; dc = CreateCompatibleDC(IntPtr.Zero);
            var b = new BitmapInfo { Size = 40, Width = w, Height = -h, Planes = 1, BitCount = 32 }; bitmap = CreateDIBSection(dc, ref b, 0, out bits, IntPtr.Zero, 0); old = SelectObject(dc, bitmap);
        }
        void Free() { if (dc == IntPtr.Zero) return; SelectObject(dc, old); DeleteObject(bitmap); DeleteDC(dc); dc = IntPtr.Zero; }
        protected override void Dispose(bool disposing) { Free(); base.Dispose(disposing); }

        protected struct Layer { public int[] Pixels; public int X, Y, Width, Height; public double Alpha; }
        [StructLayout(LayoutKind.Sequential, Pack = 1)] struct BlendFunction { public byte BlendOp, BlendFlags, SourceConstantAlpha, AlphaFormat; }
        [StructLayout(LayoutKind.Sequential)] struct BitmapInfo { public int Size, Width, Height; public short Planes, BitCount; public int Compression, SizeImage, XPels, YPels, ClrUsed, ClrImportant, Colors; }
        [DllImport("user32.dll", SetLastError = true)] static extern bool UpdateLayeredWindow(IntPtr w, IntPtr dst, ref Point at, ref Size size, IntPtr src, ref Point from, int key, ref BlendFunction f, int flags);
        [DllImport("gdi32.dll")] static extern IntPtr CreateCompatibleDC(IntPtr dc);
        [DllImport("gdi32.dll")] static extern bool DeleteDC(IntPtr dc);
        [DllImport("gdi32.dll")] static extern IntPtr SelectObject(IntPtr dc, IntPtr o);
        [DllImport("gdi32.dll")] static extern bool DeleteObject(IntPtr o);
        [DllImport("gdi32.dll")] static extern IntPtr CreateDIBSection(IntPtr dc, ref BitmapInfo b, uint usage, out IntPtr bits, IntPtr section, uint offset);
    }
}

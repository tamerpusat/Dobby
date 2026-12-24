using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Threading;
using System.Windows.Forms;

namespace Dobby
{
    /// <summary>The window in which the person makes a cat from photos. All of it stays on this computer.</summary>
    public sealed class CatWindow : Form
    {
        readonly PictureBox photo = new PictureBox { SizeMode = PictureBoxSizeMode.Zoom, BackColor = Color.FromArgb(232, 232, 232) }, preview = new PictureBox { SizeMode = PictureBoxSizeMode.Zoom }; readonly FlowLayoutPanel strip = new FlowLayoutPanel { WrapContents = false, AutoScroll = true };
        readonly TextBox name = new TextBox { MaxLength = 40 }; readonly ComboBox coat = List("Tüysüz", "Kısa", "Uzun"), pattern = List("Düz", "Tekir", "Smokin", "Üç renkli", "Siyam"), clothes = List("Renkli kazak", "Çizgili yelek", "Haki yelek", "Kıyafetsiz", "El örgüsü"); readonly TrackBar ears = new TrackBar { Minimum = 60, Maximum = 105, TickStyle = TickStyle.None, AutoSize = false };
        readonly RadioButton[] which = new RadioButton[5]; readonly Button[] colour = new Button[5]; readonly Button save, cancel, add; readonly ProgressBar bar = new ProgressBar { Visible = false }; readonly Label note, hint; readonly List<Bitmap> photos = new List<Bitmap>(); readonly System.Windows.Forms.Timer clock = new System.Windows.Forms.Timer { Interval = 1000 };
        string editing, drawing, fresh; List<Process> work; int previewNumber; bool filling; public event Action<string> Finished;

        static ComboBox List(params string[] words) { var c = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList }; foreach (string w in words) c.Items.Add(Words.Say(w)); return c; }
        T Put<T>(T c, int x, int y, int w, int h) where T : Control { c.SetBounds(x, y, w, h); Controls.Add(c); return c; }
        void Row(int y, string label, Control c) { Put(new Label { Text = Words.Say(label), TextAlign = ContentAlignment.MiddleRight }, 392, y, 86, 24); Put(c, 486, y, 246, 24); }
        public CatWindow()
        {
            Text = Words.Say("Kendi kedin"); Font = SystemFonts.MessageBoxFont; FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; ClientSize = new Size(752, 580); StartPosition = FormStartPosition.CenterScreen; AutoScaleMode = AutoScaleMode.Dpi;
            add = Put(new Button { Text = Words.Say("Fotoğraf ekle…") }, 16, 14, 360, 30); add.Click += (s, e) => Choose(); Put(photo, 16, 52, 360, 360); photo.MouseDown += Pick; Put(strip, 16, 418, 360, 84); note = Put(new Label { Text = Words.Say("Birkaç fotoğraf ekle. Hepsi bu bilgisayarda kalır.") }, 16, 506, 360, 36);
            Put(preview, 392, 14, 344, 252); Row(274, "Adı", name); Row(304, "Tüyü", coat); Row(334, "Deseni", pattern); Row(364, "Kulakları", ears); Row(394, "Kıyafet", clothes);
            string[] names = { "Ana renk", "İkinci", "Üçüncü", "Göz", "Burun" }; for (int i = 0; i < 5; i++) { int k = i; which[i] = Put(new RadioButton { Text = Words.Say(names[i]), Appearance = Appearance.Button, TextAlign = ContentAlignment.MiddleCenter, Checked = i == 0 }, 392 + i * 69, 428, 66, 26); colour[i] = Put(new Button { FlatStyle = FlatStyle.Flat }, 392 + i * 69, 458, 66, 24); colour[i].Click += (s, e) => { using (var d = new ColorDialog { Color = colour[k].BackColor, FullOpen = true }) if (d.ShowDialog(this) == DialogResult.OK) { colour[k].BackColor = d.Color; Draw(); } }; }
            hint = Put(new Label { Text = Words.Say("Fotoğrafa tıkla, seçili rengi oradan alsın.") }, 392, 488, 344, 34); Put(bar, 16, 544, 360, 18); cancel = Put(new Button { Text = Words.Say("Vazgeç") }, 470, 536, 110, 30); cancel.Click += (s, e) => Hide(); save = Put(new Button { Text = Words.Say("Kaydet ve çiz") }, 590, 536, 146, 30); save.Click += (s, e) => Save(); AcceptButton = save;
            foreach (ComboBox c in new[] { coat, pattern, clothes }) c.SelectedIndexChanged += (s, e) => Draw(); ears.MouseUp += (s, e) => Draw(); ears.KeyUp += (s, e) => Draw(); clock.Tick += (s, e) => Look(); FormClosing += (s, e) => { if (e.CloseReason == CloseReason.UserClosing) { e.Cancel = true; Hide(); } };
        }
        static string Hex(Color c) { return c.R.ToString("x2") + c.G.ToString("x2") + c.B.ToString("x2"); }
        string Look_ { get { return "tuy=" + coat.SelectedIndex + " desen=" + (pattern.SelectedIndex + 1) + " kulak=" + (ears.Value / 100.0).ToString("0.00", CultureInfo.InvariantCulture) + " k1=" + Hex(colour[0].BackColor) + " k2=" + Hex(colour[1].BackColor) + " k3=" + Hex(colour[2].BackColor) + " goz=" + Hex(colour[3].BackColor) + " burun=" + Hex(colour[4].BackColor); } }
        void Fill(string look)
        {
            filling = true; string[] keys = { "k1", "k2", "k3", "goz", "burun" }; foreach (string part in (look ?? "tuy=1 desen=2 kulak=0.74 k1=a08a70 k2=3d3128 k3=c77a35 goz=9aa84a burun=b9736a").Split(' ')) { string[] p = part.Split('='); if (p.Length < 2) continue; int n; double d; if (p[0] == "tuy" && int.TryParse(p[1], out n)) coat.SelectedIndex = Math.Max(0, Math.Min(2, n)); else if (p[0] == "desen" && int.TryParse(p[1], out n)) pattern.SelectedIndex = Math.Max(0, Math.Min(4, n - 1)); else if (p[0] == "kulak" && double.TryParse(p[1], NumberStyles.Float, CultureInfo.InvariantCulture, out d)) ears.Value = Math.Max(60, Math.Min(105, (int)Math.Round(d * 100))); else { int k = Array.IndexOf(keys, p[0]); if (k >= 0 && int.TryParse(p[1], NumberStyles.HexNumber, CultureInfo.InvariantCulture, out n)) colour[k].BackColor = Color.FromArgb(255, n >> 16 & 255, n >> 8 & 255, n & 255); } } filling = false;
        }
        public int Percent { get { if (drawing == null) return -1; long t = 0; for (int i = 0; i < work.Count; i++) { var f = new FileInfo(Path.Combine(fresh, "ilerleme-" + i)); if (f.Exists) t += f.Length; } return (int)Math.Min(99, t * 100 / Cats.AllFrames); } }
        public void Open(string id)
        {
            if (drawing == null) { editing = id; Cat c = id == null ? null : Cat.Read(id); name.Text = c == null ? "" : c.Name; Fill(c == null ? null : c.Look); filling = true; clothes.SelectedIndex = c == null ? 3 : Math.Max(0, Math.Min(4, c.Clothes)); filling = false; photos.Clear(); strip.Controls.Clear(); photo.Image = null; Draw(); } Show(); Activate();
            string test = Environment.GetEnvironmentVariable("DOBBY_FOTO"); if (test != null && drawing == null) Add(test.Split('|'));
        }
        void Choose() { using (var d = new OpenFileDialog { Multiselect = true, Filter = Words.Say("Fotoğraflar") + "|*.jpg;*.jpeg;*.png;*.bmp;*.gif;*.tif;*.tiff" }) if (d.ShowDialog(this) == DialogResult.OK) Add(d.FileNames); }
        void Add(string[] files)
        {
            var some = files.Select(Cats.Load).Where(b => b != null).ToList(); if (some.Count == 0) return; photos.AddRange(some);
            foreach (Bitmap b in some) { Bitmap mine = b; var p = new PictureBox { Image = b, SizeMode = PictureBoxSizeMode.Zoom, Size = new Size(58, 54), Cursor = Cursors.Hand }; p.Click += (s, e) => photo.Image = mine; strip.Controls.Add(p); }
            photo.Image = some[0]; string look = Cats.Guess(some); if (look != null) Fill(look); Draw();
        }
        void Pick(object sender, MouseEventArgs e)
        {
            var b = photo.Image as Bitmap; if (b == null) return; double k = Math.Min((double)photo.Width / b.Width, (double)photo.Height / b.Height); int cx = (int)((e.X - (photo.Width - b.Width * k) / 2) / k), cy = (int)((e.Y - (photo.Height - b.Height * k) / 2) / k), r = b.Width / 160 + 1, n = 0; long x = 0, y = 0, z = 0;
            for (int j = cy - r; j <= cy + r; j++) for (int i = cx - r; i <= cx + r; i++) if (i >= 0 && j >= 0 && i < b.Width && j < b.Height) { Color c = b.GetPixel(i, j); x += c.R; y += c.G; z += c.B; n++; } if (n == 0) return; for (int i = 0; i < 5; i++) if (which[i].Checked) colour[i].BackColor = Color.FromArgb((int)(x / n), (int)(y / n), (int)(z / n)); Draw();
        }
        void Draw()
        {
            if (filling || clothes.SelectedIndex < 0) return; colour[1].Enabled = pattern.SelectedIndex != 0; colour[2].Enabled = pattern.SelectedIndex == 3; int no = ++previewNumber; string look = Look_, dress = clothes.SelectedIndex.ToString(), file = Path.Combine(Path.GetTempPath(), "dobby-" + Process.GetCurrentProcess().Id + "-" + no + ".png");
            ThreadPool.QueueUserWorkItem(o => { try { if (no != previewNumber) return; using (Process p = Cats.Paint("onizle", look, dress, "watch", "4", file, "1")) p.WaitForExit(); if (!File.Exists(file)) return; byte[] data = File.ReadAllBytes(file); File.Delete(file); BeginInvoke((Action)(() => { if (no == previewNumber) preview.Image = Image.FromStream(new MemoryStream(data)); })); } catch (IOException) { } catch (InvalidOperationException) { } catch (System.ComponentModel.Win32Exception) { } });
        }
        void Save()
        {
            if (drawing != null) return; string id = editing ?? ((long)(DateTime.UtcNow - new DateTime(1970, 1, 1)).TotalSeconds).ToString(), folder = Path.Combine(Cats.Root, id), call = name.Text.Trim(); if (call == "") call = Words.Say("Kedim"); var cat = new Cat { Id = id, Name = call, Look = Look_, Clothes = clothes.SelectedIndex }; Cat was = editing == null ? null : Cat.Read(id);
            try
            {
                Directory.CreateDirectory(folder); string list = Path.Combine(folder, "kareler.txt"); if (was != null && was.Look == cat.Look && was.Clothes == cat.Clothes && File.Exists(list) && File.ReadAllText(list).Contains(" kalorifer")) { cat.Write(folder); Hide(); if (Finished != null) Finished(id); return; }   // only the name is new; a drawing without the newest movements is made again
                fresh = Path.Combine(folder, "yeni"); Cats.Remove(fresh); Directory.CreateDirectory(Path.Combine(fresh, "gercekci")); Directory.CreateDirectory(Path.Combine(fresh, "pixelart")); Directory.CreateDirectory(Path.Combine(fresh, "piksel")); cat.Write(fresh); int n = Math.Max(1, Math.Min(12, Environment.ProcessorCount - 1)); work = new List<Process>(); drawing = id;
                for (int i = 0; i < n; i++) work.Add(Cats.Paint("yap", cat.Look, cat.Clothes.ToString(), fresh, i.ToString(), n.ToString()));
            }
            catch (IOException) { Fail(); return; } catch (UnauthorizedAccessException) { Fail(); return; } catch (System.ComponentModel.Win32Exception) { Fail(); return; }
            save.Enabled = false; bar.Value = 0; bar.Visible = true; note.Text = Words.Say("Bütün hareketleri çizmek birkaç dakika sürer. Bu sırada pencereyi kapatabilirsin."); clock.Start();
        }
        void Look()
        {
            bar.Value = Math.Max(0, Percent); if (work.Any(p => !p.HasExited)) return; clock.Stop(); string id = drawing, folder = Path.Combine(Cats.Root, id); var list = new StringBuilder(); bool good = work.All(p => p.ExitCode == 0);
            try
            {
                for (int i = 0; i < work.Count && good; i++) { string f = Path.Combine(fresh, "parca-" + i + ".txt"), t = File.ReadAllText(f).Replace("\r", ""); good = t.EndsWith("tamam\n"); if (good) list.Append(t.Substring(0, t.Length - 6)); File.Delete(f); File.Delete(Path.Combine(fresh, "ilerleme-" + i)); }
                if (good) { File.WriteAllText(Path.Combine(fresh, "kareler.txt"), list.ToString()); foreach (string d in new[] { "gercekci", "pixelart", "piksel" }) { Cats.Remove(Path.Combine(folder, d)); Directory.Move(Path.Combine(fresh, d), Path.Combine(folder, d)); } foreach (string f in new[] { "kareler.txt", "kedi.txt" }) { File.Delete(Path.Combine(folder, f)); File.Move(Path.Combine(fresh, f), Path.Combine(folder, f)); } }
            }
            catch (IOException) { good = false; } catch (UnauthorizedAccessException) { good = false; }
            if (!good) { Fail(); return; } Rest(); Hide(); if (Finished != null) Finished(id);
        }
        void Rest() { Cats.Remove(fresh); drawing = null; save.Enabled = true; bar.Visible = false; note.Text = Words.Say("Birkaç fotoğraf ekle. Hepsi bu bilgisayarda kalır."); }
        void Fail() { Stop(); Rest(); MessageBox.Show(Words.Say("Diskte yer olduğundan emin olup tekrar dener misin?"), Words.Say("Çizilemedi")); }
        public void Stop()
        {
            clock.Stop(); if (work != null) foreach (Process p in work) try { if (!p.HasExited) { p.Kill(); p.WaitForExit(2000); } } catch (InvalidOperationException) { } catch (System.ComponentModel.Win32Exception) { }
            if (drawing != null) { Cats.Remove(fresh); string f = Path.Combine(Cats.Root, drawing); if (!File.Exists(Path.Combine(f, "kareler.txt"))) Cats.Remove(f); }
        }
        public void Test() { name.Text = "Deneme"; Save(); }
    }
}

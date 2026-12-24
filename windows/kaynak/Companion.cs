using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;
using System.Windows.Forms;

namespace Dobby
{
    /// <summary>Brings brain, pictures, windows and menu together.</summary>
    public sealed class Companion : ApplicationContext
    {
        const int CatWidth = 520, CatHeight = 424, CatPivotX = 260, CatPivotY = 336, HouseWidth = 672, HouseHeight = 432, HousePivotX = 336, HousePivotY = 405; const double DoorOffset = -126, Scruff = 152;
        readonly Settings settings = new Settings(); readonly SpriteStore store; readonly Brain brain; readonly Stage cat, house; readonly NotifyIcon tray; readonly CatWindow own = new CatWindow(); readonly Updater updater; readonly Timer daily = new Timer { Interval = 10000 }; readonly Timer timer = new Timer { Interval = 15 }; readonly Stopwatch watch = Stopwatch.StartNew();
        readonly double dpi; double last, onTop; double houseX; bool hidden; Screen screen;

        public Companion()
        {
            using (Graphics g = Graphics.FromHwnd(IntPtr.Zero)) dpi = Math.Max(1, g.DpiX / 96.0);
            if (settings.Own != "" && !File.Exists(Path.Combine(Cats.Root, settings.Own, "kareler.txt"))) settings.Own = ""; store = new SpriteStore(); store.Change(Look, Scale); brain = new Brain(store, Environment.TickCount) { Scale = Scale, HouseVisible = settings.House }; screen = Screen.PrimaryScreen; Measure(); brain.X = (brain.Left + brain.Right) / 2; brain.Y = brain.Ground;
            house = new Stage(store, "Dobby'nin evi", HouseWidth, HouseHeight, HousePivotX, HousePivotY) { Base = "house" }; cat = new Stage(store, "Dobby", CatWidth, CatHeight, CatPivotX, CatPivotY);
            cat.Clicked += () => brain.Pet(); cat.Lifted += () => brain.PickUp(); cat.Carried += p => { brain.X = p.X; brain.Y = p.Y + Scruff * Scale; screen = Screen.FromPoint(p); }; cat.Dropped += () => { Measure(); brain.Drop(); };
            house.Clicked += () => { if (brain.AtHome) brain.Pet(); else brain.GoHome(); }; house.Carried += p => { Rectangle a = screen.WorkingArea; settings.HouseAt = Math.Max(0, Math.Min(1, (p.X - a.Left) / (double)a.Width)); Measure(); }; house.Dropped += () => settings.Save();
            own.Finished += id => { store.ReadCats(); Become(id); }; ContextMenuStrip menu = BuildMenu(); cat.ContextMenuStrip = house.ContextMenuStrip = menu; tray = new NotifyIcon { Text = "Dobby", Visible = true, ContextMenuStrip = menu, Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath) };
            if (settings.New) { settings.WithWindows = true; settings.Save(); } else if (settings.WithWindows) settings.WithWindows = true;   // comes with each start, until the person turns it off
            timer.Tick += (s, e) => Tick(); timer.Start(); updater = new Updater(); updater.Checked += () => house.Light = updater.Available ? 2 : 1; daily.Tick += (s, e) => { daily.Interval = 4 * 3600 * 1000; updater.Check(); };
            string test = Environment.GetEnvironmentVariable("DOBBY_DENEME"); if (test == null) brain.Greet(); else { daily.Interval = 1000; var once = new Timer { Interval = 2000 }; once.Tick += (s, e) => { once.Stop(); if (test == "sev") brain.Pet(); else if (test == "pencere") brain.Perch(); else if (test == "evine") brain.GoHome(); else if (test == "uyut") brain.GoSleep(); else if (test == "saldir") brain.Attack(); else if (test == "guncelle") Update(); else if (test == "yeniKedi" || test == "kediDene") own.Open(null); if (test == "kediDene") { var later = new Timer { Interval = 12000 }; later.Tick += (a, b) => { later.Stop(); own.Test(); }; later.Start(); } }; once.Start(); }
            daily.Start();
        }
        /// <summary>The look that is shown. The extra realistic one and no outfit are drawn for Dobby only: the choice is kept, and where it is not drawn he wears the pullover.</summary>
        string Look
        {
            get
            {
                string style = settings.Own != "" && settings.Style == "detayli" ? "gercekci" : settings.Style, who = settings.Own != "" ? settings.Own : settings.Clothes;
                if (!store.Drawn(style + "/" + who)) who = "kazak"; if (!store.Drawn(style + "/" + who)) style = "gercekci"; return style + "/" + who;
            }
        }
        double Scale { get { double s = settings.Factor * dpi, dot = SpriteStore.Dot(settings.Style); return dot > 0 ? Math.Max(1, Math.Round(s * dot)) / dot : s; } }

        void Measure()
        {
            Rectangle a = screen.WorkingArea; double s = Scale; brain.Scale = s; brain.Left = a.Left + 90 * s; brain.Right = a.Right - 90 * s; brain.Ground = a.Bottom; brain.CanDrape = screen.Bounds.Bottom - a.Bottom > 60 * s;
            double half = HousePivotX * s; houseX = Math.Max(a.Left + half, Math.Min(a.Right - half, a.Left + settings.HouseAt * a.Width)); brain.HouseDoorX = Math.Max(brain.Left, Math.Min(brain.Right, houseX + DoorOffset * s)); brain.HouseVisible = settings.House;
        }
        void Tick()
        {
            double t = watch.Elapsed.TotalSeconds, dt = Math.Min(.1, t - last); last = t; Measure();
            if (t - onTop > 1.5) { onTop = t; hidden = FullScreenAppInFront(); if (!hidden && !cat.ContextMenuStrip.Visible) { if (house.Visible) Raise(house); if (cat.Visible) Raise(cat); } }
            if (hidden) { cat.Vanish(); house.Vanish(); return; }
            Point c = Cursor.Position; brain.CursorX = c.X; brain.CursorY = c.Y; brain.Tick(dt);
            bool inside = SpriteStore.HouseClips.Contains(brain.Clip);
            if (settings.House || inside) house.Draw(inside ? brain.Clip : "house", inside ? brain.Frame : 0, 1, houseX, brain.Ground, Scale, dt); else house.Vanish();
            if (inside) cat.Dissolve(dt); else cat.Draw(brain.Clip, brain.Frame, brain.Direction, brain.X, brain.Y, Scale, dt);
        }

        // ---- menu ----
        ContextMenuStrip BuildMenu()
        {
            var m = new ContextMenuStrip(); ToolStripMenuItem sleep = Item("Uyut", () => { if (brain.Asleep) brain.Wake(); else brain.GoSleep(); }), perch = Item("Pencereden baksın", () => brain.Perch()), home = Item("Evine gönder", () => { if (brain.AtHome) brain.ComeOut(); else { if (!settings.House) { settings.House = true; Apply(); } brain.GoHome(); } }), show = Item("Evini göster", () => { settings.House = !settings.House; if (!settings.House) brain.ComeOut(); Apply(); }), start = Item("Bilgisayar açılınca gelsin", () => settings.WithWindows = !settings.WithWindows);
            ToolStripMenuItem style = Choice("Görünüm", () => Look.Substring(0, Look.IndexOf('/')), v => settings.Style = v, "gercekci", "Gerçekçi", "detayli", "Daha gerçekçi", "pixelart", "Pixel art", "piksel", "Piksel"), size = Choice("Boyut", () => settings.Size, v => settings.Size = v, "kucuk", "Küçük", "orta", "Orta", "buyuk", "Büyük");
            var cats = new ToolStripMenuItem(Words.Say("Kedi")); cats.DropDownItems.Add("Dobby"); ToolStripMenuItem clothes = Choice("Kıyafet", () => Look.Substring(Look.IndexOf('/') + 1), v => settings.Clothes = v, "kazak", "Renkli kazak", "cizgili", "Çizgili yelek", "haki", "Haki yelek", "orgu", "Annemin ördüğü", "sade", "Kıyafetsiz"), fresh = Item("Güncelle", Update); var red = new Bitmap(16, 16); using (Graphics g = Graphics.FromImage(red)) { g.SmoothingMode = System.Drawing.Drawing2D.SmoothingMode.AntiAlias; using (var b = new SolidBrush(Color.FromArgb(255, 69, 58))) g.FillEllipse(b, 3, 3, 10, 10); }
            m.Items.AddRange(new ToolStripItem[] { Item("Sev", () => brain.Pet()), Item("Ödül ver", () => brain.Treat()), Item("İmleci kovala", () => brain.Attack()), sleep, home, perch, new ToolStripSeparator(), cats, clothes, style, size, show, start, new ToolStripSeparator(), fresh, Item("Çıkış", ExitThread) });
            m.Opening += (s, e) => { sleep.Text = Words.Say(brain.Asleep ? "Uyandır" : "Uyut"); perch.Text = Words.Say(brain.OnWindow ? "Pencereden insin" : "Pencereden baksın"); perch.Visible = store.Has("window"); style.DropDownItems[1].Enabled = settings.Own == ""; clothes.DropDownItems[4].Visible = settings.Own == "" && settings.Style == "detayli" && store.Drawn("detayli/sade"); home.Text = Words.Say(brain.AtHome ? "Evinden çağır" : "Evine gönder"); clothes.Enabled = settings.Own == ""; FillCats(cats); show.Checked = settings.House; start.Checked = settings.WithWindows; fresh.Enabled = !updater.Busy; fresh.Image = updater.Available ? red : null; fresh.Text = updater.Busy ? Words.Say("Güncelleniyor…") : updater.Available ? Words.Say("Güncelle") + ", " + updater.Newest.ToString(3) + " " + Words.Say("hazır") : Words.Say("Güncelle"); }; return m;
        }
        // ---- cats: Dobby always comes first and cannot be deleted ----
        void Become(string id) { settings.Own = id; settings.Save(); store.Change(Look, Scale); cat.Forget(); house.Forget(); brain.Greet(); }
        void FillCats(ToolStripMenuItem menu)
        {
            menu.DropDownItems.Clear(); menu.DropDownItems.Add(new ToolStripMenuItem("Dobby", null, (s, e) => Become("")) { Checked = settings.Own == "" }); foreach (Cat c in Cats.All()) { string id = c.Id; menu.DropDownItems.Add(new ToolStripMenuItem(c.Name.Replace("&", "&&"), null, (s, e) => Become(id)) { Checked = settings.Own == id }); }
            int done = own.Percent; menu.DropDownItems.Add(new ToolStripSeparator()); menu.DropDownItems.Add(new ToolStripMenuItem(done < 0 ? Words.Say("Yeni kedi…") : Words.Say("Çiziliyor") + " %" + done, null, (s, e) => own.Open(null)) { Enabled = done < 0 });
            if (settings.Own != "" && done < 0) { menu.DropDownItems.Add(Item("Düzenle…", () => own.Open(settings.Own))); menu.DropDownItems.Add(Item("Sil…", () => { Cat c = Cat.Read(settings.Own); if (c != null && MessageBox.Show(Words.Say("Bu kedi ve çizimleri bilgisayardan silinir. Dobby kalır."), c.Name + " " + Words.Say("silinsin mi?"), MessageBoxButtons.OKCancel) == DialogResult.OK) { Become(""); Cats.Delete(c.Id); } })); }
        }
        void Update()
        {
            updater.Check(ok =>
            {
                if (updater.Available) updater.Install(ExitThread);
                else if (ok) MessageBox.Show(Words.Say("En son sürüm sende:") + " " + Updater.Mine.ToString(3), Words.Say("Dobby güncel")); else MessageBox.Show(Words.Say("İnternet bağlantını kontrol edip tekrar dener misin?"), Words.Say("Güncellemeye bakılamadı"));
            });
        }
        static ToolStripMenuItem Item(string text, Action act) { var i = new ToolStripMenuItem(Words.Say(text)); i.Click += (s, e) => act(); return i; }
        ToolStripMenuItem Choice(string text, Func<string> get, Action<string> set, params string[] pairs)
        {
            var menu = new ToolStripMenuItem(Words.Say(text)); for (int i = 0; i < pairs.Length; i += 2) { string value = pairs[i]; menu.DropDownItems.Add(new ToolStripMenuItem(Words.Say(pairs[i + 1]), null, (s, e) => { set(value); Apply(); }) { Tag = value }); }
            menu.DropDownOpening += (s, e) => { foreach (ToolStripMenuItem i in menu.DropDownItems) i.Checked = (string)i.Tag == get(); }; return menu;
        }
        void Apply() { settings.Save(); if (store.Style != Look || store.Scale != Scale) { store.Change(Look, Scale); cat.Forget(); house.Forget(); brain.Refresh(); } Measure(); }
        protected override void ExitThreadCore() { timer.Stop(); daily.Stop(); own.Stop(); own.Dispose(); tray.Visible = false; tray.Dispose(); store.Close(); cat.Close(); house.Close(); base.ExitThreadCore(); }

        // ---- Windows ----
        static void Raise(Form f) { SetWindowPos(f.Handle, new IntPtr(-1), 0, 0, 0, 0, 0x13); }
        /// <summary>A film or a game that fills the screen is not to be disturbed.</summary>
        bool FullScreenAppInFront()
        {
            IntPtr w = GetForegroundWindow(); if (w == IntPtr.Zero) return false; var n = new StringBuilder(64); GetClassName(w, n, 64); string c = n.ToString(); if (c == "Progman" || c == "WorkerW" || c == "Shell_TrayWnd" || c == "XamlExplorerHostIslandWindow" || w == GetDesktopWindow()) return false;
            Rect r; if (!GetWindowRect(w, out r)) return false; Rectangle b = screen.Bounds; return r.Left <= b.Left && r.Top <= b.Top && r.Right >= b.Right && r.Bottom >= b.Bottom;
        }
        [StructLayout(LayoutKind.Sequential)] struct Rect { public int Left, Top, Right, Bottom; }
        [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr w, IntPtr after, int x, int y, int cx, int cy, uint flags);
        [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
        [DllImport("user32.dll")] static extern IntPtr GetDesktopWindow();
        [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr w, StringBuilder name, int max);
        [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr w, out Rect r);
    }
}

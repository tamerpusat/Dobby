using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Net;
using System.Security.Cryptography;
using System.Threading;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;
using System.Windows.Forms;
using Timer = System.Windows.Forms.Timer;

namespace Dobby
{
    /// <summary>Brings brain, pictures, windows and menu together.</summary>
    public sealed class Companion : ApplicationContext
    {
        const int CatWidth = 520, CatHeight = 544, CatPivotX = 260, CatPivotY = 456, HouseWidth = 672, HouseHeight = 432, HousePivotX = 336, HousePivotY = 405; const double DoorOffset = -126, Scruff = 152;
        readonly Settings settings = new Settings(); readonly SpriteStore store; readonly Brain brain; readonly Stage cat, house; readonly NotifyIcon tray; readonly CatWindow own = new CatWindow(); readonly Updater updater; readonly Timer daily = new Timer { Interval = 10000 }; readonly Timer timer = new Timer { Interval = 15 }; readonly Stopwatch watch = Stopwatch.StartNew();
        readonly double dpi; double last, onTop; double houseX; bool hidden; Screen screen;
        readonly Timer second = new Timer { Interval = 1000 }; int seconds; bool special; long idleBefore, allBefore; DateTime lastCheck; System.Media.SoundPlayer player; bool busy;
        readonly SynchronizationContext ui; int detailPercent = -1;

        public Companion()
        {
            using (Graphics g = Graphics.FromHwnd(IntPtr.Zero)) dpi = Math.Max(1, g.DpiX / 96.0);
            if (settings.Own != "" && !File.Exists(Path.Combine(Cats.Root, settings.Own, "kareler.txt"))) settings.Own = ""; special = Today(settings.SpecialDay); store = new SpriteStore(); store.Change(Look, Scale); brain = new Brain(store, Environment.TickCount) { Scale = Scale, HouseVisible = settings.House }; screen = Screen.PrimaryScreen; Measure(); brain.X = (brain.Left + brain.Right) / 2; brain.Y = brain.Ground;
            house = new Stage(store, "Dobby'nin evi", HouseWidth, HouseHeight, HousePivotX, HousePivotY) { Base = "house" }; cat = new Stage(store, "Dobby", CatWidth, CatHeight, CatPivotX, CatPivotY);
            cat.Clicked += () => Pet(); cat.Lifted += () => brain.PickUp(); cat.Carried += p => { brain.X = p.X; brain.Y = p.Y + Scruff * Scale; screen = Screen.FromPoint(p); }; cat.Dropped += () => { Measure(); brain.Drop(); };
            house.Clicked += () => { if (brain.AtHome) Pet(); else brain.GoHome(); }; house.Carried += p => { Rectangle a = screen.WorkingArea; settings.HouseAt = Math.Max(0, Math.Min(1, (p.X - a.Left) / (double)a.Width)); Measure(); }; house.Dropped += () => settings.Save();
            own.Finished += id => { store.ReadCats(); Become(id); }; ContextMenuStrip menu = BuildMenu(); cat.ContextMenuStrip = house.ContextMenuStrip = menu; tray = new NotifyIcon { Text = "Dobby", Visible = true, ContextMenuStrip = menu, Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath) };
            if (settings.New) { settings.WithWindows = true; settings.Save(); } else if (settings.WithWindows) settings.WithWindows = true;   // comes with each start, until the person turns it off
            timer.Tick += (s, e) => Tick(); timer.Start(); updater = new Updater(); updater.Checked += () => house.Light = updater.Available ? 2 : 1; daily.Tick += (s, e) => { daily.Interval = 4 * 3600 * 1000; updater.Check(); };
            string test = Environment.GetEnvironmentVariable("DOBBY_DENEME"); if (test == null) brain.Greet(); else { daily.Interval = 1000; var once = new Timer { Interval = 2000 }; once.Tick += (s, e) => { once.Stop(); if (test == "sev") Pet(); else if (test == "sicak") brain.Warm(); else if (test == "kus") brain.Bird(); else if (test == "molaVakti") { brain.Break(); Play("miyav"); } else if (test == "sessiz") ToggleQuiet(); else if (test == "pencere") brain.Perch(); else if (test == "evine") brain.GoHome(); else if (test == "uyut") brain.GoSleep(); else if (test == "saldir") brain.Attack(); else if (test == "guncelle") Update(); else if (test == "yeniKedi" || test == "kediDene") own.Open(null); if (test == "kediDene") { var later = new Timer { Interval = 12000 }; later.Tick += (a, b) => { later.Stop(); own.Test(); }; later.Start(); } }; once.Start(); }
            brain.Quiet(settings.Quiet); second.Tick += (s, e) => EverySecond(); second.Start(); daily.Start(); ui = SynchronizationContext.Current ?? new WindowsFormsSynchronizationContext(); if (settings.Style == "detayli" && settings.Own == "") FetchDetail(false);
        }
        /// <summary>The look that is shown. The extra realistic one and no outfit are drawn for Dobby only: the choice is kept, and where it is not drawn he wears the pullover.</summary>
        string Look
        {
            get
            {
                string style = settings.Own != "" && settings.Style == "detayli" ? "gercekci" : settings.Style, who = settings.Own != "" ? settings.Own : special ? "orgu" : settings.Clothes;   // on his special day the one Mum knitted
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

        // ---- sound: from the person's own Sounds folder, else what comes with the program; silent if neither is there ----
        static string SoundFolder { get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "Dobby", "Sesler"); } }
        bool Play(string name)
        {
            if (!settings.Sound || settings.Quiet) return true;
            Stream s = null; string f = Path.Combine(SoundFolder, name + ".wav");
            try { s = File.Exists(f) ? File.OpenRead(f) : Assembly.GetExecutingAssembly().GetManifestResourceStream("ses." + name + ".wav"); if (s == null) return false; if (player != null) { player.Stop(); player.Dispose(); } var m = new MemoryStream(); using (s) s.CopyTo(m); m.Position = 0; player = new System.Media.SoundPlayer(m); player.Play(); return true; }
            catch (IOException) { return false; } catch (UnauthorizedAccessException) { return false; } catch (InvalidOperationException) { return false; }
        }
        void Pet() { brain.Pet(); if (!Play("mirlama")) Play("miyav"); }
        void OpenSounds()
        {
            try
            {
                Directory.CreateDirectory(SoundFolder); string o = Path.Combine(SoundFolder, "OKU.txt");
                if (!File.Exists(o)) File.WriteAllText(o, "Buraya .wav dosyaları koyabilirsin:\r\n  mirlama.wav  sevince\r\n  yalama.wav   ödül verince\r\n  miyav.wav    haber verince (mırlama yoksa sevince de)\r\nSesler yalnız bu bilgisayarda kalır.\r\n", Encoding.UTF8);
                Process.Start(SoundFolder);
            }
            catch (IOException) { } catch (UnauthorizedAccessException) { } catch (System.ComponentModel.Win32Exception) { }
        }
        // ---- do not disturb, news, how busy the computer is, the special day ----
        void ToggleQuiet() { settings.Quiet = !settings.Quiet; settings.Save(); brain.Quiet(settings.Quiet); }
        static bool Today(string day) { return day != "" && DateTime.Now.ToString("dd.MM", System.Globalization.CultureInfo.InvariantCulture) == day; }
        void EverySecond()
        {
            ReadNews(); seconds++; if (seconds % 5 == 0) { MeasureLoad(); CheckBreak(); } if (seconds % 10 == 0 && Today(settings.SpecialDay) != special) { special = Today(settings.SpecialDay); Apply(); }
        }
        /// <summary>Other programs (a test run, a tool that finished) write "gecti", "kaldi" or "bitti" into this file.</summary>
        void ReadNews()
        {
            string f = Path.Combine(Path.GetDirectoryName(SoundFolder), "haber"); if (!File.Exists(f)) return;
            try
            {
                bool fresh = (DateTime.UtcNow - File.GetLastWriteTimeUtc(f)).TotalSeconds < 300; string m = File.ReadAllText(f).Trim().ToLowerInvariant(); File.Delete(f);
                int what = m.StartsWith("gecti") || m.StartsWith("pass") ? 1 : m.StartsWith("kaldi") || m.StartsWith("fail") ? 2 : m.StartsWith("bitti") || m.StartsWith("done") ? 3 : 0;
                if (what != 0 && fresh && !settings.Quiet) { brain.News(what); Play("miyav"); }
            }
            catch (IOException) { } catch (UnauthorizedAccessException) { }
        }
        void MeasureLoad()
        {
            long idle, kernel, user; if (!GetSystemTimes(out idle, out kernel, out user)) return; long all = kernel + user;   // kernel holds idle too
            if (allBefore != 0 && all > allBefore) { double load = 1 - (double)(idle - idleBefore) / (all - allBefore); busy = busy ? load > .40 : load > .65; brain.Busy = busy; }
            idleBefore = idle; allBefore = all;
        }
        // how long nobody has touched the keyboard or the mouse; the clock of the wall, so that a sleeping computer is a long pause
        void CheckBreak()
        {
            DateTime now = DateTime.UtcNow; double passed = lastCheck == default(DateTime) ? 0 : (now - lastCheck).TotalSeconds; lastCheck = now;
            var info = new LastInput { Size = (uint)Marshal.SizeOf(typeof(LastInput)) };
            if (settings.Breaks && GetLastInputInfo(ref info) && brain.Work(unchecked((uint)Environment.TickCount - info.Time) / 1000.0, passed)) Play("miyav");
        }
        void AskSpecialDay()
        {
            using (var f = new Form { Text = Words.Say("Özel gün"), FormBorderStyle = FormBorderStyle.FixedDialog, MaximizeBox = false, MinimizeBox = false, StartPosition = FormStartPosition.CenterScreen, AutoScaleMode = AutoScaleMode.Dpi, ClientSize = new Size(340, 140) })
            {
                var l = new Label { Text = Words.Say("Gün.ay olarak yaz (örneğin 14.03). O gün annemin ördüğünü giyer. Boş bırakırsan kapanır."), Bounds = new Rectangle(12, 10, 316, 52) };
                var t = new TextBox { Text = settings.SpecialDay, Bounds = new Rectangle(12, 66, 100, 24), MaxLength = 5 };
                var ok = new Button { Text = Words.Say("Tamam"), DialogResult = DialogResult.OK, Bounds = new Rectangle(160, 102, 80, 28) }; var no = new Button { Text = Words.Say("Vazgeç"), DialogResult = DialogResult.Cancel, Bounds = new Rectangle(248, 102, 80, 28) };
                f.Controls.AddRange(new Control[] { l, t, ok, no }); f.AcceptButton = ok; f.CancelButton = no; if (f.ShowDialog() != DialogResult.OK) return;
                string m = t.Text.Trim(); DateTime d;
                if (m != "" && !DateTime.TryParseExact(m + ".2000", new[] { "d.M.yyyy", "dd.MM.yyyy" }, System.Globalization.CultureInfo.InvariantCulture, System.Globalization.DateTimeStyles.None, out d)) { MessageBox.Show(Words.Say("Gün.ay biçiminde yaz, örneğin 14.03."), Words.Say("Tarih anlaşılamadı")); return; }
                settings.SpecialDay = m == "" ? "" : DateTime.ParseExact(m + ".2000", new[] { "d.M.yyyy", "dd.MM.yyyy" }, System.Globalization.CultureInfo.InvariantCulture, System.Globalization.DateTimeStyles.None).ToString("dd.MM", System.Globalization.CultureInfo.InvariantCulture);
                special = Today(settings.SpecialDay); Apply();
            }
        }

        // ---- the extra realistic look comes apart, once (about 161 MB); checked against its sum before it is used ----
        void FetchDetail(bool tell)
        {
            if (detailPercent >= 0 || store.DetailThere || SpriteStore.DetailSum == "") return;
            string source = Environment.GetEnvironmentVariable("DOBBY_KAYNAK") ?? (Updater.Mine > new Version(0, 0, 0) ? "https://github.com/tamerpusat/Dobby/releases/download/v" + Updater.Mine.ToString(3) : "https://github.com/tamerpusat/Dobby/releases/latest/download");
            string tar = Path.Combine(Path.GetTempPath(), "dobby-detayli.tar"); detailPercent = 0;
            var sum = new WebClient(); sum.DownloadStringCompleted += (s, e) =>
            {
                sum.Dispose(); if (e.Error != null || e.Cancelled) { Fetched(false); return; }
                string want = e.Result.Trim().Split(' ')[0]; var file = new WebClient();
                file.DownloadProgressChanged += (s2, e2) => detailPercent = Math.Min(99, e2.ProgressPercentage);
                file.DownloadFileCompleted += (s2, e2) => { file.Dispose(); if (e2.Error != null || e2.Cancelled) { try { File.Delete(tar); } catch (IOException) { } Fetched(false); return; } ThreadPool.QueueUserWorkItem(x => { bool good = Unpack(tar, want); ui.Post(y => Fetched(good), null); }); };
                file.DownloadFileAsync(new Uri(source + "/Dobby-detayli.tar"), tar);
            };
            sum.DownloadStringAsync(new Uri(source + "/Dobby-detayli.tar.sha256"));
            if (tell) MessageBox.Show(Words.Say("Yaklaşık 161 MB, yalnız bir kez. Bitince Dobby kendiliğinden o görünüme geçer."), Words.Say("Daha gerçekçi görünüm indiriliyor"));
        }
        void Fetched(bool good)
        {
            detailPercent = -1;
            if (good) { store.ReadDetail(); Apply(); return; }
            MessageBox.Show(Words.Say("Dobby şimdilik gerçekçi görünümde kalıyor. İnternet bağlantını kontrol edip Görünüm'den tekrar seçer misin?"), Words.Say("İndirilemedi"));
        }
        static bool Unpack(string tar, string want)
        {
            try
            {
                string have; using (var h = SHA256.Create()) using (var f = File.OpenRead(tar)) have = BitConverter.ToString(h.ComputeHash(f)).Replace("-", "");
                if (!string.Equals(want, have, StringComparison.OrdinalIgnoreCase)) return false;
                string target = SpriteStore.DetailFolder, root = Path.GetDirectoryName(target), temp = Path.Combine(root, ".indiriliyor");
                if (Directory.Exists(temp)) Directory.Delete(temp, true); Directory.CreateDirectory(temp); Tar.Extract(tar, temp);
                if (Directory.Exists(target)) Directory.Delete(target, true); Directory.Move(Path.Combine(temp, "detayli"), target); Directory.Delete(temp, true);
                foreach (string other in Directory.GetDirectories(root)) if (other != target) Cats.Remove(other);   // those of earlier versions
                return true;
            }
            catch (IOException) { return false; } catch (UnauthorizedAccessException) { return false; } catch (FormatException) { return false; }
            finally { try { File.Delete(tar); } catch (IOException) { } }
        }

        // ---- menu ----
        ContextMenuStrip BuildMenu()
        {
            var m = new ContextMenuStrip(); ToolStripMenuItem sleep = Item("Uyut", () => { if (brain.Asleep) brain.Wake(); else brain.GoSleep(); }), perch = Item("Pencereden baksın", () => brain.Perch()), home = Item("Evine gönder", () => { if (brain.AtHome) brain.ComeOut(); else { if (!settings.House) { settings.House = true; Apply(); } brain.GoHome(); } }), show = Item("Evini göster", () => { settings.House = !settings.House; if (!settings.House) brain.ComeOut(); Apply(); }), start = Item("Bilgisayar açılınca gelsin", () => settings.WithWindows = !settings.WithWindows), quiet = Item("Rahatsız etme", ToggleQuiet), breaks = Item("Mola hatırlatsın", () => { settings.Breaks = !settings.Breaks; settings.Save(); }), day = Item("Özel gün…", AskSpecialDay), sounds = new ToolStripMenuItem(Words.Say("Sesler")), soundOn = Item("Ses", () => { settings.Sound = !settings.Sound; settings.Save(); }); sounds.DropDownItems.Add(soundOn); sounds.DropDownItems.Add(Item("Sesler klasörünü aç", OpenSounds));
            ToolStripMenuItem style = Choice("Görünüm", () => Look.Substring(0, Look.IndexOf('/')), v => { settings.Style = v; if (v == "detayli") FetchDetail(true); }, "gercekci", "Gerçekçi", "detayli", "Daha gerçekçi", "pixelart", "Pixel art", "piksel", "Piksel"), size = Choice("Boyut", () => settings.Size, v => settings.Size = v, "kucuk", "Küçük", "orta", "Orta", "buyuk", "Büyük");
            var cats = new ToolStripMenuItem(Words.Say("Kedi")); cats.DropDownItems.Add("Dobby"); ToolStripMenuItem clothes = Choice("Kıyafet", () => Look.Substring(Look.IndexOf('/') + 1), v => settings.Clothes = v, "kazak", "Renkli kazak", "cizgili", "Çizgili yelek", "haki", "Haki yelek", "orgu", "Annemin ördüğü", "sade", "Kıyafetsiz"), fresh = Item("Güncelle", Update); var red = new Bitmap(16, 16); using (Graphics g = Graphics.FromImage(red)) { g.SmoothingMode = System.Drawing.Drawing2D.SmoothingMode.AntiAlias; using (var b = new SolidBrush(Color.FromArgb(255, 69, 58))) g.FillEllipse(b, 3, 3, 10, 10); }
            m.Items.AddRange(new ToolStripItem[] { Item("Sev", Pet), Item("Ödül ver", () => { brain.Treat(); Play("yalama"); }), Item("İmleci kovala", () => brain.Attack()), sleep, home, perch, quiet, breaks, new ToolStripSeparator(), cats, clothes, style, size, day, sounds, show, start, new ToolStripSeparator(), fresh, Item("Çıkış", ExitThread) });
            m.Opening += (s, e) => { sleep.Text = Words.Say(brain.Asleep ? "Uyandır" : "Uyut"); perch.Text = Words.Say(brain.OnWindow ? "Pencereden insin" : "Pencereden baksın"); perch.Visible = store.Has("window"); style.DropDownItems[1].Enabled = settings.Own == ""; style.DropDownItems[1].Text = store.DetailThere ? Words.Say("Daha gerçekçi") : detailPercent >= 0 ? Words.Say("Daha gerçekçi") + " (" + Words.Say("indiriliyor") + " %" + detailPercent + ")" : Words.Say("Daha gerçekçi") + " (161 MB " + Words.Say("indirilecek") + ")"; clothes.DropDownItems[4].Visible = settings.Own == "" && settings.Style == "detayli" && store.Drawn("detayli/sade"); home.Text = Words.Say(brain.AtHome ? "Evinden çağır" : "Evine gönder"); clothes.Enabled = settings.Own == ""; FillCats(cats); show.Checked = settings.House; start.Checked = settings.WithWindows; quiet.Checked = settings.Quiet; breaks.Checked = settings.Breaks; soundOn.Checked = settings.Sound; day.Text = settings.SpecialDay != "" ? Words.Say("Özel gün") + ": " + settings.SpecialDay + "…" : Words.Say("Özel gün…"); day.Enabled = settings.Own == ""; fresh.Enabled = !updater.Busy; fresh.Image = updater.Available ? red : null; fresh.Text = updater.Busy ? Words.Say("Güncelleniyor…") : updater.Available ? Words.Say("Güncelle") + ", " + updater.Newest.ToString(3) + " " + Words.Say("hazır") : Words.Say("Güncelle"); }; return m;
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
        protected override void ExitThreadCore() { timer.Stop(); daily.Stop(); second.Stop(); own.Stop(); own.Dispose(); tray.Visible = false; tray.Dispose(); store.Close(); cat.Close(); house.Close(); base.ExitThreadCore(); }

        // ---- Windows ----
        static void Raise(Form f) { SetWindowPos(f.Handle, new IntPtr(-1), 0, 0, 0, 0, 0x13); }
        /// <summary>A film or a game that fills the screen is not to be disturbed.</summary>
        bool FullScreenAppInFront()
        {
            IntPtr w = GetForegroundWindow(); if (w == IntPtr.Zero) return false; var n = new StringBuilder(64); GetClassName(w, n, 64); string c = n.ToString(); if (c == "Progman" || c == "WorkerW" || c == "Shell_TrayWnd" || c == "XamlExplorerHostIslandWindow" || w == GetDesktopWindow()) return false;
            Rect r; if (!GetWindowRect(w, out r)) return false; Rectangle b = screen.Bounds; return r.Left <= b.Left && r.Top <= b.Top && r.Right >= b.Right && r.Bottom >= b.Bottom;
        }
        [StructLayout(LayoutKind.Sequential)] struct Rect { public int Left, Top, Right, Bottom; }
        [DllImport("kernel32.dll")] static extern bool GetSystemTimes(out long idle, out long kernel, out long user);
        [StructLayout(LayoutKind.Sequential)] struct LastInput { public uint Size, Time; }
        [DllImport("user32.dll")] static extern bool GetLastInputInfo(ref LastInput info);
        [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr w, IntPtr after, int x, int y, int cx, int cy, uint flags);
        [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
        [DllImport("user32.dll")] static extern IntPtr GetDesktopWindow();
        [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr w, StringBuilder name, int max);
        [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr w, out Rect r);
    }
}

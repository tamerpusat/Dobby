using System;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Security.Cryptography;

namespace Dobby
{
    public enum Posture { Stand, Sit, Loaf, Sleep, Home, Perched, Side, Warm }   // as Durus in ortak/beyin.h

    /// <summary>What a clip needs to be played. The sprite store knows it, the brain only asks.</summary>
    public interface IClipInfo { bool Has(string clip); int Frames(string clip); double Fps(string clip); bool Ready(string clip, int direction); }

    /// <summary>Decides what Dobby does next. The thinking is ortak/beyin.c, the same as on the Mac and on Linux, built as a small library that lies in this program.</summary>
    public sealed class Brain
    {
        const string Lib = "dobby_beyin";
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate int Count([MarshalAs(UnmanagedType.LPStr)] string clip);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate double Rate([MarshalAs(UnmanagedType.LPStr)] string clip);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)][return: MarshalAs(UnmanagedType.I1)] delegate bool Loaded([MarshalAs(UnmanagedType.LPStr)] string clip, int direction);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)][return: MarshalAs(UnmanagedType.I1)] delegate bool Drawn([MarshalAs(UnmanagedType.LPStr)] string clip);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate int Now();
        [StructLayout(LayoutKind.Sequential)] struct State { public double X, Y; public int Direction, Posture, Frame, Inside, Perched, Asleep; public IntPtr Clip; }
        enum Command { Greet, Pet, Treat, Sleep, Wake, Home, ComeOut, Attack, PickUp, Drop, Perch, Refresh, Warm, Bird, Break }   // the order in windows/kopru.c

        readonly IntPtr brain; readonly Count frames; readonly Rate fps; readonly Loaded ready; readonly Drawn has; readonly Now hour;   // kept here: the library calls them
        State state; IntPtr clipAt; string clip = "stand";
        public double Left, Right, Ground, Scale = .58, HouseDoorX; public bool HouseVisible = true, CanDrape = true;
        public double? CursorX, CursorY;
        public Func<int> Hour = () => DateTime.Now.Hour;

        public Brain(IClipInfo info, int seed)
        {
            Load();
            frames = c => info.Frames(c); fps = c => info.Fps(c); ready = (c, d) => info.Ready(c, d); has = c => info.Has(c); hour = () => Hour();
            brain = dobby_yeni((uint)seed, frames, fps, ready, hour, has); Read();
        }
        public double X { get { return state.X; } set { dobby_konum(brain, value, state.Y); Read(); } }
        public double Y { get { return state.Y; } set { dobby_konum(brain, state.X, value); Read(); } }
        public int Direction { get { return state.Direction; } }
        public Posture Posture { get { return (Posture)state.Posture; } }
        public string Clip { get { return clip; } }
        public int Frame { get { return state.Frame; } }
        public bool AtHome { get { return state.Inside != 0; } }
        public bool OnWindow { get { return state.Perched != 0; } }   // on the perch, or on the way up
        public bool Asleep { get { return state.Asleep != 0; } }

        // ---- what people do with him ----
        public void Greet() { Do(Command.Greet); }
        public void Pet() { Do(Command.Pet); }
        public void Treat() { Do(Command.Treat); }
        public void GoSleep() { Do(Command.Sleep); }
        public void Wake() { Do(Command.Wake); }
        public void GoHome() { Do(Command.Home); }
        public void ComeOut() { Do(Command.ComeOut); }
        public void Attack() { Do(Command.Attack); }
        public void PickUp() { Do(Command.PickUp); }
        public void Drop() { Do(Command.Drop); }
        public void Perch() { Do(Command.Perch); }
        /// <summary>The look changed: he stops what he can no longer show.</summary>
        public void Refresh() { Do(Command.Refresh); }
        /// <summary>Onto the warm device, or down from it.</summary>
        public void Warm() { Do(Command.Warm); }
        /// <summary>He watches the sparrow at the window (climbing up first).</summary>
        public void Bird() { Do(Command.Bird); }
        /// <summary>Time for a break: he comes to the middle and stretches.</summary>
        public void Break() { Do(Command.Break); }
        /// <summary>Counts work without a pause (idle and passed in seconds); true when he has just asked for a break.</summary>
        public bool Work(double idle, double passed) { Place(); bool asked = dobby_calisma(brain, idle, passed) != 0; Read(); return asked; }
        /// <summary>Do not disturb: he goes home and sleeps, and tells nothing.</summary>
        public void Quiet(bool on) { Place(); dobby_sessiz(brain, on ? 1 : 0); Read(); }
        /// <summary>1 the tests passed, 2 they failed, 3 the work is done.</summary>
        public void News(int what) { Place(); dobby_haber(brain, what); Read(); }
        /// <summary>The computer is busy: he looks for a warm place.</summary>
        public bool Busy { set { dobby_yogun(brain, value ? 1 : 0); } }

        public void Tick(double dt) { Place(); dobby_adim(brain, dt); Read(); }

        void Do(Command c) { Place(); dobby_komut(brain, (int)c); Read(); }
        void Place()
        {
            dobby_yer(brain, Left, Right, Ground, Scale, HouseDoorX, HouseVisible ? 1 : 0, CanDrape ? 1 : 0);
            dobby_fare(brain, CursorX.HasValue && CursorY.HasValue ? 1 : 0, CursorX.GetValueOrDefault(), CursorY.GetValueOrDefault());
        }
        void Read() { dobby_durum(brain, out state); if (state.Clip != clipAt) { clipAt = state.Clip; clip = Marshal.PtrToStringAnsi(clipAt); } }

        /// <summary>The library lies inside the program. It is written out once for each version, into a folder of its own: after an update the old Dobby may still hold the old one.</summary>
        static void Load()
        {
            if (Environment.OSVersion.Platform != PlatformID.Win32NT) return;   // a test with Mono: the library lies beside it
            var data = new MemoryStream(); using (Stream s = Assembly.GetExecutingAssembly().GetManifestResourceStream(Lib + ".dll")) s.CopyTo(data);
            byte[] now = data.ToArray(); string version; using (var sha = SHA256.Create()) version = BitConverter.ToString(sha.ComputeHash(now), 0, 6).Replace("-", "");
            string root = Path.GetDirectoryName(Cats.Root), folder = Path.Combine(root, "beyin-" + version), f = Path.Combine(folder, Lib + ".dll"); Directory.CreateDirectory(folder);
            if (!File.Exists(f) || !File.ReadAllBytes(f).SequenceEqual(now)) File.WriteAllBytes(f, now);
            if (LoadLibrary(f) == IntPtr.Zero) throw new DllNotFoundException(f);
            foreach (string other in Directory.GetDirectories(root, "beyin-*")) if (other != folder) Cats.Remove(other);   // those of earlier versions
        }
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] static extern IntPtr LoadLibrary(string file);
        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] static extern IntPtr dobby_yeni(uint seed, Count frames, Rate fps, Loaded ready, Now hour, Drawn has);
        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] static extern void dobby_yer(IntPtr b, double left, double right, double ground, double scale, double door, int house, int drape);
        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] static extern void dobby_konum(IntPtr b, double x, double y);
        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] static extern void dobby_fare(IntPtr b, int there, double x, double y);
        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] static extern void dobby_adim(IntPtr b, double seconds);
        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] static extern void dobby_komut(IntPtr b, int what);
        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] static extern void dobby_durum(IntPtr b, out State s);
        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] static extern void dobby_sessiz(IntPtr b, int on);
        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] static extern void dobby_haber(IntPtr b, int what);
        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] static extern void dobby_yogun(IntPtr b, int on);
        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] static extern int dobby_calisma(IntPtr b, double idle, double passed);
    }
}

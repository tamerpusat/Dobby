using System;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Threading;
using System.Windows.Forms;

[assembly: AssemblyTitle("Dobby")]
[assembly: AssemblyDescription("Masaüstünde yaşayan Dobby")]

namespace Dobby
{
    static class Program
    {
        [STAThread]
        static void Main(string[] args)
        {
            bool first; using (var one = new Mutex(true, "Dobby.Masaustu", out first))
            {
                if (!first && args.Length > 0 && args[0] == "--guncellendi") try { first = one.WaitOne(10000); } catch (AbandonedMutexException) { first = true; }   // the old one is just leaving
                if (!first) return;   // there is only one Dobby
                SetProcessDPIAware(); Application.EnableVisualStyles(); Application.SetCompatibleTextRenderingDefault(false); Application.Run(new Companion());
            }
        }
        [DllImport("user32.dll")] static extern bool SetProcessDPIAware();
    }
}

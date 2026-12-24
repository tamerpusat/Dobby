using System;
using System.IO;
using System.Text;

namespace Dobby
{
    /// <summary>Unpacks the archive with the frames of the extra realistic look. GNU tar and ustar: a 512 byte header, then
    /// the data in 512 byte blocks. Only files and folders, and only inside the target folder.</summary>
    public static class Tar
    {
        public static void Extract(string tar, string target)
        {
            var header = new byte[512]; var buffer = new byte[65536];
            using (var f = File.OpenRead(tar))
                while (Fill(f, header) && header[0] != 0)
                {
                    string name = Text(header, 0, 100);
                    if (Text(header, 257, 6) == "ustar" && header[262] == 0 && header[345] != 0) name = Text(header, 345, 155) + "/" + name;   // POSIX: a long folder comes apart
                    long size = Convert.ToInt64(Text(header, 124, 12).Trim(), 8); char type = (char)header[156];
                    if (name.Contains("..") || Path.IsPathRooted(name) || size < 0) throw new IOException("bad entry in the archive: " + name);
                    string path = Path.Combine(target, name.Replace('/', Path.DirectorySeparatorChar));
                    Stream o = null; if (type == '0' || type == '\0') { Directory.CreateDirectory(Path.GetDirectoryName(path)); o = File.Create(path); } else if (type == '5') Directory.CreateDirectory(path);
                    using (o)
                        for (long left = size; left > 0;)
                        {
                            int n = f.Read(buffer, 0, (int)Math.Min(left, buffer.Length)); if (n <= 0) throw new EndOfStreamException();
                            if (o != null) o.Write(buffer, 0, n); left -= n;
                        }
                    f.Seek((512 - size % 512) % 512, SeekOrigin.Current);
                }
        }
        static bool Fill(Stream f, byte[] block) { int done = 0; while (done < block.Length) { int n = f.Read(block, done, block.Length - done); if (n <= 0) return false; done += n; } return true; }
        static string Text(byte[] b, int at, int length) { int end = at; while (end < at + length && b[end] != 0) end++; return Encoding.UTF8.GetString(b, at, end - at); }
    }
}

// limit-windows <pid> <GB> <GB for compilers> <their names, a pattern>: limit.pl's part on Windows, where Git Bash can
// neither end all that a command started nor tell how large it is. It puts the process, which waits meanwhile, and all it
// starts from then on into a job of Windows', and says "ready". A program in it that is too large ends them all, after a
// line "large <MB> <name>". So does the end of its input, unless something came before it: limit.pl went, or wants it so.
// A program without a window Windows lets run slowly, on its saving cores: three times as long, and no figure of a bench would
// hold. So each one in the job runs as fast as one whose window is in front, but with VELVET_FULL_SPEED=0.
// limit.pl builds it once, with the compiler that every Windows has: C# 5.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Text.RegularExpressions;
using System.Threading;

static class Limit {
  [DllImport("kernel32")] static extern IntPtr CreateJobObjectW(IntPtr security, IntPtr name);
  [DllImport("kernel32")] static extern bool AssignProcessToJobObject(IntPtr job, IntPtr process);
  [DllImport("kernel32")] static extern bool TerminateJobObject(IntPtr job, uint code);
  [DllImport("kernel32")] static extern bool QueryInformationJobObject(IntPtr job, int what, IntPtr into, int size, IntPtr given);

  [StructLayout(LayoutKind.Sequential)] struct Throttling { public uint Version, Control, State; }
  [DllImport("kernel32")] static extern bool SetProcessInformation(IntPtr process, int what, ref Throttling state, int size);

  [DllImport("kernel32")] static extern IntPtr GetStdHandle(int which);
  [DllImport("kernel32")] static extern bool ReadFile(IntPtr from, byte[] into, int most, out int got, IntPtr overlapped);

  static IntPtr job;

  // JOBOBJECT_BASIC_PROCESS_ID_LIST: how many there are, how many are told, and those.
  static List<int> Inside() {
    const int Most = 4096;
    int size = 8 + Most * IntPtr.Size;
    IntPtr list = Marshal.AllocHGlobal(size);
    var ids = new List<int>();
    if (QueryInformationJobObject(job, 3, list, size, IntPtr.Zero)) {
      int n = Marshal.ReadInt32(list, 4);
      for (int i = 0; i < n; i++) ids.Add((int)Marshal.ReadIntPtr(list, 8 + i * IntPtr.Size));
    }
    Marshal.FreeHGlobal(list);
    return ids;
  }

  static void Say(string line) {
    Console.Out.Write(line + "\n");
    Console.Out.Flush();
  }

  static int Main(string[] args) {
    var culture = System.Globalization.CultureInfo.InvariantCulture;
    double most = double.Parse(args[1], culture), compilers = double.Parse(args[2], culture);
    var compiler = new Regex("^(?:" + args[3] + ")$");
    job = CreateJobObjectW(IntPtr.Zero, IntPtr.Zero);
    using (var p = Process.GetProcessById(int.Parse(args[0])))
      if (!AssignProcessToJobObject(job, p.Handle)) return 1;
    Say("ready");
    new Thread(() => Look(most, compilers, compiler)) { IsBackground = true }.Start();
    // Not by Console.In, which never wakes again once it waits for one of Git Bash's pipes.
    var input = new byte[16];
    int got;
    if (!ReadFile(GetStdHandle(-10), input, input.Length, out got, IntPtr.Zero) || got == 0) TerminateJobObject(job, 124);
    return 0;
  }

  // ProcessPowerThrottling, of which its speed is the first: this program says itself what it wants, and it wants none.
  static void Unthrottle(Process p) {
    var none = new Throttling { Version = 1, Control = 1, State = 0 };
    SetProcessInformation(p.Handle, 4, ref none, Marshal.SizeOf(none));
  }

  static void Look(double most, double compilers, Regex compiler) {
    var told = new HashSet<int>();
    bool full = Environment.GetEnvironmentVariable("VELVET_FULL_SPEED") != "0";
    for (;; Thread.Sleep(500)) {
      var inside = Inside();
      told.IntersectWith(inside);
      foreach (int id in inside) {
        try {
          using (var p = Process.GetProcessById(id)) {
            if (told.Add(id) && full) Unthrottle(p);
            double gb = p.WorkingSet64 / 1073741824.0;
            if (gb < (compiler.IsMatch(p.ProcessName) ? compilers : most)) continue;
            Say("large " + (p.WorkingSet64 >> 20) + " " + p.ProcessName);
            TerminateJobObject(job, 125);
            return;
          }
        } catch (ArgumentException) { // it ended meanwhile
        } catch (InvalidOperationException) {
        } catch (System.ComponentModel.Win32Exception) {
        }
      }
    }
  }
}

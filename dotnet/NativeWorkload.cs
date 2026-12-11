using System.Reflection;
using System.Runtime.InteropServices;
namespace Lab4Benchmarks;

public static class NativeWorkload
{
    public static readonly string[] Names = ["mutex", "semaphore", "barrier", "spinlock", "spinwait", "monitor"];
    static NativeWorkload()
    {
        NativeLibrary.SetDllImportResolver(typeof(NativeWorkload).Assembly, Resolve);
    }
    private static IntPtr Resolve(string name, Assembly assembly, DllImportSearchPath? path)
    {
        if (name != "lab4sync") return IntPtr.Zero;
        var file = Environment.GetEnvironmentVariable("LAB4_NATIVE_PATH");
        if (string.IsNullOrWhiteSpace(file))
            throw new InvalidOperationException("Set LAB4_NATIVE_PATH to the absolute path of build/liblab4sync.so; or use make stopwatch/benchmark.");
        return NativeLibrary.Load(file);
    }
    [DllImport("lab4sync", EntryPoint = "lab4_sync_workload", CallingConvention = CallingConvention.Cdecl)]
    private static extern long RunNative(int mode, int threads, int iterations);
    public static long Run(int mode, int threads, int iterations)
    {
        long result = RunNative(mode, threads, iterations);
        if (result < 0) throw new InvalidOperationException("Native workload failed");
        return result;
    }
    public static long Expected(int threads, int iterations)
    {
        long sum = 0;
        for (int id = 0; id < threads; ++id)
            for (int step = 0; step < iterations; ++step) sum += 33 + (id * 17L + step) % 94;
        return sum;
    }
}

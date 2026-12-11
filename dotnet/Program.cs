using System.Diagnostics;
using System.Globalization;
using BenchmarkDotNet.Running;
namespace Lab4Benchmarks;

public static class Program
{
    public static int Main(string[] args)
    {
        CultureInfo.CurrentCulture = CultureInfo.InvariantCulture;
        try
        {
            string mode = args.Length == 0 ? "stopwatch" : args[0];
            if (mode == "benchmark")
            {
                BenchmarkSwitcher.FromAssembly(typeof(Program).Assembly).Run(args.Skip(1).ToArray());
                return 0;
            }
            if (mode == "test")
            {
                int checks = 0;
                foreach (int threads in new[] { 1, 2, 4 })
                    for (int primitive = 0; primitive < 6; ++primitive)
                    {
                        if (NativeWorkload.Run(primitive, threads, 257) != NativeWorkload.Expected(threads, 257))
                            throw new InvalidOperationException("Native checksum differs");
                        ++checks;
                    }
                Console.WriteLine($"Interop checks passed: {checks}"); return 0;
            }
            if (mode != "stopwatch") throw new ArgumentException("Use stopwatch, benchmark or test");
            const int iterations = 1000, repeats = 7;
            Console.WriteLine("Stopwatch: native C++ workload, no console I/O inside measured code");
            Console.WriteLine("mode threads iterations mean_ms checksum");
            foreach (int threads in new[] { 2, 4 })
            {
                long expected = NativeWorkload.Expected(threads, iterations);
                for (int primitive = 0; primitive < 6; ++primitive)
                {
                    NativeWorkload.Run(primitive, threads, iterations);
                    double total = 0;
                    for (int repeat = 0; repeat < repeats; ++repeat)
                    {
                        var timer = Stopwatch.StartNew();
                        long checksum = NativeWorkload.Run(primitive, threads, iterations);
                        timer.Stop(); total += timer.Elapsed.TotalMilliseconds;
                        if (checksum != expected) throw new InvalidOperationException("Checksum differs");
                    }
                    Console.WriteLine($"{NativeWorkload.Names[primitive],-10} {threads} {iterations} {total / repeats:F3} {expected}");
                }
            }
            return 0;
        }
        catch (Exception error) { Console.Error.WriteLine($"ERROR: {error.Message}"); return 1; }
    }
}

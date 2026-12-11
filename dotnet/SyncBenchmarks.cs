using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Jobs;
namespace Lab4Benchmarks;

[SimpleJob(RuntimeMoniker.Net80, launchCount: 1, warmupCount: 1, iterationCount: 3)]
[MemoryDiagnoser]
public class SyncBenchmarks
{
    [Params(2, 4)]
    public int Threads { get; set; }
    [Params(1000)]
    public int Iterations { get; set; }
    [GlobalSetup]
    public void Validate()
    {
        long expected = NativeWorkload.Expected(Threads, Iterations);
        for (int mode = 0; mode < 6; ++mode)
            if (NativeWorkload.Run(mode, Threads, Iterations) != expected)
                throw new InvalidOperationException("Checksum mismatch");
    }
    [Benchmark(Baseline = true)]
    public long Mutex() => NativeWorkload.Run(0, Threads, Iterations);
    [Benchmark]
    public long Semaphore() => NativeWorkload.Run(1, Threads, Iterations);
    [Benchmark]
    public long Barrier() => NativeWorkload.Run(2, Threads, Iterations);
    [Benchmark]
    public long SpinLock() => NativeWorkload.Run(3, Threads, Iterations);
    [Benchmark]
    public long SpinWait() => NativeWorkload.Run(4, Threads, Iterations);
    [Benchmark]
    public long Monitor() => NativeWorkload.Run(5, Threads, Iterations);
}

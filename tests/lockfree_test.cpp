// Threaded stress test for GlueMaid's lock-free audio->UI communication.
// Build: g++ -std=c++20 -O2 -pthread tests/lockfree_test.cpp -o /tmp/lockfree_test
// Verifies: triple-buffer frames are never torn (all fields agree with the
// sequence number), sequences only move forward, the SPSC ring delivers
// every item in order with no loss or duplication, a full ring drops the
// new item without disturbing queued items, indices wrap cleanly, and a
// stale triple-buffer frame is never re-delivered. The whole suite runs
// under a watchdog so a deadlock fails the test instead of hanging CI.
// CI also builds and runs this file under ThreadSanitizer.
#include "../GlueMaidJUCE/Source/LockFree.h"
#include <cassert>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <thread>

struct Frame
{
    float grDb = 0, inRms = 0, outRms = 0, crest = 0;
    std::uint64_t sequence = 0;
};

static void runTests()
{
    // --- Triple buffer: writer laps reader freely, frames never torn ---
    {
        gluemaid::TripleBuffer<Frame> tb;
        constexpr std::uint64_t kFrames = 2'000'000;
        std::thread writer ([&] {
            for (std::uint64_t i = 1; i <= kFrames; ++i)
            {
                auto& f = tb.writeSlot();
                f.sequence = i;
                f.grDb = (float) i;
                f.inRms = (float) i * 2.0f;
                f.outRms = (float) i * 3.0f;
                f.crest = (float) i * 4.0f;
                tb.publish();
            }
        });
        std::uint64_t last = 0, seen = 0;
        Frame f;
        while (last < kFrames)
        {
            if (tb.acquire (f))
            {
                assert (f.sequence > last);
                assert (f.grDb == (float) f.sequence);
                assert (f.inRms == (float) f.sequence * 2.0f);
                assert (f.outRms == (float) f.sequence * 3.0f);
                assert (f.crest == (float) f.sequence * 4.0f);
                last = f.sequence;
                ++seen;
            }
        }
        writer.join();
        std::printf ("triple-buffer OK: %llu coherent frames read of %llu published\n",
                     (unsigned long long) seen, (unsigned long long) kFrames);
    }

    // --- SPSC ring: in-order, lossless when consumer keeps up ---
    {
        gluemaid::SpscRing<std::uint64_t, 1024> ring;
        constexpr std::uint64_t kItems = 5'000'000;
        std::thread producer ([&] {
            for (std::uint64_t i = 0; i < kItems;)
                if (ring.push (i))
                    ++i;
        });
        std::uint64_t expect = 0, v = 0;
        while (expect < kItems)
        {
            if (ring.pop (v))
            {
                assert (v == expect);
                ++expect;
            }
        }
        producer.join();
        std::printf ("spsc-ring OK: %llu items in order, none lost\n",
                     (unsigned long long) kItems);
    }

    // --- SPSC ring: drop-on-full, queued items undisturbed ---
    {
        gluemaid::SpscRing<std::uint64_t, 8> ring;
        for (std::uint64_t i = 0; i < 8; ++i)
            assert (ring.push (i));
        // Full: the new item is dropped, never overwriting queued data.
        assert (! ring.push (99));
        assert (! ring.push (100));
        std::uint64_t v = 0;
        for (std::uint64_t i = 0; i < 8; ++i)
        {
            assert (ring.pop (v));
            assert (v == i);
        }
        assert (! ring.pop (v)); // empty
        std::printf ("spsc-ring drop-on-full OK\n");
    }

    // --- SPSC ring: wrap-around over many cycles ---
    {
        gluemaid::SpscRing<std::uint64_t, 8> ring;
        std::uint64_t nextIn = 0, nextOut = 0, v = 0;
        // Interleaved push/pop with a varying occupancy walks head
        // and tail around the 8 slots thousands of times; order and
        // values must survive every wrap.
        for (int cycle = 0; cycle < 20000; ++cycle)
        {
            const int burst = 1 + (cycle % 8);
            for (int i = 0; i < burst; ++i)
                if (ring.push (nextIn))
                    ++nextIn;
            for (int i = 0; i < burst; ++i)
                if (ring.pop (v))
                {
                    assert (v == nextOut);
                    ++nextOut;
                }
        }
        while (ring.pop (v))
        {
            assert (v == nextOut);
            ++nextOut;
        }
        assert (nextOut == nextIn);
        assert (nextIn > 8 * 1000); // genuinely wrapped, many times
        std::printf ("spsc-ring wrap OK: %llu items across wraps\n",
                     (unsigned long long) nextIn);
    }

    // --- Triple buffer: stale frames are never re-delivered ---
    {
        gluemaid::TripleBuffer<Frame> tb;
        Frame f;
        assert (! tb.acquire (f)); // nothing published yet
        auto publishSeq = [&tb] (std::uint64_t seq) {
            auto& slot = tb.writeSlot();
            slot.sequence = seq;
            slot.grDb = (float) seq;
            slot.inRms = (float) seq * 2.0f;
            slot.outRms = (float) seq * 3.0f;
            slot.crest = (float) seq * 4.0f;
            tb.publish();
        };
        publishSeq (1);
        assert (tb.acquire (f) && f.sequence == 1);
        assert (! tb.acquire (f)); // stale: same frame not delivered twice
        // Writer laps the reader: only the newest frame is delivered,
        // never an older queued one.
        publishSeq (2);
        publishSeq (3);
        publishSeq (4);
        assert (tb.acquire (f) && f.sequence == 4);
        assert (! tb.acquire (f));
        std::printf ("triple-buffer stale-frame OK\n");
    }

    std::printf ("ALL LOCK-FREE TESTS PASS\n");
}

int main()
{
    // Watchdog: if any threaded section deadlocks, fail loudly
    // within the deadline instead of hanging the CI job.
    std::mutex mutex;
    std::condition_variable done;
    bool finished = false;
    std::thread worker ([&] {
        runTests();
        {
            std::lock_guard<std::mutex> lock (mutex);
            finished = true;
        }
        done.notify_one();
    });
    {
        std::unique_lock<std::mutex> lock (mutex);
        if (! done.wait_for (lock, std::chrono::seconds (120),
                             [&] { return finished; }))
        {
            std::fprintf (stderr,
                          "FAIL: lock-free tests exceeded the 120 s watchdog\n");
            std::_Exit (1);
        }
    }
    worker.join();
    return 0;
}

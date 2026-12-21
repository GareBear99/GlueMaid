// Threaded stress test for GlueMaid's lock-free audio->UI communication.
// Build: g++ -std=c++20 -O2 -pthread tests/lockfree_test.cpp -o /tmp/lockfree_test
// Verifies: triple-buffer frames are never torn (all fields agree with the
// sequence number), sequences only move forward, and the SPSC ring delivers
// every item in order with no loss or duplication.
#include "../GlueMaidJUCE/Source/LockFree.h"
#include <cassert>
#include <cstdio>
#include <thread>

struct Frame
{
    float grDb = 0, inRms = 0, outRms = 0, crest = 0;
    std::uint64_t sequence = 0;
};

int main()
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

    std::printf ("ALL LOCK-FREE TESTS PASS\n");
    return 0;
}

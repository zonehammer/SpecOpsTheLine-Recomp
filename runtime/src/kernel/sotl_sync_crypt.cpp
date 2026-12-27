// Imports first needed by Spec Ops: The Line: reader / writer locks, kernel APCs,
// and hashes worked out in steps. Layouts as in Xenia's kernel.
#include "kernel.h"
#include "objects.h"
#include "threads.h"

#include <algorithm>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <unordered_map>

using namespace sotl;

// ---------------------------------------------------------------------------
// ERWLOCK (0x38 bytes): lock count (-1 = free), waiting writers, waiting readers, readers
// inside, then an event and a semaphore. The waiting is done by the host; the counts are
// kept in the guest's structure too, for anything that reads them.
// ---------------------------------------------------------------------------
namespace
{
    struct RwLock
    {
        std::mutex m;
        std::condition_variable cv;
        int readers = 0, writersWaiting = 0;
        bool writer = false;
    };
    std::mutex s_rwLock;
    std::unordered_map<uint32_t, std::shared_ptr<RwLock>> s_rw;

    std::shared_ptr<RwLock> RwFor(uint32_t p, bool renew = false)
    {
        std::lock_guard lock(s_rwLock);
        auto& r = s_rw[p];
        if (!r || renew)
            r = std::make_shared<RwLock>();
        return r;
    }
    void Mirror(uint32_t p, const RwLock& l)
    {
        St32(p + 0x0, l.writer ? 0 : uint32_t(l.readers - 1));
        St32(p + 0x4, uint32_t(l.writersWaiting));
        St32(p + 0xC, uint32_t(l.readers));
    }
}

GUEST_IMPORT(ExInitializeReadWriteLock)
{
    uint32_t p = Arg(ctx, 0);
    Zero(p, 0x38);
    Mirror(p, *RwFor(p, true));
}

GUEST_IMPORT(ExAcquireReadWriteLockExclusive)
{
    uint32_t p = Arg(ctx, 0);
    auto l = RwFor(p);
    std::unique_lock lock(l->m);
    if (l->writer || l->readers)
    {
        WaitScope ws("write lock");
        l->writersWaiting++;
        l->cv.wait(lock, [&] { return !l->writer && !l->readers; });
        l->writersWaiting--;
    }
    l->writer = true;
    Mirror(p, *l);
}

GUEST_IMPORT(ExAcquireReadWriteLockShared)
{
    uint32_t p = Arg(ctx, 0);
    auto l = RwFor(p);
    std::unique_lock lock(l->m);
    if (l->writer || l->writersWaiting)
    {
        WaitScope ws("read lock");
        l->cv.wait(lock, [&] { return !l->writer && !l->writersWaiting; });
    }
    l->readers++;
    Mirror(p, *l);
}

GUEST_IMPORT(ExReleaseReadWriteLock)
{
    uint32_t p = Arg(ctx, 0);
    auto l = RwFor(p);
    {
        std::lock_guard lock(l->m);
        if (l->writer)
            l->writer = false;
        else if (l->readers)
            l->readers--;
        Mirror(p, *l);
    }
    l->cv.notify_all();
}

// ---------------------------------------------------------------------------
// KAPC: type, mode, queued flag, thread, list entry, kernel / rundown / normal routine,
// context, two arguments. Only the normal routine is run, as for NtQueueApcThread.
// ---------------------------------------------------------------------------
GUEST_IMPORT(KeInitializeApc)
{
    uint32_t a = Arg(ctx, 0);
    Zero(a, 0x28);
    St8(a + 0x00, 18);   // ApcObject
    St8(a + 0x02, uint8_t(Arg(ctx, 5)));
    St32(a + 0x04, Arg(ctx, 1));
    St32(a + 0x10, Arg(ctx, 2));
    St32(a + 0x14, Arg(ctx, 3));
    St32(a + 0x18, Arg(ctx, 4));
    St32(a + 0x1C, Arg(ctx, 4) ? Arg(ctx, 6) : 0);
}

// KeInsertQueueApc(apc, arg1, arg2, priority_increment) -> queued
GUEST_IMPORT(KeInsertQueueApc)
{
    uint32_t a = Arg(ctx, 0);
    auto t = ThreadFromGuest(Ld32(a + 0x04));
    static bool logged = false;
    if (!logged)
    {
        logged = true;
        Log("KeInsertQueueApc: thread %08X, kernel routine %08X, normal routine %08X", Ld32(a + 4), Ld32(a + 0x10), Ld32(a + 0x18));
    }
    if (!t || !Ld32(a + 0x18))
        return Ret(ctx, 0);
    St32(a + 0x20, Arg(ctx, 1));
    St32(a + 0x24, Arg(ctx, 2));
    {
        std::lock_guard lock(DispatchLock());
        if (t->exited)
            return Ret(ctx, 0);
        t->apcs.push_back({ Ld32(a + 0x18), Ld32(a + 0x1C), Arg(ctx, 1), Arg(ctx, 2) });
    }
    DispatchNotify(t.get());
    Ret(ctx, 1);
}

// ---------------------------------------------------------------------------
// Hashes in steps. State: byte count, the hash words, a 64-byte buffer.
// SHA-1 keeps its words big-endian (native), MD5 as the console's code has them: the
// digest's bytes are the words stored little-endian.
// ---------------------------------------------------------------------------
namespace
{
    uint32_t Rol(uint32_t v, int n) { return v << n | v >> (32 - n); }

    void ShaBlock(uint32_t* h, const uint8_t* p)
    {
        uint32_t w[80];
        for (int i = 0; i < 16; i++)
            w[i] = uint32_t(p[i * 4]) << 24 | p[i * 4 + 1] << 16 | p[i * 4 + 2] << 8 | p[i * 4 + 3];
        for (int i = 16; i < 80; i++)
            w[i] = Rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; i++)
        {
            uint32_t f, k;
            if (i < 20) f = (b & c) | (~b & d), k = 0x5A827999;
            else if (i < 40) f = b ^ c ^ d, k = 0x6ED9EBA1;
            else if (i < 60) f = (b & c) | (b & d) | (c & d), k = 0x8F1BBCDC;
            else f = b ^ c ^ d, k = 0xCA62C1D6;
            uint32_t t = Rol(a, 5) + f + e + k + w[i];
            e = d, d = c, c = Rol(b, 30), b = a, a = t;
        }
        h[0] += a, h[1] += b, h[2] += c, h[3] += d, h[4] += e;
    }

    void Md5Block(uint32_t* h, const uint8_t* p)
    {
        static const uint8_t kShift[16] = { 7, 12, 17, 22, 5, 9, 14, 20, 4, 11, 16, 23, 6, 10, 15, 21 };
        static const uint32_t kSin[64] = {
            0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
            0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
            0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
            0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
            0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
            0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
            0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
            0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391 };
        uint32_t m[16];
        for (int i = 0; i < 16; i++)
            m[i] = p[i * 4] | p[i * 4 + 1] << 8 | p[i * 4 + 2] << 16 | uint32_t(p[i * 4 + 3]) << 24;
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3];
        for (int i = 0; i < 64; i++)
        {
            uint32_t f;
            int g;
            if (i < 16) f = (b & c) | (~b & d), g = i;
            else if (i < 32) f = (d & b) | (~d & c), g = (5 * i + 1) & 15;
            else if (i < 48) f = b ^ c ^ d, g = (3 * i + 5) & 15;
            else f = c ^ (b | ~d), g = (7 * i) & 15;
            uint32_t t = b + Rol(a + f + kSin[i] + m[g], kShift[i / 16 * 4 + (i & 3)]);
            a = d, d = c, c = b, b = t;
        }
        h[0] += a, h[1] += b, h[2] += c, h[3] += d;
    }

    template<int kWords, void (*Block)(uint32_t*, const uint8_t*)>
    void HashUpdate(uint32_t state, const uint8_t* in, uint32_t n)
    {
        uint32_t h[kWords], count = Ld32(state);
        for (int i = 0; i < kWords; i++)
            h[i] = Ld32(state + 4 + i * 4);
        uint8_t* buffer = reinterpret_cast<uint8_t*>(HostPtr(state + 4 + kWords * 4));
        uint32_t used = count & 63;
        St32(state, count + n);
        while (n)
        {
            uint32_t take = std::min(64 - used, n);
            std::memcpy(buffer + used, in, take);
            used += take, in += take, n -= take;
            if (used == 64)
                Block(h, buffer), used = 0;
        }
        for (int i = 0; i < kWords; i++)
            St32(state + 4 + i * 4, h[i]);
    }

    template<int kWords, void (*Block)(uint32_t*, const uint8_t*), bool kBig>
    void HashFinal(uint32_t state, uint32_t out, uint32_t outSize)
    {
        uint64_t bits = uint64_t(Ld32(state)) * 8;
        uint8_t pad[72] = { 0x80 };
        uint32_t used = Ld32(state) & 63, n = (used < 56 ? 56 : 120) - used;
        for (int i = 0; i < 8; i++)
            pad[n + i] = uint8_t(bits >> (kBig ? 56 - i * 8 : i * 8));
        HashUpdate<kWords, Block>(state, pad, n + 8);
        uint8_t digest[kWords * 4];
        for (int i = 0; i < kWords * 4; i++)
            digest[i] = uint8_t(Ld32(state + 4 + (i & ~3)) >> (kBig ? 24 - (i & 3) * 8 : (i & 3) * 8));
        if (out)
            std::memcpy(HostPtr(out), digest, std::min<uint32_t>(outSize, sizeof(digest)));
    }

    void HashInit(uint32_t state, int words)
    {
        static const uint32_t kStart[5] = { 0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0 };
        Zero(state, 4 + words * 4 + 64);
        for (int i = 0; i < words; i++)
            St32(state + 4 + i * 4, kStart[i]);
    }
    const uint8_t* In(uint32_t p) { return reinterpret_cast<const uint8_t*>(HostPtr(p)); }
}

GUEST_IMPORT(XeCryptShaInit) { HashInit(Arg(ctx, 0), 5); }
GUEST_IMPORT(XeCryptShaUpdate) { HashUpdate<5, ShaBlock>(Arg(ctx, 0), In(Arg(ctx, 1)), Arg(ctx, 2)); }
GUEST_IMPORT(XeCryptShaFinal) { HashFinal<5, ShaBlock, true>(Arg(ctx, 0), Arg(ctx, 1), Arg(ctx, 2)); }
GUEST_IMPORT(XeCryptMd5Init) { HashInit(Arg(ctx, 0), 4); }
GUEST_IMPORT(XeCryptMd5Update) { HashUpdate<4, Md5Block>(Arg(ctx, 0), In(Arg(ctx, 1)), Arg(ctx, 2)); }
GUEST_IMPORT(XeCryptMd5Final) { HashFinal<4, Md5Block, false>(Arg(ctx, 0), Arg(ctx, 1), Arg(ctx, 2)); }

// RtlComputeCrc32(seed, buffer, length)
GUEST_IMPORT(RtlComputeCrc32)
{
    uint32_t crc = ~Arg(ctx, 0);
    const uint8_t* p = In(Arg(ctx, 1));
    for (uint32_t i = 0, n = Arg(ctx, 2); i < n; i++)
    {
        crc ^= p[i];
        for (int b = 0; b < 8; b++)
            crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320u : 0);
    }
    Ret(ctx, ~crc);
}

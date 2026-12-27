// A small zlib of our own (gameart.h): reads a stream, and writes one. Plain
// C++17. Written for our Blades of Time recomp, where a stream had to have the size asked for.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <queue>
#include <vector>

namespace sotl::zip
{
    using Bytes = std::vector<uint8_t>;

    inline constexpr uint16_t kLenBase[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
    inline constexpr uint8_t kLenBits[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    inline constexpr uint16_t kDistBase[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    inline constexpr uint8_t kDistBits[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
    inline constexpr uint8_t kOrder[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };

    // ---- Reading ----
    // At most `limit` bytes out; `used` is how long the stream was. False if it isn't one.
    inline bool Inflate(const uint8_t* in, size_t size, Bytes& out, size_t limit, size_t* used = nullptr)
    {
        out.clear();
        if (size < 6 || (in[0] & 15) != 8 || (in[0] << 8 | in[1]) % 31 || in[1] & 32)
            return false;
        size_t at = 2;
        uint64_t hold = 0;
        int have = 0;
        bool bad = false;
        auto bits = [&](int n) {
            while (have < n)
            {
                if (at >= size)
                {
                    bad = true;
                    return 0u;
                }
                hold |= uint64_t(in[at++]) << have, have += 8;
            }
            const uint32_t v = uint32_t(hold & ((1ull << n) - 1));
            hold >>= n, have -= n;
            return v;
        };
        struct Table
        {
            std::array<uint16_t, 16> count{};
            std::array<uint16_t, 320> symbol{};
            void Set(const uint8_t* len, int n)
            {
                count.fill(0);
                for (int i = 0; i < n; i++)
                    count[len[i]]++;
                count[0] = 0;
                std::array<uint16_t, 17> from{};
                for (int l = 1; l < 16; l++)
                    from[size_t(l) + 1] = uint16_t(from[size_t(l)] + count[size_t(l)]);
                for (int i = 0; i < n; i++)
                    if (len[i])
                        symbol[from[len[i]]++] = uint16_t(i);
            }
        };
        auto decode = [&](const Table& t) {
            int code = 0, first = 0, index = 0;
            for (int l = 1; l < 16 && !bad; l++)
            {
                code |= int(bits(1));
                const int n = t.count[size_t(l)];
                if (code - n < first)
                    return int(t.symbol[size_t(index + code - first)]);
                index += n, first = (first + n) << 1, code <<= 1;
            }
            bad = true;
            return 256;
        };
        for (bool last = false; !last && !bad;)
        {
            last = bits(1) != 0;
            const uint32_t kind = bits(2);
            if (kind == 3)
                return false;
            if (kind == 0)
            {
                hold >>= have & 7, have -= have & 7;
                const uint32_t n = bits(16), inverse = bits(16);
                if (bad || (n ^ inverse) != 0xFFFF || out.size() + n > limit)
                    return false;
                for (uint32_t i = 0; i < n && !bad; i++)
                    out.push_back(uint8_t(bits(8)));
                continue;
            }
            Table lit, dist;
            uint8_t len[320] = {};
            if (kind == 1)
            {
                for (int i = 0; i < 288; i++)
                    len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
                lit.Set(len, 288);
                std::fill(len, len + 30, uint8_t(5));
                dist.Set(len, 30);
            }
            else
            {
                const int nl = int(bits(5)) + 257, nd = int(bits(5)) + 1, nc = int(bits(4)) + 4;
                uint8_t cl[19] = {};
                for (int i = 0; i < nc; i++)
                    cl[kOrder[i]] = uint8_t(bits(3));
                if (bad || nl > 286 || nd > 30)
                    return false;
                Table c;
                c.Set(cl, 19);
                for (int i = 0; i < nl + nd && !bad;)
                {
                    const int s = decode(c);
                    if (s < 16)
                        len[i++] = uint8_t(s);
                    else
                    {
                        const uint8_t v = s == 16 && i ? len[i - 1] : uint8_t(0);
                        int n = s == 16 ? 3 + int(bits(2)) : s == 17 ? 3 + int(bits(3)) : 11 + int(bits(7));
                        if (i + n > nl + nd)
                            return false;
                        while (n--)
                            len[i++] = v;
                    }
                }
                lit.Set(len, nl);
                dist.Set(len + nl, nd);
            }
            while (!bad)
            {
                const int s = decode(lit);
                if (s == 256)
                    break;
                if (s < 256)
                {
                    if (out.size() >= limit)
                        return false;
                    out.push_back(uint8_t(s));
                    continue;
                }
                if (s > 285)
                    return false;
                const size_t n = kLenBase[s - 257] + bits(kLenBits[s - 257]);
                const int d = decode(dist);
                if (bad || d > 29)
                    return false;
                const size_t back = kDistBase[d] + bits(kDistBits[d]);
                if (back > out.size() || out.size() + n > limit)
                    return false;
                for (size_t i = 0; i < n; i++)
                    out.push_back(out[out.size() - back]);
            }
        }
        if (bad)
            return false;
        if (used)
            *used = std::min(size, at - size_t(have / 8) + 4);   // and the checksum
        return true;
    }

    // ---- Writing ----
    struct Writer
    {
        Bytes out;
        uint64_t hold = 0;
        int have = 0;
        void Bits(uint32_t v, int n)
        {
            hold |= uint64_t(v) << have, have += n;
            while (have >= 8)
                out.push_back(uint8_t(hold)), hold >>= 8, have -= 8;
        }
        void Align()
        {
            if (have)
                out.push_back(uint8_t(hold)), hold = 0, have = 0;
        }
    };
    // Code lengths of at most `top` bits.
    inline void Lengths(std::vector<uint32_t> freq, int top, uint8_t* len)
    {
        const int n = int(freq.size());
        for (;;)
        {
            std::fill(len, len + n, uint8_t(0));
            using Item = std::pair<uint64_t, int>;
            std::priority_queue<Item, std::vector<Item>, std::greater<Item>> heap;
            std::vector<int> parent(size_t(n) * 2, -1);
            for (int i = 0; i < n; i++)
                if (freq[size_t(i)])
                    heap.push({ freq[size_t(i)], i });
            if (heap.size() == 1)
            {
                len[heap.top().second] = 1;
                return;
            }
            int next = n;
            while (heap.size() > 1)
            {
                const Item a = heap.top();
                heap.pop();
                const Item b = heap.top();
                heap.pop();
                parent[size_t(a.second)] = parent[size_t(b.second)] = next;
                heap.push({ a.first + b.first, next++ });
            }
            int deepest = 0;
            for (int i = 0; i < n; i++)
                if (freq[size_t(i)])
                {
                    int d = 0;
                    for (int p = parent[size_t(i)]; p >= 0; p = parent[size_t(p)])
                        d++;
                    len[i] = uint8_t(std::min(d, 255)), deepest = std::max(deepest, d);
                }
            if (deepest <= top)
                return;
            for (uint32_t& f : freq)   // flatter, and again
                if (f)
                    f = (f >> 1) + 1;
        }
    }
    inline void Codes(const uint8_t* len, int n, uint16_t* code)
    {
        uint16_t count[17] = {}, next[17] = {};
        for (int i = 0; i < n; i++)
            count[len[i]]++;
        count[0] = 0;
        for (int l = 1; l < 16; l++)
            next[l + 1] = uint16_t((next[l] + count[l]) << 1);
        for (int i = 0; i < n; i++)
            if (len[i])
            {
                uint16_t c = next[len[i]]++, r = 0;
                for (int b = 0; b < len[i]; b++)
                    r = uint16_t(r << 1 | (c >> b & 1));
                code[i] = r;
            }
    }

    // Deflate blocks, none of them marked the last.
    inline void Compress(const Bytes& in, Writer& w)
    {
        struct Token { uint16_t len, dist; };   // dist 0: the byte `len`
        constexpr size_t kBlock = 1u << 15, kWindow = 32768;
        constexpr int kChain = 1024;
        std::vector<int32_t> head(1u << 15, -1), before(in.size(), -1);
        auto hash = [&](size_t i) { return ((in[i] << 10) ^ (in[i + 1] << 5) ^ in[i + 2]) & 0x7FFF; };
        auto add = [&](size_t i) {
            if (i + 2 < in.size())
            {
                int32_t& h = head[size_t(hash(i))];
                before[i] = h, h = int32_t(i);
            }
        };
        auto find = [&](size_t i, int least, int& dist) {
            int best = least;
            if (i + 2 >= in.size())
                return best;
            const int most = int(std::min<size_t>(258, in.size() - i));
            int tries = kChain;
            for (int32_t p = head[size_t(hash(i))]; p >= 0 && i - size_t(p) <= kWindow && tries--; p = before[size_t(p)])
            {
                if (best < most && in[size_t(p + best)] == in[i + size_t(best)])
                {
                    int n = 0;
                    while (n < most && in[size_t(p + n)] == in[i + size_t(n)])
                        n++;
                    if (n > best && (n > 3 || i - size_t(p) < 4096))
                        best = n, dist = int(i - size_t(p));
                    if (best == most)
                        break;
                }
            }
            return best;
        };
        auto lengthCode = [](int n) { return int(std::upper_bound(kLenBase, kLenBase + 29, uint16_t(n)) - kLenBase) - 1; };
        auto distCode = [](int d) { return int(std::upper_bound(kDistBase, kDistBase + 30, uint16_t(d)) - kDistBase) - 1; };
        std::vector<Token> tokens;
        auto flush = [&] {
            std::vector<uint32_t> fl(286), fd(30);
            for (const Token& t : tokens)
                if (t.dist)
                    fl[size_t(257 + lengthCode(t.len))]++, fd[size_t(distCode(t.dist))]++;
                else
                    fl[t.len]++;
            fl[256] = 1;
            if (std::all_of(fd.begin(), fd.end(), [](uint32_t f) { return !f; }))
                fd[0] = 1;
            uint8_t len[316] = {};
            uint16_t cl[286] = {}, cd[30] = {};
            Lengths(fl, 15, len);
            Lengths(fd, 15, len + 286);
            Codes(len, 286, cl), Codes(len + 286, 30, cd);
            int nl = 286, nd = 30;
            while (nl > 257 && !len[nl - 1])
                nl--;
            while (nd > 1 && !len[286 + nd - 1])
                nd--;
            std::vector<uint8_t> all(len, len + nl);
            all.insert(all.end(), len + 286, len + 286 + nd);
            struct Run { uint8_t symbol, extra, bits; };
            std::vector<Run> runs;
            for (size_t i = 0; i < all.size();)
            {
                size_t n = 1;
                while (i + n < all.size() && all[i + n] == all[i])
                    n++;
                const uint8_t v = all[i];
                size_t left = n;
                if (!v)
                    for (; left >= 3;)
                    {
                        const size_t k = std::min<size_t>(left, 138);
                        runs.push_back(k > 10 ? Run{ 18, uint8_t(k - 11), 7 } : Run{ 17, uint8_t(k - 3), 3 });
                        left -= k;
                    }
                else
                {
                    runs.push_back({ v, 0, 0 }), left--;
                    for (; left >= 3;)
                    {
                        const size_t k = std::min<size_t>(left, 6);
                        runs.push_back({ 16, uint8_t(k - 3), 2 });
                        left -= k;
                    }
                }
                while (left--)
                    runs.push_back({ v, 0, 0 });
                i += n;
            }
            std::vector<uint32_t> fc(19);
            for (const Run& r : runs)
                fc[r.symbol]++;
            uint8_t lc[19] = {};
            uint16_t cc[19] = {};
            Lengths(fc, 7, lc);
            Codes(lc, 19, cc);
            int nc = 19;
            while (nc > 4 && !lc[kOrder[nc - 1]])
                nc--;
            w.Bits(0, 1), w.Bits(2, 2);
            w.Bits(uint32_t(nl - 257), 5), w.Bits(uint32_t(nd - 1), 5), w.Bits(uint32_t(nc - 4), 4);
            for (int i = 0; i < nc; i++)
                w.Bits(lc[kOrder[i]], 3);
            for (const Run& r : runs)
                w.Bits(cc[r.symbol], lc[r.symbol]), w.Bits(r.extra, r.bits);
            for (const Token& t : tokens)
                if (t.dist)
                {
                    const int l = lengthCode(t.len), d = distCode(t.dist);
                    w.Bits(cl[257 + l], len[257 + l]), w.Bits(uint32_t(t.len - kLenBase[l]), kLenBits[l]);
                    w.Bits(cd[d], len[286 + d]), w.Bits(uint32_t(t.dist - kDistBase[d]), kDistBits[d]);
                }
                else
                    w.Bits(cl[t.len], len[t.len]);
            w.Bits(cl[256], len[256]);
            tokens.clear();
        };
        int dist = 0, now = in.empty() ? 0 : find(0, 2, dist);
        for (size_t i = 0; i < in.size();)
        {
            // Take a match only if the next byte hasn't a longer one.
            add(i);
            int nextDist = 0, next = i + 1 < in.size() ? find(i + 1, 2, nextDist) : 0;
            if (now > 2 && now >= next)
            {
                tokens.push_back({ uint16_t(now), uint16_t(dist) });
                for (size_t k = i + 1; k < i + size_t(now); k++)
                    add(k);
                i += size_t(now);
                dist = 0, now = i < in.size() ? find(i, 2, dist) : 0;
            }
            else
            {
                tokens.push_back({ in[i], 0 });
                i++, now = next, dist = nextDist;
            }
            if (tokens.size() >= kBlock)
                flush();
        }
        if (!tokens.empty())
            flush();
    }

    // A zlib stream of `in`, exactly `size` bytes long: empty blocks fill it up. False if it takes more.
    inline bool Deflate(const Bytes& in, size_t size, Bytes& out)
    {
        Writer w;
        w.out = { 0x78, 0xDA };
        Compress(in, w);
        auto empty = [&] { w.Bits(0, 3), w.Align(), w.out.insert(w.out.end(), { 0, 0, 0xFF, 0xFF }); };
        empty();
        constexpr size_t kTail = 6;
        if (w.out.size() + kTail > size)
            return false;
        size_t left = size - kTail - w.out.size();
        for (size_t six = left % 5; six; six--)
        {
            if (left < 6)
                return false;   // a few bytes over what empty blocks can fill
            w.Bits(2, 3), w.Bits(0, 7), empty(), left -= 6;
        }
        for (; left; left -= 5)
            empty();
        w.Bits(3, 3), w.Bits(0, 7), w.Align();
        uint32_t a = 1, b = 0;
        for (size_t i = 0; i < in.size();)
        {
            for (const size_t end = std::min(in.size(), i + 5552); i < end; i++)
                a += in[i], b += a;
            a %= 65521, b %= 65521;
        }
        w.out.insert(w.out.end(), { uint8_t(b >> 8), uint8_t(b), uint8_t(a >> 8), uint8_t(a) });
        out = std::move(w.out);
        return out.size() == size;
    }
}

#pragma once
// Cardinal: Atomic counts some products in 128 bits. 64-bit targets have __int128; 32-bit ones
// (i686, armhf, win32) do not, so there Int128 is a two-word signed integer with just what Atomic
// uses: built from int64, + - * / %, comparisons, and casts to int64 and double. Division and
// remainder truncate toward zero, as the built-in ones do; products wrap modulo 2^128.
#include <cstdint>
#include <type_traits>
#include <cmath>

#if defined(__SIZEOF_INT128__) && !defined(ATOMIC_FORCE_PORTABLE_INT128)

typedef __int128 Int128;

#else

struct Int128 {
	uint64_t lo = 0;
	uint64_t hi = 0; // two's complement: the sign is hi's top bit

	Int128() {}
	template <typename T, typename = typename std::enable_if<std::is_integral<T>::value>::type>
	Int128(T v) : lo((uint64_t)(int64_t)v), hi((int64_t)v < 0 ? ~(uint64_t)0 : 0) {}

	bool negative() const { return (hi >> 63) != 0; }
	Int128 operator-() const {
		Int128 r;
		r.lo = ~lo + 1;
		r.hi = ~hi + (r.lo == 0 ? 1 : 0);
		return r;
	}
	Int128 abs() const { return negative() ? -*this : *this; }

	friend Int128 operator+(Int128 a, Int128 b) {
		Int128 r;
		r.lo = a.lo + b.lo;
		r.hi = a.hi + b.hi + (r.lo < a.lo ? 1 : 0);
		return r;
	}
	friend Int128 operator-(Int128 a, Int128 b) { return a + -b; }

	// 64 x 64 -> 128 unsigned, in 32-bit halves
	static void mul64(uint64_t a, uint64_t b, uint64_t& lo, uint64_t& hi) {
		const uint64_t a0 = (uint32_t)a, a1 = a >> 32, b0 = (uint32_t)b, b1 = b >> 32;
		const uint64_t p00 = a0 * b0, p01 = a0 * b1, p10 = a1 * b0, p11 = a1 * b1;
		const uint64_t mid = (p00 >> 32) + (uint32_t)p01 + (uint32_t)p10;
		lo = (mid << 32) | (uint32_t)p00;
		hi = p11 + (p01 >> 32) + (p10 >> 32) + (mid >> 32);
	}
	// modulo 2^128, which in two's complement is right for signed operands too
	friend Int128 operator*(Int128 a, Int128 b) {
		Int128 r;
		mul64(a.lo, b.lo, r.lo, r.hi);
		r.hi += a.lo * b.hi + a.hi * b.lo;
		return r;
	}

	bool isZero() const { return lo == 0 && hi == 0; }
	// unsigned magnitudes, n / d and n % d, shift and subtract
	static void udivmod(Int128 n, Int128 d, Int128& q, Int128& r) {
		q = Int128();
		r = Int128();
		for (int i = 127; i >= 0; i--) {
			r.hi = (r.hi << 1) | (r.lo >> 63);
			r.lo = (r.lo << 1) | ((i >= 64 ? n.hi >> (i - 64) : n.lo >> i) & 1);
			if (r.hi > d.hi || (r.hi == d.hi && r.lo >= d.lo)) {
				r = r - d;
				if (i >= 64)
					q.hi |= (uint64_t)1 << (i - 64);
				else
					q.lo |= (uint64_t)1 << i;
			}
		}
	}
	friend Int128 operator/(Int128 a, Int128 b) {
		Int128 q, r;
		udivmod(a.abs(), b.abs(), q, r);
		return a.negative() != b.negative() ? -q : q;
	}
	friend Int128 operator%(Int128 a, Int128 b) {
		Int128 q, r;
		udivmod(a.abs(), b.abs(), q, r);
		return a.negative() ? -r : r;
	}

	friend bool operator==(Int128 a, Int128 b) { return a.lo == b.lo && a.hi == b.hi; }
	friend bool operator!=(Int128 a, Int128 b) { return !(a == b); }
	friend bool operator<(Int128 a, Int128 b) {
		if (a.hi != b.hi)
			return (int64_t)a.hi < (int64_t)b.hi;
		return a.lo < b.lo;
	}
	friend bool operator>(Int128 a, Int128 b) { return b < a; }
	friend bool operator<=(Int128 a, Int128 b) { return !(b < a); }
	friend bool operator>=(Int128 a, Int128 b) { return !(a < b); }
	explicit operator bool() const { return !isZero(); }

	explicit operator int64_t() const { return (int64_t)lo; }
	explicit operator double() const {
		// rounded once, like the built-in: the top 64 bits, with a sticky bit for any below them
		const Int128 m = abs();
		double v;
		if (m.hi == 0)
			v = (double)m.lo;
		else {
			int s = 1;
			while (s < 64 && (m.hi >> s) != 0)
				s++; // s = bit length of hi, 1 to 64; shift the whole value right by s
			const uint64_t top = s == 64 ? m.hi : (m.hi << (64 - s)) | (m.lo >> s);
			const uint64_t lost = s == 64 ? m.lo : m.lo << (64 - s);
			v = std::ldexp((double)(top | (lost != 0 ? 1 : 0)), s);
		}
		return negative() ? -v : v;
	}
};

#endif

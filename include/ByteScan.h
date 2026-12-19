//
// Description:   Searching and classifying the bytes of a row eight at a
//                time, where a loop over single bytes is the cost of an
//                analysis that asks the same of every pixel of a scan.
//

#ifndef _BYTESCAN_H_INCLUDED
#define _BYTESCAN_H_INCLUDED

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace rip {

namespace bytescan {

const uint64_t ONES  = 0x0101010101010101ULL;   // 1 in every byte
const uint64_t HIGHS = 0x8080808080808080ULL;   // the top bit of every byte

// The eight bytes at `bytes` as one word, whatever their alignment.
inline uint64_t word(const unsigned char* bytes) {
	uint64_t w;
	std::memcpy(&w, bytes, 8);
	return w;
}

// Whether any byte of `w` is zero.
inline bool hasZero(uint64_t w) {
	return ((w - ONES) & ~w & HIGHS) != 0;
}

// The top bit of every byte of `w` that is at least `threshold`, and no
// other bit.  The low seven bits of each byte are compared by an addition
// that cannot carry into the next byte, the top bits by themselves.
inline uint64_t atLeast(uint64_t w, unsigned char threshold) {
	uint64_t low = (w & ~HIGHS) + (0x80 - (threshold & 0x7f)) * ONES;
	return ((threshold & 0x80) ? (low & w) : (low | w)) & HIGHS;
}

} // end of namespace bytescan


//
// findByte -- The index of the first of bytes[from..to) that equals
//     `value`, or `to` if none does.  Complexity: O(to - from).
//

inline size_t findByte(const unsigned char* bytes, size_t from, size_t to, unsigned char value) {
	const uint64_t pattern = bytescan::ONES * value;
	size_t i = from;
	for (; i + 8 <= to; i += 8) {
		if (bytescan::hasZero(bytescan::word(bytes + i) ^ pattern)) {
			break;
		}
	}
	for (; i < to; i++) {
		if (bytes[i] == value) {
			return i;
		}
	}
	return to;
}


//
// findLastByteEnd -- One past the index of the last of bytes[from..to)
//     that equals `value`, or `from` if none does.
//     Complexity: O(to - from).
//

inline size_t findLastByteEnd(const unsigned char* bytes, size_t from, size_t to, unsigned char value) {
	const uint64_t pattern = bytescan::ONES * value;
	size_t end = to;
	for (; end >= from + 8; end -= 8) {
		if (bytescan::hasZero(bytescan::word(bytes + end - 8) ^ pattern)) {
			break;
		}
	}
	for (; end > from; end--) {
		if (bytes[end - 1] == value) {
			return end;
		}
	}
	return from;
}


//
// findAtLeast -- The index of the first of bytes[from..to) that is at
//     least `threshold`, or `to` if none is.  Complexity: O(to - from).
//

inline size_t findAtLeast(const unsigned char* bytes, size_t from, size_t to, unsigned char threshold) {
	size_t i = from;
	for (; i + 8 <= to; i += 8) {
		if (bytescan::atLeast(bytescan::word(bytes + i), threshold) != 0) {
			break;
		}
	}
	for (; i < to; i++) {
		if (bytes[i] >= threshold) {
			return i;
		}
	}
	return to;
}


//
// findBelow -- The index of the first of bytes[from..to) that is less
//     than `threshold`, or `to` if none is.  Complexity: O(to - from).
//

inline size_t findBelow(const unsigned char* bytes, size_t from, size_t to, unsigned char threshold) {
	size_t i = from;
	for (; i + 8 <= to; i += 8) {
		if (bytescan::atLeast(bytescan::word(bytes + i), threshold) != bytescan::HIGHS) {
			break;
		}
	}
	for (; i < to; i++) {
		if (bytes[i] < threshold) {
			return i;
		}
	}
	return to;
}


//
// flagAtLeast -- Writes to flags[i], for each i below `count`, 1 if
//     bytes[i] is at least `threshold` and 0 if not.  The two runs of
//     bytes must not overlap.  Complexity: O(count).
//

inline void flagAtLeast(const unsigned char* bytes, size_t count, unsigned char threshold, unsigned char* flags) {
	size_t i = 0;
	for (; i + 8 <= count; i += 8) {
		uint64_t eight = bytescan::atLeast(bytescan::word(bytes + i), threshold) >> 7;
		std::memcpy(flags + i, &eight, 8);
	}
	for (; i < count; i++) {
		flags[i] = bytes[i] >= threshold;
	}
}

} // end of namespace rip

#endif /* _BYTESCAN_H_INCLUDED */

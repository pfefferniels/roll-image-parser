//
// Description:   Which stretches of each row of bytes hold anything but
//                zero, so that a search of a row can pass over the rest.
//

#ifndef _BLOCKMAP_H_INCLUDED
#define _BLOCKMAP_H_INCLUDED

#include "ByteScan.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rip {

//
// BlockMap -- For rows of `cols` bytes cut into blocks of BLOCK columns,
//     the blocks that may hold a byte other than zero: all of them, until
//     mark() has looked at a row and left out those that hold none.  The
//     map keeps no reference to the bytes: a row is given again to search
//     it, and what was zero when it was marked must still be.  A scan of
//     a piano roll is mostly paper, which the parser writes as zero, so a
//     search for anything else reads a fraction of each row.
//

class BlockMap {
	public:
		// The number of columns in a block: a cache line of them.
		static const size_t BLOCK = 64;

		// A map of no rows.
		BlockMap(void) : m_rows(0), m_cols(0), m_words(0) { }

		// Whether this is a map of `rows` rows of `cols` bytes.
		bool isOf(size_t rows, size_t cols) const { return rows == m_rows && cols == m_cols; }

		// Makes this the map of `rows` rows of `cols` bytes, none of them
		// marked: every block may hold anything.  Complexity: O(rows × cols / BLOCK).
		void assign(size_t rows, size_t cols) {
			m_rows = rows;
			m_cols = cols;
			m_words = (cols + BLOCK * 64 - 1) / (BLOCK * 64);
			m_bits.assign(rows * m_words, ~uint64_t(0));
		}

		// Leaves out of row r the blocks that hold only zero, given the
		// `cols` bytes of the row.  Precondition: r is a row of the map.
		// Complexity: O(cols).
		void mark(size_t r, const unsigned char* row) {
			uint64_t* bits = &m_bits[r * m_words];
			for (size_t w=0; w<m_words; w++) {
				bits[w] = 0;
			}
			for (size_t first=0; first<m_cols; first+=BLOCK) {
				size_t last = std::min(m_cols, first + BLOCK);
				uint64_t any = 0;
				size_t i = first;
				for (; i + 8 <= last; i += 8) {
					any |= bytescan::word(row + i);
				}
				for (; i < last; i++) {
					any |= row[i];
				}
				if (any != 0) {
					size_t block = first / BLOCK;
					bits[block / 64] |= uint64_t(1) << (block % 64);
				}
			}
		}

		// The index of the first of row[from..to) that equals `value`, or
		// `to` if none does, where `row` holds the bytes of row r.
		// Precondition: r is a row of the map, to is at most `cols`, value
		// is not zero, and the bytes of the row that were zero when it
		// was marked are zero.  Complexity: O(to - from).
		size_t find(size_t r, const unsigned char* row, size_t from, size_t to, unsigned char value) const {
			const uint64_t* bits = &m_bits[r * m_words];
			size_t c = from;
			while (c < to) {
				size_t block = c / BLOCK;
				uint64_t rest = bits[block / 64] >> (block % 64);   // this block and those after it
				if (rest == 0) {
					c = (block / 64 + 1) * 64 * BLOCK;
					continue;
				}
				int empty = lowestBit(rest);
				if (empty > 0) {
					c = (block + empty) * BLOCK;
					continue;
				}
				size_t stop = std::min(to, (block + 1) * BLOCK);
				size_t at = findByte(row, c, stop, value);
				if (at < stop) {
					return at;
				}
				c = stop;
			}
			return to;
		}

		// One past the index of the last of row[from..to) that equals
		// `value`, or `from` if none does, where `row` holds the bytes of
		// row r.  Precondition and complexity: as for find().
		size_t findLastEnd(size_t r, const unsigned char* row, size_t from, size_t to, unsigned char value) const {
			const uint64_t* bits = &m_bits[r * m_words];
			size_t end = to;
			while (end > from) {
				size_t block = (end - 1) / BLOCK;
				uint64_t rest = bits[block / 64] << (63 - block % 64);   // this block and those before it
				if (rest == 0) {
					end = (block / 64) * 64 * BLOCK;
					continue;
				}
				int empty = 63 - highestBit(rest);
				if (empty > 0) {
					end = (block - empty + 1) * BLOCK;
					continue;
				}
				size_t start = std::max(from, block * BLOCK);
				size_t at = findLastByteEnd(row, start, end, value);
				if (at > start) {
					return at;
				}
				end = start;
			}
			return from;
		}

	private:
		// The place of the lowest bit set in `bits`, which is not zero.
		static int lowestBit(uint64_t bits) {
#if defined(__GNUC__) || defined(__clang__)
			return __builtin_ctzll(bits);
#else
			int place = 0;
			while (!(bits & 1)) {
				bits >>= 1;
				place++;
			}
			return place;
#endif
		}

		// The place of the highest bit set in `bits`, which is not zero.
		static int highestBit(uint64_t bits) {
#if defined(__GNUC__) || defined(__clang__)
			return 63 - __builtin_clzll(bits);
#else
			int place = 0;
			while (bits >>= 1) {
				place++;
			}
			return place;
#endif
		}

		size_t m_rows;                  // the rows
		size_t m_cols;                  // the bytes in a row
		size_t m_words;                 // the words of bits in a row
		std::vector<uint64_t> m_bits;   // a bit for each block, row after row
};

} // end of namespace rip

#endif /* _BLOCKMAP_H_INCLUDED */

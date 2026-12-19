//
// Description:   A BlockMap finds what a search of every byte finds.
//

#include "BlockMap.h"
#include "Test.h"

#include <cstddef>
#include <vector>

using namespace rip;

namespace {

typedef std::vector<unsigned char> Row;

// The first of row[from..to) that equals `value`, or `to`.
size_t firstOf(const Row& row, size_t from, size_t to, unsigned char value) {
	for (size_t i=from; i<to; i++) {
		if (row[i] == value) {
			return i;
		}
	}
	return to;
}

// One past the last of row[from..to) that equals `value`, or `from`.
size_t lastEndOf(const Row& row, size_t from, size_t to, unsigned char value) {
	for (size_t i=to; i>from; i--) {
		if (row[i-1] == value) {
			return i;
		}
	}
	return from;
}

// A row of `cols` zeros with a few bytes of 1 to 3 strewn over it, the
// same for the same `seed`.
Row strewnRow(size_t cols, unsigned seed) {
	Row row(cols, 0);
	unsigned state = seed * 2654435761u + 12345u;
	size_t count = cols / 97 + seed % 3;
	for (size_t i=0; i<count && cols>0; i++) {
		state = state * 1103515245u + 12345u;
		row[(state >> 8) % cols] = (unsigned char)(1 + (state >> 28) % 3);
	}
	return row;
}

// Whether the map answers every search of `row`, its row r, between
// bounds chosen across the row, as a search of every byte does.
void checkSearches(const BlockMap& map, size_t r, const Row& row) {
	size_t cols = row.size();
	size_t step = cols / 37 + 1;
	for (size_t from=0; from<=cols; from+=step) {
		for (size_t to=from; to<=cols; to+=step) {
			for (unsigned char value=1; value<=3; value++) {
				CHECK_EQUAL(map.find(r, row.data(), from, to, value), firstOf(row, from, to, value));
				CHECK_EQUAL(map.findLastEnd(r, row.data(), from, to, value), lastEndOf(row, from, to, value));
			}
		}
		CHECK_EQUAL(map.find(r, row.data(), from, cols, 2), firstOf(row, from, cols, 2));
		CHECK_EQUAL(map.findLastEnd(r, row.data(), 0, from, 2), lastEndOf(row, 0, from, 2));
	}
}

} // end of namespace

TEST(block_map_finds_what_a_search_of_every_byte_finds) {
	// Narrower than a block, a block, not whole blocks, a word of blocks,
	// and more than a word of them.
	const size_t widths[] = {1, 7, 63, 64, 65, 200, 4095, 4096, 4097, 9000};
	for (size_t cols : widths) {
		BlockMap map;
		map.assign(3, cols);
		for (unsigned seed=0; seed<3; seed++) {
			Row row = strewnRow(cols, seed + (unsigned)cols);
			map.mark(seed, row.data());
			checkSearches(map, seed, row);
		}
	}
}

TEST(block_map_searches_a_row_it_has_not_marked_whole) {
	Row row = strewnRow(1000, 5);
	BlockMap map;
	map.assign(2, row.size());
	checkSearches(map, 1, row);
}

TEST(block_map_finds_nothing_in_a_row_of_zeros) {
	Row row(5000, 0);
	BlockMap map;
	map.assign(1, row.size());
	map.mark(0, row.data());
	CHECK_EQUAL(map.find(0, row.data(), 0, row.size(), 1), row.size());
	CHECK_EQUAL(map.findLastEnd(0, row.data(), 0, row.size(), 1), (size_t)0);
	CHECK_EQUAL(map.find(0, row.data(), 4999, 5000, 1), (size_t)5000);
	CHECK_EQUAL(map.findLastEnd(0, row.data(), 17, 18, 1), (size_t)17);
}

TEST(block_map_finds_bytes_at_the_ends_of_a_row) {
	Row row(4100, 0);
	row[0] = 2;
	row[4099] = 2;
	BlockMap map;
	map.assign(1, row.size());
	map.mark(0, row.data());
	CHECK_EQUAL(map.find(0, row.data(), 0, row.size(), 2), (size_t)0);
	CHECK_EQUAL(map.find(0, row.data(), 1, row.size(), 2), (size_t)4099);
	CHECK_EQUAL(map.findLastEnd(0, row.data(), 0, row.size(), 2), (size_t)4100);
	CHECK_EQUAL(map.findLastEnd(0, row.data(), 0, 4099, 2), (size_t)1);
}

TEST(block_map_still_finds_a_byte_changed_to_another_than_zero) {
	Row row(300, 0);
	row[130] = 1;
	BlockMap map;
	map.assign(1, row.size());
	map.mark(0, row.data());
	row[130] = 3;
	row[140] = 2;   // in the block of the first, which was not left out
	CHECK_EQUAL(map.find(0, row.data(), 0, row.size(), 3), (size_t)130);
	CHECK_EQUAL(map.find(0, row.data(), 0, row.size(), 2), (size_t)140);
	CHECK_EQUAL(map.find(0, row.data(), 0, row.size(), 1), row.size());
}

TEST(block_map_knows_the_rows_it_is_of) {
	BlockMap map;
	CHECK(map.isOf(0, 0));
	map.assign(4, 100);
	CHECK(map.isOf(4, 100));
	CHECK(!map.isOf(4, 101));
	CHECK(!map.isOf(5, 100));
}

#include "Test.h"
#include "DepthFirstFill.h"
#include "Raster.h"

#include <cstdlib>
#include <utility>
#include <vector>

using rip::depthFirstFill;
using rip::Raster;

namespace {

typedef std::vector<std::pair<size_t, size_t> > Offers;

// Claims what is set in `open` and was not claimed before, recording every offer.
struct Claimer {
	Raster<char>& open;
	Offers& offers;
	bool operator()(size_t r, size_t c) const {
		offers.emplace_back(r, c);
		if (r >= open.rows() || c >= open.cols() || !open[r][c]) {
			return false;
		}
		open[r][c] = 0;
		return true;
	}
};

// The recursive fill depthFirstFill replaces, as the parser had it.
void recursiveFill(size_t r, size_t c, const Claimer& claim) {
	if (!claim(r, c)) {
		return;
	}
	if (r > 0 && c > 0) recursiveFill(r-1, c-1, claim);
	if (r > 0) recursiveFill(r-1, c, claim);
	if (r > 0) recursiveFill(r-1, c+1, claim);
	if (c > 0) recursiveFill(r, c-1, claim);
	recursiveFill(r, c+1, claim);
	if (c > 0) recursiveFill(r+1, c-1, claim);
	recursiveFill(r+1, c, claim);
	recursiveFill(r+1, c+1, claim);
}

} // end of anonymous namespace

TEST(fill_offers_nothing_more_when_the_first_pixel_is_turned_away) {
	Raster<char> open(3, 3, 0);
	Offers offers;
	depthFirstFill(size_t(1), size_t(1), Claimer{open, offers});
	CHECK_EQUAL(offers.size(), 1u);
}

TEST(fill_claims_what_touches_at_an_edge_or_a_corner) {
	// Two regions: a diagonal from (0,0) and a block at the right.
	Raster<char> open(4, 6, 0);
	open[0][0] = open[1][1] = open[2][2] = 1;
	open[0][5] = open[1][5] = 1;
	Offers offers;
	depthFirstFill(size_t(0), size_t(0), Claimer{open, offers});
	CHECK_EQUAL((int)open[0][0] + open[1][1] + open[2][2], 0);
	CHECK_EQUAL((int)open[0][5] + open[1][5], 2);
}

TEST(fill_offers_nothing_above_row_0_or_left_of_column_0) {
	Raster<char> open(2, 2, 1);
	Offers offers;
	depthFirstFill(size_t(0), size_t(0), Claimer{open, offers});
	for (const auto& offer : offers) {
		CHECK(offer.first <= 2 && offer.second <= 2);
	}
}

TEST(fill_offers_in_the_order_of_the_recursion) {
	std::srand(225);
	for (int trial=0; trial<200; trial++) {
		Raster<char> grid(12, 12, 0);
		for (size_t r=0; r<12; r++) {
			for (size_t c=0; c<12; c++) {
				grid[r][c] = std::rand() % 3 != 0;
			}
		}
		size_t r = std::rand() % 12;
		size_t c = std::rand() % 12;
		Raster<char> forIteration = grid;
		Raster<char> forRecursion = grid;
		Offers iterated;
		Offers recursed;
		depthFirstFill(r, c, Claimer{forIteration, iterated});
		recursiveFill(r, c, Claimer{forRecursion, recursed});
		CHECK(iterated == recursed);
		CHECK(forIteration == forRecursion);
	}
}

TEST(fill_reaches_a_million_pixels_without_recursing) {
	Raster<char> open(1000, 1000, 1);
	Offers offers;
	depthFirstFill(size_t(500), size_t(500), Claimer{open, offers});
	size_t left = 0;
	for (size_t i=0; i<1000*1000; i++) {
		left += open.data()[i];
	}
	CHECK_EQUAL(left, 0u);
}

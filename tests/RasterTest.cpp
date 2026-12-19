#include "Test.h"
#include "Raster.h"

#include <stdexcept>

using rip::Raster;

TEST(raster_default_is_empty) {
	Raster<int> raster;
	CHECK_EQUAL(raster.rows(), 0u);
	CHECK_EQUAL(raster.cols(), 0u);
}

TEST(raster_holds_copies_of_its_value) {
	Raster<int> raster(3, 4, 7);
	CHECK_EQUAL(raster.rows(), 3u);
	CHECK_EQUAL(raster.cols(), 4u);
	for (size_t r=0; r<3; r++) {
		for (size_t c=0; c<4; c++) {
			CHECK_EQUAL(raster[r][c], 7);
		}
	}
}

TEST(raster_stores_rows_one_after_another) {
	Raster<int> raster(2, 3);
	raster[1][2] = 5;
	raster.at(0).at(1) = 9;
	CHECK_EQUAL(raster.data()[1 * 3 + 2], 5);
	CHECK_EQUAL(raster.data()[0 * 3 + 1], 9);
	CHECK_EQUAL(raster[0][1], 9);
}

TEST(raster_row_spans_its_columns) {
	Raster<int> raster(2, 3, 1);
	auto row = raster[1];
	CHECK_EQUAL(row.size(), 3u);
	CHECK_EQUAL(row.end() - row.begin(), 3);
	const Raster<int>& constant = raster;
	CHECK_EQUAL(constant[1][2], 1);
	CHECK_EQUAL(constant.at(1).at(2), 1);
}

TEST(raster_at_refuses_what_lies_outside) {
	Raster<int> raster(2, 3);
	CHECK_THROWS(raster.at(2), std::out_of_range);
	CHECK_THROWS(raster.at(1).at(3), std::out_of_range);
	const Raster<int>& constant = raster;
	CHECK_THROWS(constant.at(2), std::out_of_range);
}

TEST(raster_assign_reshapes) {
	Raster<int> raster(2, 3, 1);
	raster.assign(4, 1, 2);
	CHECK_EQUAL(raster.rows(), 4u);
	CHECK_EQUAL(raster.cols(), 1u);
	CHECK_EQUAL(raster[3][0], 2);
}

TEST(raster_copies_are_equal_and_independent) {
	Raster<int> a(2, 2, 0);
	Raster<int> b = a;
	CHECK(a == b);
	b[0][0] = 1;
	CHECK(a != b);
	CHECK_EQUAL(a[0][0], 0);
	a[1][1] = 3;
	CHECK_EQUAL(b[1][1], 0);
}

TEST(raster_equality_needs_the_same_shape) {
	CHECK(Raster<int>(2, 3) != Raster<int>(3, 2));
	CHECK(Raster<int>(0, 3) != Raster<int>(0, 2));
}

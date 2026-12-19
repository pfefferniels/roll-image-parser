#include "Test.h"
#include "Fail.h"
#include "RollImage.h"

#include <stdexcept>
#include <string>

using namespace rip;

TEST(fail_throws_its_parts_as_one_message) {
	try {
		fail("found tag ", 273, " but expecting ", 279.5);
		CHECK(false);
	} catch (const std::runtime_error& e) {
		CHECK_EQUAL(std::string(e.what()), std::string("found tag 273 but expecting 279.5"));
	}
}

TEST(length_dpi_is_stanfords_until_set) {
	RollImage roll;
	CHECK_EQUAL(roll.getLengthDpi(), 300.25);
	roll.setLengthDpi(600.0);
	CHECK_EQUAL(roll.getLengthDpi(), 600.0);
}

// An image of no roll at all is refused by an exception, not by ending the program.
TEST(analysing_an_image_without_a_roll_throws) {
	RollImage roll;
	roll.setRollTypeRedWelte();
	const ulongint rows = 3000, cols = 300;
	roll.beginGreenChannel(rows, cols, 249);
	std::vector<ucharint> paper(cols, 100);
	for (ulongint r=0; r<rows; r++) {
		roll.loadGreenRow(r, paper.data());
	}
	CHECK_THROWS(roll.analyze(), std::exception);
}

TEST(analysing_an_image_too_short_for_a_roll_throws) {
	RollImage roll;
	roll.setRollTypeRedWelte();
	roll.beginGreenChannel(400, 300, 249);
	std::vector<ucharint> paper(300, 100);
	for (ulongint r=0; r<400; r++) {
		roll.loadGreenRow(r, paper.data());
	}
	CHECK_THROWS(roll.analyze(), std::runtime_error);
}

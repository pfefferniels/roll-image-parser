#include "Test.h"
#include "RollImage.h"
#include "CheckSum.h"

#include <vector>

using namespace rip;

TEST(green_rows_are_classified_against_the_threshold) {
	RollImage roll;
	roll.beginGreenChannel(2, 3, 249);
	CHECK_EQUAL(roll.getRows(), 2u);
	CHECK_EQUAL(roll.getCols(), 3u);
	std::vector<ucharint> first = {0, 248, 249};
	std::vector<ucharint> second = {255, 250, 10};
	roll.loadGreenRow(0, first.data());
	roll.loadGreenRow(1, second.data());
	CHECK_EQUAL((int)roll.pixelType[0][0], PIX_PAPER);
	CHECK_EQUAL((int)roll.pixelType[0][1], PIX_PAPER);
	CHECK_EQUAL((int)roll.pixelType[0][2], PIX_NONPAPER);
	CHECK_EQUAL((int)roll.pixelType[1][0], PIX_NONPAPER);
	CHECK_EQUAL((int)roll.pixelType[1][1], PIX_NONPAPER);
	CHECK_EQUAL((int)roll.pixelType[1][2], PIX_PAPER);
}

TEST(green_digest_is_md5_of_the_rows_in_order) {
	RollImage roll;
	roll.beginGreenChannel(2, 2, 249);
	std::vector<ucharint> first = {'a', 'b'};
	std::vector<ucharint> second = {'c', 'd'};
	roll.loadGreenRow(0, first.data());
	roll.loadGreenRow(1, second.data());
	MD5Digest whole;
	const unsigned char abcd[] = {'a', 'b', 'c', 'd'};
	whole.append(abcd, 4);
	CHECK_EQUAL(roll.getDataMD5Sum(), whole.hex());
}

TEST(green_channel_begins_afresh) {
	RollImage roll;
	roll.beginGreenChannel(1, 1, 249);
	std::vector<ucharint> bright = {255};
	roll.loadGreenRow(0, bright.data());
	roll.beginGreenChannel(1, 2, 249);
	CHECK_EQUAL(roll.getCols(), 2u);
	CHECK_EQUAL((int)roll.pixelType[0][0], PIX_PAPER);
	CHECK_EQUAL(roll.getDataMD5Sum(), MD5Digest().hex());
}

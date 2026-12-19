#include "Test.h"
#include "ByteScan.h"

#include <random>
#include <vector>

using namespace rip;

namespace {

// Bytes drawn from a few values, so that runs and matches are both common.
std::vector<unsigned char> someBytes(std::mt19937& random, size_t count, const std::vector<unsigned char>& values) {
	std::vector<unsigned char> bytes(count);
	for (unsigned char& byte : bytes) {
		byte = values[random() % values.size()];
	}
	return bytes;
}

// What each search answers, a byte at a time.
size_t plainFind(const std::vector<unsigned char>& bytes, size_t from, size_t to, unsigned char value) {
	for (size_t i=from; i<to; i++) {
		if (bytes[i] == value) return i;
	}
	return to;
}

size_t plainFindLastEnd(const std::vector<unsigned char>& bytes, size_t from, size_t to, unsigned char value) {
	for (size_t end=to; end>from; end--) {
		if (bytes[end-1] == value) return end;
	}
	return from;
}

size_t plainFindAtLeast(const std::vector<unsigned char>& bytes, size_t from, size_t to, unsigned char threshold) {
	for (size_t i=from; i<to; i++) {
		if (bytes[i] >= threshold) return i;
	}
	return to;
}

size_t plainFindBelow(const std::vector<unsigned char>& bytes, size_t from, size_t to, unsigned char threshold) {
	for (size_t i=from; i<to; i++) {
		if (bytes[i] < threshold) return i;
	}
	return to;
}

} // end of anonymous namespace

TEST(bytes_at_least_flags_every_byte_against_every_threshold) {
	for (int threshold=0; threshold<256; threshold++) {
		for (int value=0; value<256; value++) {
			// The value in one byte, its neighbours at the extremes.
			for (int place=0; place<8; place++) {
				for (int others=0; others<256; others+=255) {
					unsigned char bytes[8];
					for (int i=0; i<8; i++) {
						bytes[i] = i == place ? value : others;
					}
					unsigned char flags[8];
					flagAtLeast(bytes, 8, threshold, flags);
					for (int i=0; i<8; i++) {
						CHECK_EQUAL((int)flags[i], (int)(bytes[i] >= threshold));
					}
				}
			}
		}
	}
}

TEST(bytes_flag_at_least_reaches_every_byte_of_any_length) {
	std::mt19937 random(98);
	for (size_t count=0; count<40; count++) {
		for (int threshold : {0, 1, 127, 128, 249, 255}) {
			std::vector<unsigned char> bytes = someBytes(random, count, {0, 1, 126, 127, 128, 129, 248, 249, 250, 255});
			std::vector<unsigned char> flags(count + 1, 7);
			flagAtLeast(bytes.data(), count, threshold, flags.data());
			for (size_t i=0; i<count; i++) {
				CHECK_EQUAL((int)flags[i], (int)(bytes[i] >= threshold));
			}
			CHECK_EQUAL((int)flags[count], 7);
		}
	}
}

TEST(bytes_searches_answer_as_a_loop_over_single_bytes_would) {
	std::mt19937 random(100);
	for (int trial=0; trial<400; trial++) {
		size_t count = random() % 70;
		// Mostly one value, as a row is mostly paper, or a mixture.
		std::vector<unsigned char> values = trial % 2 ? std::vector<unsigned char>{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2}
		                                              : std::vector<unsigned char>{0, 1, 2, 127, 128, 249, 255};
		std::vector<unsigned char> bytes = someBytes(random, count, values);
		for (size_t from=0; from<=count; from++) {
			for (size_t to=from; to<=count; to++) {
				for (unsigned char value : {0, 2, 128, 255}) {
					CHECK_EQUAL(findByte(bytes.data(), from, to, value), plainFind(bytes, from, to, value));
					CHECK_EQUAL(findLastByteEnd(bytes.data(), from, to, value), plainFindLastEnd(bytes, from, to, value));
				}
				for (unsigned char threshold : {0, 1, 2, 128, 249, 255}) {
					CHECK_EQUAL(findAtLeast(bytes.data(), from, to, threshold), plainFindAtLeast(bytes, from, to, threshold));
					CHECK_EQUAL(findBelow(bytes.data(), from, to, threshold), plainFindBelow(bytes, from, to, threshold));
				}
			}
		}
	}
}

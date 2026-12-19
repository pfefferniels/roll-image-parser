#include "Test.h"
#include "TiffFile.h"

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

using namespace rip;

namespace {

void put16(std::vector<unsigned char>& out, unsigned value) {
	out.push_back(value & 0xff);
	out.push_back((value >> 8) & 0xff);
}

void put32(std::vector<unsigned char>& out, uint32_t value) {
	for (int i=0; i<4; i++) {
		out.push_back((value >> (8 * i)) & 0xff);
	}
}

// Writes an uncompressed little-endian RGB TIFF of `rows` × `cols`
// pixels whose red, green and blue samples are those given by `sample`.
template <class Sample>
void writeTiff(const std::string& path, uint32_t rows, uint32_t cols, Sample sample) {
	std::vector<unsigned char> file = {'I', 'I'};
	put16(file, 42);
	uint32_t dataOffset = 8;
	uint32_t dataBytes = rows * cols * 3;
	uint32_t bitsOffset = dataOffset + dataBytes;
	uint32_t directoryOffset = bitsOffset + 6;
	put32(file, directoryOffset);
	for (uint32_t r=0; r<rows; r++) {
		for (uint32_t c=0; c<cols; c++) {
			for (int s=0; s<3; s++) {
				file.push_back(sample(r, c, s));
			}
		}
	}
	put16(file, 8); put16(file, 8); put16(file, 8);

	struct Entry { unsigned tag, type; uint32_t count, value; };
	std::vector<Entry> entries = {
		{256, 4, 1, cols}, {257, 4, 1, rows}, {258, 3, 3, bitsOffset},
		{259, 3, 1, 1}, {262, 3, 1, 2}, {273, 4, 1, dataOffset},
		{277, 3, 1, 3}, {278, 4, 1, rows}, {279, 4, 1, dataBytes},
	};
	put16(file, entries.size());
	for (const Entry& e : entries) {
		put16(file, e.tag);
		put16(file, e.type);
		put32(file, e.count);
		if (e.type == 3 && e.count == 1) {
			put16(file, e.value);
			put16(file, 0);
		} else {
			put32(file, e.value);
		}
	}
	put32(file, 0);
	std::ofstream(path, std::ios::binary).write((const char*)file.data(), file.size());
}

unsigned char sampleAt(uint32_t r, uint32_t c, int s) {
	return (unsigned char)(s == 1 ? 10 * r + c : 200 + s);
}

} // end of anonymous namespace

TEST(tiff_green_row_is_the_middle_sample_of_each_pixel) {
	std::string path = "bin/TiffFileTest.tiff";
	writeTiff(path, 3, 4, sampleAt);
	TiffFile tiff;
	CHECK(tiff.open(path));
	CHECK_EQUAL(tiff.getRows(), 3u);
	CHECK_EQUAL(tiff.getCols(), 4u);
	std::vector<ucharint> green(4);
	for (ulongint r=0; r<3; r++) {
		tiff.readGreenRow(r, green.data());
		for (ulongint c=0; c<4; c++) {
			CHECK_EQUAL((int)green[c], (int)sampleAt(r, c, 1));
		}
	}
	tiff.close();
	std::remove(path.c_str());
}

TEST(tiff_green_row_refuses_what_the_file_lacks) {
	std::string path = "bin/TiffFileTest-short.tiff";
	writeTiff(path, 3, 4, sampleAt);
	TiffFile tiff;
	CHECK(tiff.open(path));
	std::vector<ucharint> green(4);
	// Past the image the file holds only its directory, and then nothing.
	CHECK_THROWS(tiff.readGreenRow(100, green.data()), std::runtime_error);
	tiff.close();
	std::remove(path.c_str());
}

#include "Test.h"
#include "HoleStream.h"

#include <algorithm>
#include <random>
#include <string>
#include <tuple>
#include <vector>

using namespace rip;

namespace {

typedef std::tuple<ulongint, ulongint, ulongint, ulongint, ulongint> Box;

Box boxOf(const HoleBox& hole) {
	return Box(hole.row, hole.column, hole.length, hole.width, hole.area);
}

// Feeds rows drawn with '#' for light and '.' for dark; returns what is
// finished after each row, as boxes, and at the end.
std::vector<std::vector<Box>> feed(HoleStream& stream, const std::vector<std::string>& image) {
	std::vector<std::vector<Box>> offered;
	for (const std::string& line : image) {
		std::vector<ucharint> green;
		for (char pixel : line) {
			green.push_back(pixel == '#' ? 255 : 0);
		}
		stream.addRow(green.data());
		std::vector<Box> boxes;
		for (const HoleBox& hole : stream.take()) {
			boxes.push_back(boxOf(hole));
		}
		offered.push_back(boxes);
	}
	stream.finish();
	std::vector<Box> last;
	for (const HoleBox& hole : stream.take()) {
		last.push_back(boxOf(hole));
	}
	offered.push_back(last);
	return offered;
}

std::vector<Box> all(const std::vector<std::vector<Box>>& offered) {
	std::vector<Box> boxes;
	for (const auto& step : offered) {
		boxes.insert(boxes.end(), step.begin(), step.end());
	}
	return boxes;
}

// The holes of an image found the plain way, for comparison: every region
// of light pixels joined at an edge or a corner, searched in full.
std::vector<Box> reference(const std::vector<std::vector<bool>>& light, ulongint minArea) {
	const long rows = light.size(), cols = light[0].size();
	std::vector<std::vector<bool>> done(rows, std::vector<bool>(cols, false));
	std::vector<Box> boxes;
	for (long r0=0; r0<rows; r0++) {
		for (long c0=0; c0<cols; c0++) {
			if (!light[r0][c0] || done[r0][c0]) continue;
			long r1 = r0, r2 = r0, c1 = c0, c2 = c0; ulongint area = 0;
			std::vector<std::pair<long, long>> stack = {{r0, c0}};
			done[r0][c0] = true;
			while (!stack.empty()) {
				auto p = stack.back(); stack.pop_back();
				area++;
				r1 = std::min(r1, p.first); r2 = std::max(r2, p.first);
				c1 = std::min(c1, p.second); c2 = std::max(c2, p.second);
				for (long dr=-1; dr<=1; dr++) for (long dc=-1; dc<=1; dc++) {
					long r = p.first + dr, c = p.second + dc;
					if (r < 0 || c < 0 || r >= rows || c >= cols) continue;
					if (!light[r][c] || done[r][c]) continue;
					done[r][c] = true;
					stack.push_back({r, c});
				}
			}
			bool side = c1 < 6 || c2 + 6 >= cols;
			if (!side && area > minArea) boxes.push_back(Box(r1, c1, r2 - r1, c2 - c1, area));
		}
	}
	return boxes;
}

} // end of anonymous namespace

TEST(stream_offers_a_hole_once_a_row_does_not_continue_it) {
	HoleStream stream(16, 128, 0);
	auto offered = feed(stream, {
		"................",
		"........##......",
		".......###......",
		"................",
		"................",
	});
	CHECK(offered[0].empty() && offered[1].empty() && offered[2].empty());
	CHECK(offered[3] == std::vector<Box>{Box(1, 7, 1, 2, 5)});
	CHECK(all(offered).size() == 1u);
}

TEST(stream_takes_what_reaches_a_side_for_margin) {
	HoleStream stream(20, 128, 0);
	auto offered = feed(stream, {
		"####..........######",
		"#####........##..###",
		"######..##.....#####",
		"####................",
	});
	CHECK(all(offered) == std::vector<Box>{Box(2, 8, 0, 1, 2)});
}

TEST(stream_leaves_out_dust) {
	HoleStream stream(20, 128, 3);
	auto offered = feed(stream, {
		"...........##.......",
		"......##............",
		"......##............",
	});
	CHECK(all(offered) == std::vector<Box>{Box(1, 6, 1, 1, 4)});
}

TEST(stream_joins_what_touches_at_a_corner) {
	HoleStream stream(16, 128, 0);
	auto offered = feed(stream, {
		"......#.........",
		".......#........",
		"......#.........",
	});
	CHECK(all(offered) == std::vector<Box>{Box(0, 6, 2, 1, 3)});
}

TEST(stream_joins_branches_that_meet_further_down) {
	HoleStream stream(20, 128, 0);
	auto offered = feed(stream, {
		"......#...#.........",
		"......#...#.........",
		"......#####.........",
		"....................",
	});
	CHECK(offered[0].empty() && offered[1].empty() && offered[2].empty());
	CHECK(offered[3] == std::vector<Box>{Box(0, 6, 2, 4, 9)});
}

TEST(stream_finishes_what_the_last_row_holds) {
	HoleStream stream(16, 128, 0);
	auto offered = feed(stream, {
		"................",
		".......##.......",
	});
	CHECK(all(offered) == std::vector<Box>{Box(1, 7, 0, 1, 2)});
	CHECK(offered.back().size() == 1u);
	CHECK_EQUAL(stream.rows(), 2ul);
}

TEST(stream_finds_what_a_full_search_finds) {
	std::mt19937 random(7);
	for (int trial=0; trial<200; trial++) {
		const ulongint rows = 30, cols = 40;
		std::vector<std::vector<bool>> light(rows, std::vector<bool>(cols));
		std::vector<std::string> image;
		std::bernoulli_distribution coin(trial % 2 ? 0.35 : 0.5);
		for (ulongint r=0; r<rows; r++) {
			std::string line;
			for (ulongint c=0; c<cols; c++) {
				light[r][c] = coin(random);
				line += light[r][c] ? '#' : '.';
			}
			image.push_back(line);
		}
		HoleStream stream(cols, 128, 2);
		std::vector<Box> found = all(feed(stream, image));
		std::vector<Box> expected = reference(light, 2);
		std::sort(found.begin(), found.end());
		std::sort(expected.begin(), expected.end());
		CHECK(found == expected);
	}
}

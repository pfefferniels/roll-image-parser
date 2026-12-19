//
// Description:   Finding the holes of an image while its rows are still
//                coming in: connected regions labelled a row at a time,
//                with a union-find over the regions.
//

#include "HoleStream.h"
#include "ByteScan.h"

#include <algorithm>
#include <utility>

namespace rip {

// Columns this close to either side of the image count as the side: the
// parser reads the margins from the sixth column in, for the noise of the
// first few.
static const ulongint SIDE = 6;

// A region that no run belongs to yet.
static const size_t NONE = static_cast<size_t>(-1);


HoleStream::HoleStream(ulongint cols, int threshold, ulongint minArea)
	: m_cols(cols), m_threshold(threshold), m_minArea(minArea) { }


size_t HoleStream::root(size_t region) {
	size_t top = region;
	while (m_regions[top].parent != top) {
		top = m_regions[top].parent;
	}
	while (m_regions[region].parent != top) {
		size_t next = m_regions[region].parent;
		m_regions[region].parent = top;
		region = next;
	}
	return top;
}


size_t HoleStream::join(size_t a, size_t b) {
	a = root(a);
	b = root(b);
	if (a == b) {
		return a;
	}
	Region& into = m_regions[a];
	const Region& from = m_regions[b];
	into.firstRow    = std::min(into.firstRow, from.firstRow);
	into.lastRow     = std::max(into.lastRow, from.lastRow);
	into.firstColumn = std::min(into.firstColumn, from.firstColumn);
	into.lastColumn  = std::max(into.lastColumn, from.lastColumn);
	into.area       += from.area;
	into.side        = into.side || from.side;
	into.seen        = std::max(into.seen, from.seen);
	m_regions[b].parent = a;
	return a;
}


void HoleStream::addRow(const ucharint* green) {
	const ulongint row = m_rows;

	// The runs of light pixels in this row.  A row is mostly dark paper,
	// so the ends of a run are searched for eight pixels at a time.
	const ucharint threshold = (ucharint)m_threshold;
	m_current.clear();
	for (ulongint c=findAtLeast(green, 0, m_cols, threshold); c<m_cols; c=findAtLeast(green, c, m_cols, threshold)) {
		ulongint start = c;
		c = findBelow(green, c, m_cols, threshold);
		m_current.push_back({start, c - 1, NONE});
	}

	// Each run joins the regions of the runs above it that it touches at an
	// edge or a corner, or begins a region of its own.  Both rows' runs go
	// from left to right, so the runs above are walked once.
	size_t above = 0;
	for (Run& run : m_current) {
		while (above < m_previous.size() && m_previous[above].end + 1 < run.start) {
			above++;
		}
		for (size_t k=above; k<m_previous.size() && m_previous[k].start <= run.end + 1; k++) {
			run.region = run.region == NONE ? root(m_previous[k].region) : join(run.region, m_previous[k].region);
		}
		if (run.region == NONE) {
			run.region = m_regions.size();
			m_regions.push_back({run.region, row, row, run.start, run.end, 0, false, 0});
		}
		Region& region = m_regions[root(run.region)];
		region.firstColumn = std::min(region.firstColumn, run.start);
		region.lastColumn  = std::max(region.lastColumn, run.end);
		region.lastRow     = row;
		region.area       += run.end - run.start + 1;
		region.side        = region.side || run.start < SIDE || run.end + SIDE >= m_cols;
		region.seen        = row + 1;
	}

	// What the row above held and this row does not continue is finished.
	close(m_previous, row + 1);

	std::swap(m_previous, m_current);
	m_rows++;
}


void HoleStream::close(const std::vector<Run>& runs, ulongint seen) {
	for (const Run& run : runs) {
		Region& region = m_regions[root(run.region)];
		if (region.seen >= seen) {
			continue;   // continued, or finished already
		}
		region.seen = seen;
		if (!region.side && region.area > m_minArea) {
			m_finished.push_back({region.firstRow, region.firstColumn,
				region.lastRow - region.firstRow, region.lastColumn - region.firstColumn,
				region.area});
		}
	}
}


void HoleStream::finish(void) {
	close(m_previous, m_rows + 1);
	m_previous.clear();
}


std::vector<HoleBox> HoleStream::take(void) {
	std::vector<HoleBox> taken;
	taken.swap(m_finished);
	return taken;
}

} // end of namespace rip

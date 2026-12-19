//
// Description:   Finding the holes of an image while its rows are still
//                coming in.
//

#ifndef _HOLESTREAM_H_INCLUDED
#define _HOLESTREAM_H_INCLUDED

#include "HoleInfo.h"
#include "Utilities.h"

#include <cstddef>

#include <vector>

namespace rip {

//
// HoleBox -- A region of the image by the box around it, as the parser
//     measures a hole: its first row and column, counted from 0 at the top
//     left of the image, its length and width as the last row and column
//     less the first, and its area in pixels.
//

struct HoleBox {
	ulongint row;
	ulongint column;
	ulongint length;
	ulongint width;
	ulongint area;
};


//
// HoleStream -- Finds the holes of an image fed a row at a time from the
//     top, before the image is whole: the regions of light pixels, joined
//     at an edge or a corner, that keep off both sides of the image (the
//     margins beside the paper reach them) and are larger than `minArea`
//     pixels (dust is not).  A region is finished once a row arrives that
//     does not continue it, or at finish(), and is offered by take().
//
//     What RollImage::analyze makes of the same pixels may differ: it
//     reads the margins more closely, splits tears from holes, and sets
//     aside holes off the tracker grid.  This is a first sight of them.
//

class HoleStream {
	public:
		// A stream of rows `cols` pixels wide, whose pixels are light from
		// `threshold` up, as RollImage::beginGreenChannel takes them.
		HoleStream(ulongint cols, int threshold, ulongint minArea = 100);

		// Takes the next row: `cols` green values at `green`.
		// Precondition: finish() has not been called.
		// Complexity: O(cols), amortised.
		void addRow(const ucharint* green);

		// Ends the image: the regions the last row holds are finished too.
		void finish(void);

		// The holes finished since the last call, in the order they
		// finished, and none of them again.
		std::vector<HoleBox> take(void);

		// The number of rows taken so far.
		ulongint rows(void) const { return m_rows; }

	private:
		// A run of light pixels within a row, from `start` to `end`, and the
		// region it belongs to.
		struct Run { ulongint start; ulongint end; size_t region; };

		// A region of light pixels as far as it has been read.  `parent`
		// is a union-find link: a region joined to another points to it.
		struct Region {
			size_t parent;
			ulongint firstRow, lastRow, firstColumn, lastColumn, area;
			bool side;          // whether it reaches either side of the image
			ulongint seen;      // the last row whose runs belong to it, plus 1
		};

		size_t root(size_t region);
		size_t join(size_t a, size_t b);
		void   close(const std::vector<Run>& runs, ulongint row);

		ulongint m_cols;
		int m_threshold;
		ulongint m_minArea;
		ulongint m_rows = 0;
		std::vector<Region> m_regions;
		std::vector<Run> m_previous;
		std::vector<Run> m_current;
		std::vector<HoleBox> m_finished;
};

} // end of namespace rip

#endif /* _HOLESTREAM_H_INCLUDED */

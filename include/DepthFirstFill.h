//
// Description:   A flood fill over the eight neighbours of each pixel,
//                without recursion.
//

#ifndef _DEPTHFIRSTFILL_H_INCLUDED
#define _DEPTHFIRSTFILL_H_INCLUDED

#include <cstddef>
#include <vector>

namespace rip {

//
// depthFirstFill -- Offers visit(r, c) the pixel (r, c) and then, depth
//     first, every pixel it can reach through pixels visit() claims: the
//     eight neighbours of a claimed pixel, from top left to bottom right,
//     each one's own neighbours before the next.  Nothing above row 0 or
//     left of column 0 is offered; visit() must turn away what lies past
//     the last row or column.  visit(r, c) claims a pixel by returning
//     true, and must not claim one twice.  The order is that of the
//     recursive fill this replaces, whose depth ran a thread with a small
//     stack, such as a browser's worker, out of it.
//     Complexity: O(n) offers and O(n) space, where n is the number of
//     pixels claimed.
//

template <class Index, class Visit>
void depthFirstFill(Index r, Index c, Visit visit) {
	static const int dr[8] = { -1, -1, -1,  0,  0,  1,  1,  1 };
	static const int dc[8] = { -1,  0,  1, -1,  1, -1,  0,  1 };
	struct Frame { Index r; Index c; int next; };

	if (!visit(r, c)) {
		return;
	}
	std::vector<Frame> stack(1, Frame{r, c, 0});
	while (!stack.empty()) {
		Frame& top = stack.back();
		if (top.next == 8) {
			stack.pop_back();
			continue;
		}
		int k = top.next++;
		if ((dr[k] < 0 && top.r == 0) || (dc[k] < 0 && top.c == 0)) {
			continue;
		}
		Index nr = top.r + dr[k];
		Index nc = top.c + dc[k];
		if (visit(nr, nc)) {
			stack.push_back(Frame{nr, nc, 0});
		}
	}
}

} // end of namespace rip

#endif /* _DEPTHFIRSTFILL_H_INCLUDED */

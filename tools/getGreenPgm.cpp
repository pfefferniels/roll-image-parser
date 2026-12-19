//
// Programmer:    Craig Stuart Sapp <craig@ccrma.stanford.edu>
// Creation Date: Sat Feb 17 20:04:29 PST 2018
// Last Modified: Sat Feb 17 20:04:31 PST 2018
// Filename:      getGreenPgm.cpp
// Web Address:   
// Syntax:        C++
// vim:           ts=3:nowrap:ft=text
//
// Description:   Extract green channel to a PGM format image.
//

#include "RollImage.h"

#include <vector>

using namespace std;
using namespace rip;

///////////////////////////////////////////////////////////////////////////

int main(int argc, char** argv) {
	if (argc != 2) {
		cerr << "Usage: getGreenPgm file.tiff\n";
		exit(1);
	}

	TiffFile tiff;
	if (!tiff.open(argv[1])) {
		cerr << "Input filename " << argv[1] << " cannot be opened" << endl;
		exit(1);
	}

	ulongint rows = tiff.getRows();
	ulongint cols = tiff.getCols();

	cout << "P2" << endl;
	cout << cols << " " << rows << endl;
	cout << 255 << endl;

	std::vector<ucharint> green(cols);
	for (ulongint r=0; r<rows; r++) {
		tiff.readGreenRow(r, green.data());
		for (ulongint c=0; c<cols; c++) {
			cout << (int)green[c];
			if (c < cols - 1) {
				cout << ' ';
			}
		}
		cout << endl;
	}

	return 0;
}




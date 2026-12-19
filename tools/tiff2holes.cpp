//
// Programmer:    Craig Stuart Sapp <craig@ccrma.stanford.edu>
// Creation Date: Sun Nov 26 08:10:23 PST 2017
// Last Modified: Thu Mar  5 09:56:35 PST 2020
// Filename:      tiff2holes.cpp
// Web Address:
// Syntax:        C++
// vim:           ts=3:nowrap:ft=text
//
// Description:   Identify holes in TIFF images of piano rolls.  The same
//                program as markholes.cpp, but this one does not do analytic
//                markup of the copy of the input image.
// Options:
//     -r         Assume a Red Welte-Mignon piano roll (T-100). (currently hard-wired on until more roll types implemented)
//     -g         Assume a Green Welte-Mignon piano roll (T-98).
//     -l         Assume a Welte-Mignon (Deluxe) Licensee piano roll.
//     -a         Assume an Ampico [A] (older) piano roll, but option not yet active.
//     -b         Assume an Ampico B (newer) piano roll, but option not yet active.
//     -d         Assume a Duo-Art piano roll, but option not yet active.
//     --65       Assume a 65-note Duo-art universal piano roll
//     --88       Assume a 88-note roll
//     -t         Set the paper/hole brightness boundary (from 0-255, with 249 being the default).
//     --aspect   Set the maximum hole width/length before it is read as a tear (default 1.25).
//     --dpi      The resolution of the scan along the roll, which the analysis reports (default 300.25).
//     --json     Write the analysis as JSON (see RollImage::printHoleAnalysis) rather than ATON.
//

#include "RollImage.h"
#include "Options.h"

#include <stdexcept>
#include <vector>

using namespace std;
using namespace rip;

///////////////////////////////////////////////////////////////////////////

int main(int argc, char** argv) {
	Options options;
	options.define("r|red|red-welte|welte-red=b", "Assume Red-Welte (T-100) piano roll");
	options.define("g|green|green-welte|welte-green=b", "Assume Green-Welte (T-98) piano roll");
	options.define("l|licensee|licensee-welte|welte-licensee=b", "Assume Welte-Mignon (Deluxe) Licensee piano roll");
	options.define("a|ampico=b", "Assume Ampico [A] piano roll (option not active yet)");
	options.define("b|ampico-b=b", "Assume Ampico B piano roll (option not active yet)");
	options.define("d|duo-art=b", "Assume Aeolean Duo-Art piano roll (option not active yet)");
	options.define("5|65|65-note|65-hole=b", "Assume 65-note roll");
	options.define("8|88|88-note|88-hole=b", "Assume 88-note roll");
	options.define("t|threshold=i:249", "Brightness threshold for hole/paper separation");
	options.define("aspect=d:1.25", "Maximum hole width/length before it is read as a tear");
	options.define("dpi=d:300.25", "Resolution of the scan along the roll, in pixels an inch");
	options.define("json=b", "Write the analysis as JSON rather than ATON");
	options.process(argc, argv);

	if (options.getArgCount() != 1) {
		cerr << "Usage: tiff2holes [-rt] file.tiff > analysis.txt" << endl;
		cerr << "file.tiff must be a 24-bit color image, uncompressed" << endl;
		exit(1);
	}

	RollImage roll;
	if (!roll.open(options.getArg(1))) {
		cerr << "Input filename " << options.getArg(1) << " cannot be opened" << endl;
		exit(1);
	}

	if (options.getBoolean("red-welte")) {
		roll.setRollTypeRedWelte();
	} else if (options.getBoolean("green-welte")) {
		roll.setRollTypeGreenWelte();
	} else if (options.getBoolean("licensee-welte")) {
		roll.setRollTypeLicensee();
	} else if (options.getBoolean("65-note")) {
		roll.setRollType65Note();
	} else if (options.getBoolean("88-note")) {
		roll.setRollType88Note();
	} else {
		cerr << "A Roll type is required:" << endl;
		cerr << "   -r   == for red Welte rolls"   << endl;
		cerr << "   -g   == for green Welte rolls" << endl;
		cerr << "   -l   == for Welte Licensee rolls" << endl;
		cerr << "   --65 == for 65-note rolls"     << endl;
		cerr << "   --88 == for 88-note rolls"     << endl;
		exit(1);
	}

	int threshold = options.getInteger("threshold");

	// The default suits a scan whose pixels respond alike in both directions.
	// A one-bit scanner that slices generously blooms holes across the sensor
	// without lengthening them along the transport, which reads as a tear.
	roll.setAspectRatioThreshold(options.getDouble("aspect"));
	roll.setLengthDpi(options.getDouble("dpi"));

	try {
		roll.setDebugOn();
		roll.setWarningOn();
		roll.loadGreenChannel(threshold);
		roll.analyze();
		if (options.getBoolean("json")) {
			roll.printHoleAnalysis(cout);
		} else {
			roll.printRollImageProperties();
		}
	} catch (const std::exception& e) {
		cerr << "tiff2holes: " << e.what() << endl;
		return 1;
	}

	return 0;
}


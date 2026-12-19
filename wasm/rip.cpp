//
// Description:   The parser's way in from WebAssembly: it takes the green
//                channel of a scan a row at a time from memory, rather than
//                a TIFF from disk, so that a browser can feed it from
//                whatever it reads the scan from, and gives the analysis as
//                RollImage::printHoleAnalysis writes it.
//
// Use: rip_begin, then rip_load_row for each row from 0 on, having written
// its green values where rip_begin pointed, then rip_analyse, then rip_end.
// A function that fails returns null and leaves the reason with rip_error.
// One image at a time.
//

#include "RollImage.h"

#include <emscripten/emscripten.h>

#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace rip;

namespace {

std::unique_ptr<RollImage> roll;
std::vector<ucharint> row;     // where the caller writes a row
std::string analysis;          // the last analysis
std::string error;             // why the last call failed

// The roll types, in the order of tiff2holes's options.
enum RollType { RED_WELTE = 0, GREEN_WELTE = 1, LICENSEE = 2, NOTE_65 = 3, NOTE_88 = 4 };

void setRollType(RollImage& image, int type) {
	switch (type) {
		case RED_WELTE:   image.setRollTypeRedWelte();   break;
		case GREEN_WELTE: image.setRollTypeGreenWelte(); break;
		case LICENSEE:    image.setRollTypeLicensee();   break;
		case NOTE_65:     image.setRollType65Note();     break;
		case NOTE_88:     image.setRollType88Note();     break;
		default: throw std::invalid_argument("unknown roll type " + std::to_string(type));
	}
}

} // end anonymous namespace

extern "C" {

//
// rip_begin -- Begins an image of `rows` × `cols` pixels, whose green values
//     count as light through a hole from `threshold` up, and drops the one
//     before.  Returns where the caller writes the green values of each
//     row, `cols` bytes; the place stays the same until rip_end, though the
//     memory it lies in may be replaced as it grows.
//

EMSCRIPTEN_KEEPALIVE
ucharint* rip_begin(unsigned rows, unsigned cols, int threshold) {
	try {
		roll.reset();
		roll.reset(new RollImage);
		row.assign(cols, 0);
		roll->beginGreenChannel(rows, cols, threshold);
		return row.data();
	} catch (const std::exception& e) {
		error = e.what();
		roll.reset();
		return nullptr;
	}
}

//
// rip_load_row -- Takes the green values written where rip_begin pointed as
//     row `index` of the image.  Precondition: the rows before it were
//     loaded.  Returns 1, or 0 on failure.
//

EMSCRIPTEN_KEEPALIVE
int rip_load_row(unsigned index) {
	try {
		if (!roll) { throw std::logic_error("no image begun"); }
		roll->loadGreenRow(index, row.data());
		return 1;
	} catch (const std::exception& e) {
		error = e.what();
		return 0;
	}
}

//
// rip_analyse -- Analyses the image as a roll of type `rollType` (see
//     RollType), reading a hole wider than `aspect` times its length as
//     torn paper, of a scan of `dpi` pixels an inch along the roll, and
//     returns the analysis as JSON.  The text lasts until
//     the next call.  Writes the steps of the analysis to stderr as they
//     begin, as "STEP n: name".
//

EMSCRIPTEN_KEEPALIVE
const char* rip_analyse(int rollType, double aspect, double dpi) {
	try {
		if (!roll) { throw std::logic_error("no image begun"); }
		setRollType(*roll, rollType);
		roll->setAspectRatioThreshold(aspect);
		roll->setLengthDpi(dpi);
		roll->setDebugOn();
		roll->setWarningOn();
		roll->analyze();
		std::ostringstream out;
		roll->printHoleAnalysis(out);
		analysis = out.str();
		return analysis.c_str();
	} catch (const std::exception& e) {
		error = e.what();
		return nullptr;
	}
}

// Why the last call that failed did.
EMSCRIPTEN_KEEPALIVE
const char* rip_error(void) {
	return error.c_str();
}

// Frees the image and the analysis.
EMSCRIPTEN_KEEPALIVE
void rip_end(void) {
	roll.reset();
	std::vector<ucharint>().swap(row);
	std::string().swap(analysis);
}

} // extern "C"

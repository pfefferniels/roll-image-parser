//
// Description:   The analysis of a roll image as JSON.
//

#include "RollImage.h"
#include "JsonWriter.h"
#include "TearInfo.h"

#include <ctime>
#include <string>

namespace rip {

// The software, as the analysis names it.  A build may give its version.
#ifndef ROLL_IMAGE_PARSER_VERSION
#define ROLL_IMAGE_PARSER_VERSION __DATE__ " " __TIME__
#endif
static const char* const SOFTWARE_NAME = "https://github.com/pfefferniels/roll-image-parser";

// The resolution along the roll that every scan is taken to have.
static const double LENGTH_DPI = 300.25;


// Now, in ISO 8601 and UTC.
static std::string isoNow(void) {
	std::time_t now = std::time(nullptr);
	char text[32];
	std::strftime(text, sizeof(text), "%Y-%m-%dT%H:%M:%SZ", std::gmtime(&now));
	return text;
}


// The bounding box of a hole or tear, as members of the current object.
static void writeBox(JsonWriter& json, const HoleInfo& hole) {
	json.key("row").value(hole.origin.first)
		.key("column").value(hole.origin.second)
		.key("length").value(hole.width.first)
		.key("width").value(hole.width.second)
		.key("area").value(hole.area);
}


// A hole, as an object.  A hole that heads a note has `noteOff`, the row
// where the note ends.
static void writeHole(JsonWriter& json, const HoleInfo& hole, bool onTrack) {
	json.beginObject();
	writeBox(json, hole);
	json.key("centroidRow").value(hole.centroid.first)
		.key("centroidColumn").value(hole.centroid.second)
		.key("perimeter").value(hole.perimeter)
		.key("circularity").value(hole.circularity);
	if (onTrack) {
		json.key("track").value(hole.track);
	}
	if (hole.attack) {
		json.key("noteOff").value(hole.offtime);
	}
	if (!hole.reason.empty()) {
		json.key("reason").value(hole.reason);
	}
	json.endObject();
}


static void writeTears(JsonWriter& json, const std::vector<TearInfo*>& tears) {
	json.beginArray();
	for (const TearInfo* tear : tears) {
		json.beginObject();
		writeBox(json, *tear);
		json.endObject();
	}
	json.endArray();
}


std::ostream& RollImage::printHoleAnalysis(std::ostream& out) {
	JsonWriter json(out);
	json.beginObject();

	json.key("software").beginObject()
		.key("name").value(SOFTWARE_NAME)
		.key("version").value(ROLL_IMAGE_PARSER_VERSION)
		.endObject();
	json.key("date").value(isoNow());
	std::string druid = getDruid();
	if (!druid.empty()) {
		json.key("druid").value(druid);
	}
	json.key("rollType").value(getRollType());
	json.key("threshold").value(getThreshold());
	json.key("greenMD5").value(getDataMD5Sum());

	json.key("image").beginObject()
		.key("width").value(getCols())
		.key("length").value(getRows())
		.key("dpi").value(LENGTH_DPI)
		.endObject();
	json.key("paper").beginObject()
		.key("width").value(getAverageRollWidth())
		.key("hardMarginBass").value(getHardMarginLeftWidth())
		.key("hardMarginTreble").value(getHardMarginRightWidth())
		.endObject();
	json.key("trackerGrid").beginObject()
		.key("separation").value(holeSeparation)
		.key("offset").value(holeOffset)
		.endObject();

	json.key("holes").beginArray();
	for (const HoleInfo* hole : holes) {
		if (hole->isMusicHole()) {
			writeHole(json, *hole, true);
		}
	}
	json.endArray();

	json.key("setAside").beginArray();
	for (const HoleInfo* hole : badHoles) {
		writeHole(json, *hole, false);
	}
	json.endArray();

	json.key("tears").beginObject();
	json.key("bass");
	writeTears(json, bassTears);
	json.key("treble");
	writeTears(json, trebleTears);
	json.endObject();

	json.endObject();
	return out << '\n';
}

} // end of namespace rip

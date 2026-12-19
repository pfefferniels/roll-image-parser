#include "Test.h"
#include "JsonWriter.h"

#include <cmath>
#include <cstdlib>
#include <limits>
#include <sstream>
#include <string>

using rip::JsonWriter;

TEST(json_puts_commas_between_members_and_elements) {
	std::ostringstream out;
	JsonWriter(out).beginObject()
		.key("a").value(1)
		.key("b").beginArray().value(true).value("x").beginObject().endObject().endArray()
		.key("c").beginArray().endArray()
		.endObject();
	CHECK_EQUAL(out.str(), std::string("{\"a\":1,\"b\":[true,\"x\",{}],\"c\":[]}"));
}

TEST(json_writes_an_empty_object) {
	std::ostringstream out;
	JsonWriter(out).beginObject().endObject();
	CHECK_EQUAL(out.str(), std::string("{}"));
}

TEST(json_escapes_what_strings_cannot_hold) {
	std::ostringstream out;
	JsonWriter(out).value(std::string("a\"b\\c\nd\x01") + "é");
	CHECK_EQUAL(out.str(), std::string("\"a\\\"b\\\\c\\nd\\u0001é\""));
}

TEST(json_writes_integers_without_a_fraction) {
	std::ostringstream out;
	JsonWriter(out).beginArray().value(13330.0).value(-2.0).value(0.0)
		.value(164167ul).value(4294967296ull).endArray();
	CHECK_EQUAL(out.str(), std::string("[13330,-2,0,164167,4294967296]"));
}

TEST(json_numbers_read_back_as_the_same_double) {
	const double numbers[] = {0.1, 37.79393939393, 1.0 / 3.0, 3904.1534, 6.4334217e-12, 1e300};
	for (double number : numbers) {
		std::ostringstream out;
		JsonWriter(out).value(number);
		CHECK_EQUAL(std::strtod(out.str().c_str(), nullptr), number);
	}
}

TEST(json_writes_what_is_not_finite_as_null) {
	std::ostringstream out;
	JsonWriter(out).beginArray()
		.value(std::numeric_limits<double>::quiet_NaN())
		.value(std::numeric_limits<double>::infinity())
		.endArray();
	CHECK_EQUAL(out.str(), std::string("[null,null]"));
}

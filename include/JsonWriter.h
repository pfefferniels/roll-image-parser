//
// Description:   Writes a JSON value to a stream, piece by piece.
//

#ifndef _JSONWRITER_H_INCLUDED
#define _JSONWRITER_H_INCLUDED

#include <iosfwd>
#include <string>
#include <vector>

namespace rip {

//
// JsonWriter -- Writes one JSON value to a stream as its pieces are given:
//     the writer puts the commas between members and elements.  Within an
//     object each value is preceded by key(); the calls must nest as the
//     value does, and the value is complete when every object and array
//     begun has ended.  Numbers are written so that they read back as the
//     same double, integers without a fraction; a number that is not
//     finite, which JSON cannot spell, is written as null.
//
//     Example: writer.beginObject().key("holes").beginArray().value(1)
//     .endArray().endObject() writes {"holes":[1]}.
//

class JsonWriter {
	public:
		// A writer of one value to `out`, which must outlive it.
		explicit JsonWriter(std::ostream& out);

		JsonWriter& beginObject(void);
		JsonWriter& endObject(void);
		JsonWriter& beginArray(void);
		JsonWriter& endArray(void);

		// The key of the next member of the current object.
		JsonWriter& key(const std::string& name);

		JsonWriter& value(double number);
		JsonWriter& value(int number);
		JsonWriter& value(unsigned long number);
		JsonWriter& value(unsigned long long number);
		JsonWriter& value(bool truth);
		JsonWriter& value(const std::string& text);
		JsonWriter& value(const char* text);

	private:
		// Puts the comma that separates this from the previous element, if any.
		void separate(void);
		void writeString(const std::string& text);

		std::ostream& m_out;
		// For each open object or array: whether it has no element yet.
		std::vector<bool> m_empty;
		// Whether a key was just written, so that its value needs no comma.
		bool m_afterKey;
};

} // end of namespace rip

#endif /* _JSONWRITER_H_INCLUDED */

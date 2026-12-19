//
// Description:   Writes a JSON value to a stream, piece by piece.
//

#include "JsonWriter.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ostream>

namespace rip {

JsonWriter::JsonWriter(std::ostream& out) : m_out(out), m_afterKey(false) { }


void JsonWriter::separate(void) {
	if (m_afterKey) {
		m_afterKey = false;
		return;
	}
	if (!m_empty.empty()) {
		if (!m_empty.back()) {
			m_out << ',';
		}
		m_empty.back() = false;
	}
}


JsonWriter& JsonWriter::beginObject(void) {
	separate();
	m_out << '{';
	m_empty.push_back(true);
	return *this;
}


JsonWriter& JsonWriter::endObject(void) {
	m_out << '}';
	m_empty.pop_back();
	return *this;
}


JsonWriter& JsonWriter::beginArray(void) {
	separate();
	m_out << '[';
	m_empty.push_back(true);
	return *this;
}


JsonWriter& JsonWriter::endArray(void) {
	m_out << ']';
	m_empty.pop_back();
	return *this;
}


JsonWriter& JsonWriter::key(const std::string& name) {
	separate();
	writeString(name);
	m_out << ':';
	m_afterKey = true;
	return *this;
}


JsonWriter& JsonWriter::value(double number) {
	separate();
	if (!std::isfinite(number)) {
		m_out << "null";
		return *this;
	}
	// The fewest significant digits that read back as the same double.
	char text[32];
	for (int digits=15; digits<=17; digits++) {
		std::snprintf(text, sizeof(text), "%.*g", digits, number);
		if (std::strtod(text, nullptr) == number) {
			break;
		}
	}
	m_out << text;
	return *this;
}


JsonWriter& JsonWriter::value(int number) {
	separate();
	m_out << number;
	return *this;
}


JsonWriter& JsonWriter::value(unsigned long number) {
	separate();
	m_out << number;
	return *this;
}


JsonWriter& JsonWriter::value(unsigned long long number) {
	separate();
	m_out << number;
	return *this;
}


JsonWriter& JsonWriter::value(bool truth) {
	separate();
	m_out << (truth ? "true" : "false");
	return *this;
}


JsonWriter& JsonWriter::value(const std::string& text) {
	separate();
	writeString(text);
	return *this;
}


JsonWriter& JsonWriter::value(const char* text) {
	return value(std::string(text));
}


void JsonWriter::writeString(const std::string& text) {
	static const char hex[] = "0123456789abcdef";
	m_out << '"';
	// Each character as itself, but for the quote, the backslash and the
	// control characters, which JSON escapes.
	for (unsigned char c : text) {
		switch (c) {
			case '"':  m_out << "\\\""; break;
			case '\\': m_out << "\\\\"; break;
			case '\n': m_out << "\\n";  break;
			case '\r': m_out << "\\r";  break;
			case '\t': m_out << "\\t";  break;
			default:
				if (c < 0x20) {
					m_out << "\\u00" << hex[c >> 4] << hex[c & 0xf];
				} else {
					m_out << c;
				}
		}
	}
	m_out << '"';
}

} // end of namespace rip

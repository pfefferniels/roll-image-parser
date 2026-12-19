#include "Test.h"
#include "CheckSum.h"

#include <cstring>
#include <string>

namespace {

void append(MD5Digest& digest, const char* text) {
	digest.append(reinterpret_cast<const unsigned char*>(text), std::strlen(text));
}

std::string md5(const char* text) {
	MD5Digest digest;
	append(digest, text);
	return digest.hex();
}

} // end of anonymous namespace

// The test suite of RFC 1321.
TEST(md5_digests_the_rfc_suite) {
	CHECK_EQUAL(MD5Digest().hex(), std::string("d41d8cd98f00b204e9800998ecf8427e"));
	CHECK_EQUAL(md5("a"), std::string("0cc175b9c0f1b6a831c399e269772661"));
	CHECK_EQUAL(md5("abc"), std::string("900150983cd24fb0d6963f7d28e17f72"));
	CHECK_EQUAL(md5("message digest"), std::string("f96b697d7cb7938d525a2f31aaf161d0"));
	CHECK_EQUAL(md5("12345678901234567890123456789012345678901234567890123456789012345678901234567890"),
		std::string("57edf4a22be3c955ac49da2e2107b67a"));
}

TEST(md5_of_pieces_is_md5_of_the_whole) {
	MD5Digest digest;
	append(digest, "mess");
	append(digest, "");
	append(digest, "age digest");
	CHECK_EQUAL(digest.hex(), md5("message digest"));
}

TEST(md5_goes_on_after_hex) {
	MD5Digest digest;
	append(digest, "a");
	CHECK_EQUAL(digest.hex(), md5("a"));
	append(digest, "bc");
	CHECK_EQUAL(digest.hex(), md5("abc"));
}

TEST(crc32_is_what_cksum_prints) {
	CHECK_EQUAL(CheckSum::crc32("This is a test.\n", 16), 2711662207u);
	CHECK_EQUAL(CheckSum::crc32("", 0), 4294967295u);
}

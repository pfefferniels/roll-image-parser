//
// Description:   A minimal unit-test harness: TEST(name) defines a test,
//                CHECK and its kin report a failed expectation, and
//                main() in TestMain.cpp runs every test and fails if any
//                expectation did.
//

#ifndef _TEST_H_INCLUDED
#define _TEST_H_INCLUDED

#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace test {

struct Case {
	const char* name;
	std::function<void(void)> run;
};

// The tests defined so far, in the order of their definition within a file.
inline std::vector<Case>& cases(void) {
	static std::vector<Case> all;
	return all;
}

// The number of expectations that failed so far.
inline int& failures(void) {
	static int count = 0;
	return count;
}

// Reports a failed expectation at file:line.
inline void fail(const char* file, int line, const std::string& what) {
	std::cerr << file << ":" << line << ": failed: " << what << std::endl;
	failures()++;
}

struct Registration {
	Registration(const char* name, std::function<void(void)> run) {
		cases().push_back(Case{name, run});
	}
};

} // end of namespace test

#define TEST_CONCAT2(a, b) a##b
#define TEST_CONCAT(a, b) TEST_CONCAT2(a, b)

#define TEST(name) \
	static void name(void); \
	static test::Registration TEST_CONCAT(registration_, name)(#name, name); \
	static void name(void)

#define CHECK(condition) \
	do { if (!(condition)) test::fail(__FILE__, __LINE__, #condition); } while (0)

#define CHECK_EQUAL(actual, expected) \
	do { \
		auto test_actual = (actual); \
		auto test_expected = (expected); \
		if (!(test_actual == test_expected)) { \
			std::ostringstream test_message; \
			test_message << #actual << " == " << #expected << " (was " << test_actual << ")"; \
			test::fail(__FILE__, __LINE__, test_message.str()); \
		} \
	} while (0)

#define CHECK_THROWS(expression, type) \
	do { \
		bool test_threw = false; \
		try { (void)(expression); } catch (const type&) { test_threw = true; } \
		if (!test_threw) test::fail(__FILE__, __LINE__, #expression " throws " #type); \
	} while (0)

#include <sstream>

#endif /* _TEST_H_INCLUDED */

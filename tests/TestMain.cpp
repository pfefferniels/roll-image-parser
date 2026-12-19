//
// Description:   Runs every unit test and exits with a failure status if
//                any expectation failed.
//

#include "Test.h"

#include <exception>

int main(void) {
	for (const test::Case& c : test::cases()) {
		int before = test::failures();
		try {
			c.run();
		} catch (const std::exception& e) {
			test::fail(c.name, 0, std::string("threw ") + e.what());
		}
		std::cerr << (test::failures() == before ? "ok   " : "FAIL ") << c.name << std::endl;
	}
	std::cerr << test::cases().size() << " tests, " << test::failures() << " failed expectations" << std::endl;
	return test::failures() == 0 ? 0 : 1;
}

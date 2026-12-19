//
// Description:   Throwing an error whose message is put together as a
//                stream would put it.
//

#ifndef _FAIL_H_INCLUDED
#define _FAIL_H_INCLUDED

#include <initializer_list>
#include <sstream>
#include <stdexcept>

namespace rip {

//
// fail -- Throws std::runtime_error whose message is `parts` written one
//     after the other to a stream.  Example: fail("found tag ", id) throws
//     "found tag 273" where id is 273.
//

template<class... Parts>
[[noreturn]] void fail(const Parts&... parts) {
	std::ostringstream message;
	(void)std::initializer_list<int>{(message << parts, 0)...};
	throw std::runtime_error(message.str());
}

} // end of namespace rip

#endif /* _FAIL_H_INCLUDED */

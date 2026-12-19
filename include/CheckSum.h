//
// Programmer:    Craig Stuart Sapp <craig@ccrma.stanford.edu>
// Creation Date: Mon Feb 14 07:40:03 PST 2011
// Last Modified: Tue Dec 19 19:42:04 PST 2017
// Filename:      CheckSum.h
// Syntax:        C++ 
//
// Description:   Handles calculating checksums in various formats.
//                Currently CRC32 (cksum command)
//                Currently MD5   (md5sum command)
//

#ifndef _CHECKSUM_H_INCLUDED
#define _CHECKSUM_H_INCLUDED

#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

struct MD5_CTX {              // MD5 context
   uint32_t state[4];         // state (ABCD)
   uint32_t count[2];         // number of bits, modulo 2^64 (lsb first)
   unsigned char buffer[64];  // input buffer 
};

class CheckSum {
   public:
                    CheckSum             (void);
                   ~CheckSum             ();

      // The checksum that `cksum` prints for the `length` bytes at `buf`.
      static uint32_t      crc32     (const char* buf, int length);

      // equivalent to the md5sum output by "md5sum" command:
      string               getMD5Sum (const string& data);
      void                 getMD5Sum (ostream& out, stringstream& data);

   protected:

      // md5sum calculation functions
      static void MD5Init      (MD5_CTX *context);
      static void MD5Update    (MD5_CTX *context, unsigned char *input, 
                                unsigned int inputLen);
      static void MD5Final     (unsigned char digest[16], MD5_CTX *context);
      static void MD5Transform (uint32_t state[4], 
                                unsigned char block[64]);
      static void Encode       (unsigned char *output, uint32_t *input, 
                                unsigned int len);
      static void Decode       (uint32_t *output, unsigned char *input, 
                                unsigned int len);

};


//
// MD5Digest -- The MD5 digest of a sequence of bytes given in pieces, as
//     md5sum would print it for the bytes concatenated.
//

class MD5Digest : private CheckSum {
	public:
		// Begins the digest of an empty sequence.
		MD5Digest(void);

		// Appends the `length` bytes at `data` to the sequence.
		// Complexity: O(length).
		void append(const unsigned char* data, size_t length);

		// Returns the digest of the sequence so far, as 32 lowercase
		// hexadecimal digits.  More bytes may be appended afterwards.
		std::string hex(void) const;

	private:
		MD5_CTX m_context;
};

#endif  /* _CHECKSUM_H_INCLUDED */




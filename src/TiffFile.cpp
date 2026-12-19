//
// Programmer:    Craig Stuart Sapp <craig@ccrma.stanford.edu>
// Creation Date: Thu Nov 23 11:47:47 PST 2017
// Last Modified: Sat Nov 25 18:24:51 PST 2017
// Filename:      TiffFile.cpp
// Web Address:
// Syntax:        C++;
// vim:           ts=3:nowrap:ft=text
//
// Description:   TIFF file parser.
//
// References:
//      https://web.archive.org/web/20160306201233/http://partners.adobe.com/public/developer/en/tiff/TIFF6.pdf (page 13)
//      https://www.loc.gov/preservation/digital/formats/content/tiff_tags.shtml
//      https://www.awaresystems.be/imaging/tiff/tifftags/compression.html
//


#include "TiffFile.h"

#include <stdexcept>
#include <string>


using namespace std;


namespace rip  {


//////////////////////////////
//
// TiffFile::TiffFile --
//

TiffFile::TiffFile(void) {

}



//////////////////////////////
//
// TiffFile::~TiffFile --
//

TiffFile::~TiffFile(void) {
	close();
}



//////////////////////////////
//
// TiffFile::close --
//

void TiffFile::close(void) {
	fstream::close();
	TiffHeader::clear();
}



//////////////////////////////
//
// TiffFile::open --
//

bool TiffFile::open(const string& filename) {
	if (is_open()) {
		close();
	}

	fstream::open(filename.c_str(), ios::binary | ios::in | ios::out);
	if (!is_open()) {
		cerr << "Input filename " << filename << " cannot be opened" << endl;
		return false;
	}

	m_filename = filename;
	return parseHeader(*this);
}



//////////////////////////////
//
// TiffFile::goToByteIndex --
//

bool TiffFile::goToByteIndex(ulonglongint offset) {
	if (offset <= (ulonglongint)0xffffffff) {
		seekg((ulongint)offset, ios::beg);
	} else {
		seekg((ulongint)0xffffffff, ios::beg);
		ulonglongint amount = offset - 0xffffffff;
		while (amount > (ulonglongint)0xffffffff) {
			seekg((ulongint)0xffffffff, ios::cur);
			amount -= (ulonglongint)0xffffffff;
		}
		if (amount > 0) {
			seekg((ulongint)amount, ios::cur);
		}
	}
	return true;
}



//////////////////////////////
//
// TiffFile::readLittleEndian2ByteUInt --
//

ushortint TiffFile::readLittleEndian2ByteUInt(void) {
	return rip::readLittleEndian2ByteUInt(*this);
}



//////////////////////////////
//
// TiffFile::read1UByte --
//

ucharint TiffFile::read1UByte(void) {
	return rip::read1UByte(*this);
}



//////////////////////////////
//
// TiffFile::readString --
//

string TiffFile::readString(ulongint count) {
	return rip::readString(*this, count);
}



//////////////////////////////
//
// TiffFile::readString -- Hard-coded to 24-bit pixels for now.
//

bool TiffFile::goToPixelIndex(ulonglongint pindex) {
	goToByteIndex(this->getDataOffset() + pindex * 3);
	return true;
}



//////////////////////////////
//
// TiffFile::goToRowColumnIndex -- Hard-coded to 24-bit pixels for now.
//

bool TiffFile::goToRowColumnIndex(ulongint rowindex, ulongint colindex) {
	ulonglongint offset = rowindex * 3 * this->getCols() + colindex * 3;
	goToByteIndex(this->getDataOffset() + offset);
	return true;
}



//////////////////////////////
//
// TiffFile::readGreenRow -- see TiffFile.h.
//

void TiffFile::readGreenRow(ulongint row, ucharint* green) {
	ulongint cols = this->getCols();
	int samples = this->isMonochrome() ? 1 : 3;
	m_rowBuffer.resize((size_t)cols * samples);
	this->goToByteIndex(this->getDataOffset() + (ulonglongint)row * cols * samples);
	this->read((char*)m_rowBuffer.data(), (std::streamsize)m_rowBuffer.size());
	if (!*this) {
		throw std::runtime_error("Cannot read row " + std::to_string(row) + " of " + m_filename);
	}
	// The green sample of each pixel, or its only one.
	int green_sample = samples == 3 ? 1 : 0;
	for (ulongint c=0; c<cols; c++) {
		green[c] = m_rowBuffer[(size_t)c * samples + green_sample];
	}
}



//////////////////////////////
//
// TiffFile::writeSamplesPerPixel -- 1 = monochrome, 3 = color.
//

bool TiffFile::writeSamplesPerPixel(int count) {
	return ((TiffHeader*)this)->writeSamplesPerPixel(*this, count);
}



//////////////////////////////
//
// TiffFile::writeDirectoryOffset --
//

void TiffFile::writeDirectoryOffset(ulonglongint offset) {
	((TiffHeader*)this)->writeDirectoryOffset(*this, offset);
}



//////////////////////////////
//
// TiffFile::getFilename --
//

std::string TiffFile::getFilename(void) {
	return m_filename;
}


} // end rip namespace




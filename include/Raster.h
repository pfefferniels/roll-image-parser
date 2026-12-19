//
// Description:   A two-dimensional array of values stored row after row in
//                one block, indexed as a vector of rows would be.
//

#ifndef _RASTER_H_INCLUDED
#define _RASTER_H_INCLUDED

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace rip {

//
// Raster -- A grid of `rows()` × `cols()` values of type T, row by row in
//     one contiguous block.  `raster[r][c]` and `raster.at(r).at(c)` reach
//     the value in row r and column c, as they would in a vector of rows,
//     without a separate allocation per row.  Copies are independent;
//     two rasters are equal when they have the same shape and values.
//

template <class T>
class Raster {
	public:

		//
		// RowOf -- The `size()` values of one row of a raster, which it
		//     refers to.  A Row is valid until the raster is reshaped or
		//     destroyed.  U is T or const T.
		//

		template <class U>
		class RowOf {
			public:
				RowOf(U* first, size_t size) : m_first(first), m_size(size) { }

				// The value in column c.  Precondition: c < size().
				U& operator[](size_t c) const { return m_first[c]; }

				// The value in column c.  Throws std::out_of_range if
				// c >= size().
				U& at(size_t c) const {
					if (c >= m_size) {
						throw std::out_of_range("Raster row: column out of range");
					}
					return m_first[c];
				}

				size_t size(void) const { return m_size; }
				U* begin(void) const { return m_first; }
				U* end(void) const { return m_first + m_size; }

			private:
				U* m_first;
				size_t m_size;
		};

		typedef RowOf<T> Row;
		typedef RowOf<const T> ConstRow;

		// An empty raster: no rows and no columns.
		Raster(void) : m_rows(0), m_cols(0) { }

		// A raster of `rows` × `cols` copies of `value`.
		// Complexity: O(rows × cols).
		Raster(size_t rows, size_t cols, const T& value = T())
			: m_rows(rows), m_cols(cols), m_values(rows * cols, value) { }

		// Makes this a raster of `rows` × `cols` copies of `value`.
		// Complexity: O(rows × cols).
		void assign(size_t rows, size_t cols, const T& value) {
			m_values.assign(rows * cols, value);
			m_rows = rows;
			m_cols = cols;
		}

		size_t rows(void) const { return m_rows; }
		size_t cols(void) const { return m_cols; }

		// Row r.  Precondition: r < rows().
		Row operator[](size_t r) { return Row(&m_values[r * m_cols], m_cols); }
		ConstRow operator[](size_t r) const { return ConstRow(&m_values[r * m_cols], m_cols); }

		// Row r.  Throws std::out_of_range if r >= rows().
		Row at(size_t r) {
			checkRow(r);
			return (*this)[r];
		}
		ConstRow at(size_t r) const {
			checkRow(r);
			return (*this)[r];
		}

		// The values, row after row.
		T* data(void) { return m_values.data(); }
		const T* data(void) const { return m_values.data(); }

		friend bool operator==(const Raster& a, const Raster& b) {
			return a.m_rows == b.m_rows && a.m_cols == b.m_cols && a.m_values == b.m_values;
		}
		friend bool operator!=(const Raster& a, const Raster& b) { return !(a == b); }

	private:
		void checkRow(size_t r) const {
			if (r >= m_rows) {
				throw std::out_of_range("Raster: row out of range");
			}
		}

		size_t m_rows;
		size_t m_cols;
		std::vector<T> m_values;
};

} // end of namespace rip

#endif /* _RASTER_H_INCLUDED */

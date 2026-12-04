//+------------------------------------------------------------------+
//|                                                EA31337 framework |
//|                                 Copyright 2016-2024, EA31337 Ltd |
//|                                        https://ea31337.github.io |
//+------------------------------------------------------------------+

/*
 * This file is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

/**
 * @file
 * IndicatorBufferValueStorage class.
 */

#ifndef __MQL__
// Allows the preprocessor to include a header file when it is needed.
#pragma once
#endif

// Includes.
#include "../../Refs.mqh"
#include "../ValueStorage.h"

/**
 * Holds buffers used to cache values calculated via OnCalculate methods.
 */
template <typename C>
class IndiBufferCache : public Dynamic {
 public:
  // Total number of calculated values.
  int prev_calculated;

  // Number of prices to use.
  int total;

  // Whether cache was initialized with price buffer.
  bool initialized;

  // Buffer to store input prices. Won't be deleted!
  ValueStorage<C> *price_buffer;

  // Buffer to store input open prices. Won't be deleted!
  ValueStorage<C> *price_open_buffer;

  // Buffer to store input high prices. Won't be deleted!
  ValueStorage<C> *price_high_buffer;

  // Buffer to store input low prices. Won't be deleted!
  ValueStorage<C> *price_low_buffer;

  // Buffer to store input close prices. Won't be deleted!
  ValueStorage<C> *price_close_buffer;

  // Buffers used for OnCalculate calculations.
  ARRAY(IValueStorage *, buffers);

  // Auxiliary caches related to this one.
  ARRAY(IndiBufferCache<C> *, subcaches);

  /**
   * Constructor.
   */
  IndiBufferCache(int _buffers_size = 0) {
    prev_calculated = 0;
    total = 0;
    initialized = false;
    // Price buffers are set later by SetPriceBuffer(). Until then they must not
    // be dereferenced (e.g. by GetTotal()), so they start as null pointers.
    price_buffer = NULL;
    price_open_buffer = NULL;
    price_high_buffer = NULL;
    price_low_buffer = NULL;
    price_close_buffer = NULL;
    Resize(_buffers_size);
  }

  /**
   * Destructor.
   */
  ~IndiBufferCache() {
    int i;

    for (i = 0; i < ArraySize(buffers); ++i) {
      if (buffers[i] != NULL) {
        delete buffers[i];
      }
    }

    for (i = 0; i < ArraySize(subcaches); ++i) {
      if (subcaches[i] != NULL) {
        delete subcaches[i];
      }
    }
  }

  /**
   * Returns size of the current price buffer.
   */
  int GetTotal() {
    return price_buffer != NULL ? ArraySize(PTR_TO_REF(price_buffer)) : ArraySize(PTR_TO_REF(price_open_buffer));
  }

  /**
   * Returns number of already calculated prices (bars).
   */
  int GetPrevCalculated() { return prev_calculated; }

  /**
   * Whether cache have any buffer.
   */
  bool HasBuffers() { return ArraySize(buffers) != 0; }

  /**
   * Returns number of added buffers.
   */
  int NumBuffers() { return ArraySize(buffers); }

  /**
   * Returns existing or new cache as a child of current one. Useful when indicator uses other indicators and requires
   * unique caches for them.
   */
  IndiBufferCache<C> *GetSubCache(int _idx) {
    if (_idx >= ArraySize(subcaches)) {
      ArrayResize(subcaches, _idx + 1, 10);
    }

    if (subcaches[_idx] == NULL) {
      subcaches[_idx] = new IndiBufferCache();
    }

    return subcaches[_idx];
  }

  /**
   * Add buffer of the given type. Usage: AddBuffer<NativeBuffer>()
   */
  template <typename T>
  int AddBuffer(int _num_buffers = 1) {
    IValueStorage *_ptr;

    while (_num_buffers-- > 0) {
      _ptr = new T();
      ArrayPushObject(buffers, _ptr);
    }

    return ArraySize(buffers) - 1;
  }

  /**
   * Returns given calculation buffer.
   */
  template <typename D>
  REF_TO(ValueStorage<D>)
  GetBuffer(int _index) {
    return PTR_TO_REF((ValueStorage<D> *)buffers[_index]);
  }

  /**
   * Returns main price buffer.
   */
  REF_TO(ValueStorage<C>) GetPriceBuffer() { return PTR_TO_REF(price_buffer); }

  /**
   * Returns given price buffer.
   */
  REF_TO(ValueStorage<C>) GetPriceBuffer(ENUM_APPLIED_PRICE _applied_price) {
    switch (_applied_price) {
      case PRICE_OPEN:
        return PTR_TO_REF(price_open_buffer);
      case PRICE_HIGH:
        return PTR_TO_REF(price_high_buffer);
      case PRICE_LOW:
        return PTR_TO_REF(price_low_buffer);
      case PRICE_CLOSE:
        return PTR_TO_REF(price_close_buffer);
      default:
        RUNTIME_ERROR("Applied price not supported!");
    }
    return PTR_TO_REF((ValueStorage<C> *)nullptr);
  }

  /**
   * Sets price buffer for later use.
   */
  void SetPriceBuffer(ValueStorage<C> &_price, int _total = 0) {
    price_buffer = &_price;

    if (_total == 0) {
      _total = _price.Size();
    }

    total = _total;

    // Cache is ready to be used.
    initialized = true;
  }

  /**
   * Sets price buffers for later use.
   */
  void SetPriceBuffer(ValueStorage<C> &_price_open, ValueStorage<C> &_price_high, ValueStorage<C> &_price_low,
                      ValueStorage<C> &_price_close, int _total = 0) {
    price_open_buffer = &_price_open;
    price_high_buffer = &_price_high;
    price_low_buffer = &_price_low;
    price_close_buffer = &_price_close;

    if (_total == 0) {
      _total = _price_open.Size();
    }

    total = _total;

    // Cache is ready to be used.
    initialized = true;
  }

  /**
   * Resizes all buffers.
   */
  void Resize(int _buffers_size) {
    for (int i = 0; i < ArraySize(buffers); ++i) {
      buffers[i] PTR_DEREF Resize(_buffers_size, 65535);
    }
  }

  /**
   * Retrieves cached value from the given buffer.
   */
  template <typename D>
  D GetValue(int _buffer_index, int _shift) {
    return GetBuffer<D>(_buffer_index) PTR_DEREF Fetch(_shift).Get();
  }

  /**
   * Retrieves _shift-th (0 = most recent) cached value from the given buffer.
   *
   * @todo Return DBL_MAX in case the index is out of array boundary.
   */
  template <typename D>
  D GetTailValue(int _buffer_index, int _shift) {
    ValueStorage<D> *_buff = REF_TO_PTR(GetBuffer<D>(_buffer_index));
    int _index = _buff PTR_DEREF IsSeries() ? _shift : (total - _shift - 1);
    return PTR_TO_REF(_buff)[_index].Get();
  }

  /**
   * Updates prev_calculated value used by indicator's OnCalculate method.
   */
  void SetPrevCalculated(int _prev_calculated) {
    if (_prev_calculated == 0) {
      ResetPrevCalculated();
    } else {
      prev_calculated = _prev_calculated;
    }
  }

  /**
   * Resets prev_calculated value used by indicator's OnCalculate method.
   */
  void ResetPrevCalculated() { prev_calculated = 0; }

  /**
   * Returns prev_calculated value used by indicator's OnCalculate method.
   */
  int GetPrevCalculated(int _prev_calculated) { return prev_calculated; }
};

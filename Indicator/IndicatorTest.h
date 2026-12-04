//+------------------------------------------------------------------+
//|                                                EA31337 framework |
//|                                 Copyright 2016-2026, EA31337 Ltd |
//|                                        https://ea31337.github.io |
//+------------------------------------------------------------------+

/*
 *  This file is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

/**
 * @file
 * Expected results for indicator tests.
 */

#ifndef __MQL__
// Allows the preprocessor to include a header file when it is needed.
#pragma once
#endif

// Includes.
#include "IndicatorData.h"

/**
 * Builds a single expected indicator data entry.
 * 
 * @param _timestamp
 *   Bar's open time (Unix timestamp in seconds, UTC).
 * @param _flags
 *   Entry flags (validity and value type information).
 * @param _num_values
 *   Number of values in the entry.
 * @param _v0
 *   First value (RSI value for mode 0).
 * @param _v1
 *   Second value (optional, default 0).
 * @param _v2
 *   Third value (optional, default 0).
 * @param _v3
 *   Fourth value (optional, default 0).
 * @param _v4
 *   Fifth value (optional, default 0).
 * @param _v5
 *   Sixth value (optional, default 0).
 * @param _v6
 *   Seventh value (optional, default 0).
 * @param _v7
 *   Eighth value (optional, default 0).
 * @param _v8
 *   Ninth value (optional, default 0).
 *
 * @return
 *   IndicatorDataEntry filled with the expected values and flags.
 */
inline IndicatorDataEntry MakeExpectedEntry(int64 _timestamp, unsigned short _flags, int _num_values, double _v0, double _v1 = 0, double _v2 = 0, double _v3 = 0, double _v4 = 0, double _v5 = 0, double _v6 = 0, double _v7 = 0, double _v8 = 0) {
  IndicatorDataEntry _entry(_num_values);
  _entry.timestamp = _timestamp;
  _entry.flags = _flags;
  switch (_num_values) {
    case 9: _entry.values[8] = _v8; _entry.flags |= INDI_ENTRY_FLAG_IS_DOUBLED | INDI_ENTRY_FLAG_IS_REAL;
    case 8: _entry.values[7] = _v7; _entry.flags |= INDI_ENTRY_FLAG_IS_DOUBLED | INDI_ENTRY_FLAG_IS_REAL;
    case 7: _entry.values[6] = _v6; _entry.flags |= INDI_ENTRY_FLAG_IS_DOUBLED | INDI_ENTRY_FLAG_IS_REAL;
    case 6: _entry.values[5] = _v5; _entry.flags |= INDI_ENTRY_FLAG_IS_DOUBLED | INDI_ENTRY_FLAG_IS_REAL;
    case 5: _entry.values[4] = _v4; _entry.flags |= INDI_ENTRY_FLAG_IS_DOUBLED | INDI_ENTRY_FLAG_IS_REAL;
    case 4: _entry.values[3] = _v3; _entry.flags |= INDI_ENTRY_FLAG_IS_DOUBLED | INDI_ENTRY_FLAG_IS_REAL;
    case 3: _entry.values[2] = _v2; _entry.flags |= INDI_ENTRY_FLAG_IS_DOUBLED | INDI_ENTRY_FLAG_IS_REAL;
    case 2: _entry.values[1] = _v1; _entry.flags |= INDI_ENTRY_FLAG_IS_DOUBLED | INDI_ENTRY_FLAG_IS_REAL;
    case 1: _entry.values[0] = _v0; _entry.flags |= INDI_ENTRY_FLAG_IS_DOUBLED | INDI_ENTRY_FLAG_IS_REAL;
    default: break;
  }
  // _entry.values are already set in the switch statement above.
  return _entry;
}

/**
 * Builds a single expected indicator data entry with integer values.
 *
 * @param _timestamp
 *   Bar's open time (Unix timestamp in seconds, UTC).
 * @param _flags
 *   Entry flags (validity and value type information).
 * @param _num_values
 *   Number of values in the entry.
 * @param _v0
 *   First value (RSI value for mode 0).
 * @param _v1
 *   Second value (optional, default 0).
 * @param _v2
 *   Third value (optional, default 0).
 * @param _v3
 *   Fourth value (optional, default 0).
 * @param _v4
 *   Fifth value (optional, default 0).
 * @param _v5
 *   Sixth value (optional, default 0).
 * @param _v6
 *   Seventh value (optional, default 0).
 * @param _v7
 *   Eighth value (optional, default 0).
 *
 * @return
 *   IndicatorDataEntry filled with the expected values and flags.
 */
inline IndicatorDataEntry MakeExpectedEntry(int64 _timestamp, unsigned short _flags, int _num_values, int _v0, int _v1 = 0, int _v2 = 0, int _v3 = 0, int _v4 = 0, int _v5 = 0, int _v6 = 0, int _v7 = 0) {
  IndicatorDataEntry _entry(_num_values);
  _entry.timestamp = _timestamp;
  _entry.flags = _flags;
  switch (_num_values) {
    case 8: _entry.values[7] = _v7;
    case 7: _entry.values[6] = _v6;
    case 6: _entry.values[5] = _v5;
    case 5: _entry.values[4] = _v4;
    case 4: _entry.values[3] = _v3;
    case 3: _entry.values[2] = _v2;
    case 2: _entry.values[1] = _v1;
    case 1: _entry.values[0] = _v0;
    default: break;
  }
  return _entry;
}
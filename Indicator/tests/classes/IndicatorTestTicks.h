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
 * Loads the ticks used by the indicator test scenarios from a single CSV file.
 *
 * Every `<indicator_name>.test.cpp` scenario feeds the same ticks into the
 * `Tester` pipeline, so the ticks live in one place:
 *
 *   `src/classes/Indicators/tests/Indicators.test.input-ticks.csv`
 *
 * The file is a plain CSV in the same format as the files in `tests/data/`
 * (no header row):
 *
 *   Date,Bid,Ask,Volume,Spread
 *   YYYY.MM.DD HH:MM:SS.mmm,<bid>,<ask>,<volume>,<spread>
 *
 * The dates are UTC. The ticks are ordered by their timestamp, which is what
 * `Indi_TickProvider::Feed()` expects.
 *
 * The CSV is read at run time, so the tests do not have to be recompiled when
 * the ticks change. The path is resolved relative to this header, which means
 * it works for every test regardless of the directory the test lives in (the
 * test runner executes each scenario with the test source's directory as the
 * working directory).
 *
 * Besides the ticks, the loader also aggregates them into the M1 bars the
 * tested indicators actually run on. The aggregation mirrors the framework's
 * candle provider: the tick time is truncated to seconds, the open/close follow
 * the first/last tick of the minute and the prices come from the bid side.
 *
 * The loader is native-only: the MQL build has no file system access to the
 * test sources and the scenarios are compiled natively anyway.
 */

#ifndef __MQL__
// Allows the preprocessor to include a header file when it is needed.
#pragma once

// Includes.
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include "../../../Storage/String.extern.h"
#include "../../../Tick/Tick.struct.h"

// Single OHLC bar aggregated from the test ticks.
struct IndiTestBar {
  int64 timestamp;  // Bar open time (Unix timestamp in seconds, UTC).
  double open;
  double high;
  double low;
  double close;
};

// Ticks used by the test scenarios and the M1 bars aggregated from them.
struct IndiTestTicks {
  // Ticks ordered by their timestamp (oldest first).
  std::vector<TickTAB<double>> ticks;

  // M1 bars aggregated from `ticks` (oldest first).
  std::vector<IndiTestBar> bars;
};

/**
 * Returns the path of the ticks CSV file.
 *
 * The path is resolved relative to this header, so it does not depend on the
 * directory of the test which includes it. `__FILE__` is the path as written in
 * the include directive, which is relative to the test source's directory (the
 * working directory the test runner uses).
 */
inline std::string IndiTestTicksCsvPath() {
  const std::string _file = __FILE__;
  const std::string::size_type _slash = _file.find_last_of("/\\");
  const std::string _dir = _slash == std::string::npos ? std::string(".") : _file.substr(0, _slash);

  // This header lives in `Indicator/tests/classes/`, while the CSV lives in
  // `Indicators/tests/`, so three levels up from the header's directory.
  return _dir + "/../../../Indicators/tests/Indicators.test.input-ticks.csv";
}

/**
 * Converts a civil date to the number of days since 1970-01-01.
 *
 * Uses Howard Hinnant's `days_from_civil()` algorithm, so the result does not
 * depend on the machine's time zone (unlike `mktime()`).
 */
inline int64 IndiTestDaysFromCivil(int _year, int _month, int _day) {
  _year -= _month <= 2;
  const int _era = (_year >= 0 ? _year : _year - 399) / 400;
  const unsigned _yoe = (unsigned)(_year - _era * 400);
  const unsigned _doy = (unsigned)((153 * (_month + (_month > 2 ? -3 : 9)) + 2) / 5 + _day - 1);
  const unsigned _doe = _yoe * 365 + _yoe / 4 - _yoe / 100 + _doy;

  return (int64)_era * 146097 + (int64)_doe - 719468;
}

/**
 * Parses a tick date ("YYYY.MM.DD HH:MM:SS.mmm", UTC) into milliseconds.
 *
 * @return
 *   True when the value could be parsed, false otherwise.
 */
inline bool IndiTestParseTickTime(const std::string &_value, int64 &_time_ms) {
  int _year = 0, _month = 0, _day = 0, _hour = 0, _minute = 0, _second = 0, _millis = 0;

  if (std::sscanf(_value.c_str(), "%d.%d.%d %d:%d:%d.%d", &_year, &_month, &_day, &_hour, &_minute, &_second,
                  &_millis) != 7) {
    return false;
  }

  const int64 _days = IndiTestDaysFromCivil(_year, _month, _day);
  _time_ms = ((_days * 86400 + _hour * 3600 + _minute * 60 + _second) * 1000) + _millis;

  return true;
}

/**
 * Aggregates ticks into M1 bars.
 *
 * Mirrors the reference aggregation used to generate the expected results
 * (`aggregateBars()` in `scripts/generateTestData.mjs`): the tick time is
 * truncated to seconds, the open follows the first tick of the minute and the
 * close follows the last tick whose *second* is strictly greater than the
 * previous one. The prices come from the bid side, which is what the candle
 * provider uses.
 */
inline void IndiTestAggregateBars(const std::vector<TickTAB<double>> &_ticks, std::vector<IndiTestBar> &_bars) {
  _bars.clear();

  // Open/close times of the bar being built, in seconds.
  int64 _open_time = 0;
  int64 _close_time = 0;

  for (const TickTAB<double> &_tick : _ticks) {
    const int64 _time_sec = _tick.time_ms / 1000;
    const double _price = _tick.bid;
    const int64 _start = (_time_sec / 60) * 60;

    if (_bars.empty() || _bars.back().timestamp != _start) {
      IndiTestBar _bar;
      _bar.timestamp = _start;
      _bar.open = _bar.high = _bar.low = _bar.close = _price;
      _bars.push_back(_bar);
      _open_time = _close_time = _time_sec;
      continue;
    }

    IndiTestBar &_bar = _bars.back();

    if (_time_sec < _open_time) {
      _open_time = _time_sec;
      _bar.open = _price;
    }

    if (_time_sec > _close_time) {
      _close_time = _time_sec;
      _bar.close = _price;
    }

    _bar.high = std::max(_bar.high, _price);
    _bar.low = std::min(_bar.low, _price);
  }
}

/**
 * Reads the ticks CSV file and aggregates the ticks into M1 bars.
 *
 * @param _out
 *   Receives the ticks and the bars. Cleared before reading.
 * @param _path
 *   Path of the CSV file. Defaults to `IndiTestTicksCsvPath()`.
 *
 * @return
 *   True when the file could be read, false otherwise.
 */
inline bool IndiTestLoadTicks(IndiTestTicks &_out, const std::string &_path = IndiTestTicksCsvPath()) {
  _out.ticks.clear();
  _out.bars.clear();

  std::ifstream _file(_path.c_str());

  if (!_file.is_open()) {
    PrintFormat("Indicator test ticks: cannot open %s.", _path.c_str());
    return false;
  }

  std::string _line;

  while (std::getline(_file, _line)) {
    // Trim the line.
    const std::string::size_type _first = _line.find_first_not_of(" \t\r\n");

    if (_first == std::string::npos) {
      continue;
    }

    const std::string::size_type _last = _line.find_last_not_of(" \t\r\n");
    _line = _line.substr(_first, _last - _first + 1);

    // Split the line by commas.
    std::vector<std::string> _parts;
    std::string::size_type _start = 0;

    while (true) {
      const std::string::size_type _comma = _line.find(',', _start);

      if (_comma == std::string::npos) {
        _parts.push_back(_line.substr(_start));
        break;
      }

      _parts.push_back(_line.substr(_start, _comma - _start));
      _start = _comma + 1;
    }

    if (_parts.size() < 3) {
      continue;
    }

    int64 _time_ms = 0;

    if (!IndiTestParseTickTime(_parts[0], _time_ms)) {
      continue;
    }

    // CSV columns: Date,Bid,Ask,Volume,Spread.
    const double _bid = std::stod(_parts[1]);
    const double _ask = std::stod(_parts[2]);

    _out.ticks.push_back(TickTAB<double>(_time_ms, _ask, _bid));
  }

  IndiTestAggregateBars(_out.ticks, _out.bars);

  return true;
}

/**
 * Returns the ticks shared by all the test scenarios.
 *
 * The file is read once per test binary and cached, so running several
 * scenarios does not re-read the CSV for every scenario.
 */
inline const IndiTestTicks &IndiTestTicksData() {
  static IndiTestTicks _data;
  static bool _loaded = false;

  if (!_loaded) {
    IndiTestLoadTicks(_data);
    _loaded = true;
  }

  return _data;
}

#endif  // __MQL__

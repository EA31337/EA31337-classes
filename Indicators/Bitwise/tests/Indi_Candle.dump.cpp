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
 * Dumps the Indi_Candle output for the test bars.
 *
 * `Indi_Candle` is a framework-only bitwise single-candle pattern detector with
 * no MetaTrader counterpart, so its expected results are a regression baseline
 * of the framework's own output. This helper prints that output as CSV, which
 * `scripts/generatePatternExpected.mjs` turns into the expected headers.
 *
 * Usage (from the test directory):
 *   g++ -std=c++17 -w -O0 Indi_Candle.dump.cpp -o /tmp/candle_dump && /tmp/candle_dump
 */

// Includes.
#include "../Indi_Candle.mqh"

#include "../../../Indicator/tests/classes/IndicatorTestRunner.h"

int main(int argc, char **argv) {
  IndiTestRunner _runner;

  CandleParams _params(0);
  Ref<Indi_Candle> _indi = new Indi_Candle(_params, IDATA_INDICATOR);
  _runner.Attach(_indi.Ptr());
  _runner.Run();

  int _bars = _indi.Ptr()->GetBars();

  PrintFormat("bar_index,timestamp,valid,v0");

  for (int i = 0; i < _bars; ++i) {
    int _shift = _bars - 1 - i;
    PrintFormat("%d,%lld,1,%d", i, (long long)_indi.Ptr()->GetBarTime(_shift),
                (int)_indi.Ptr()->GetEntryValue(0, _shift).GetDbl());
  }

  return 0;
}

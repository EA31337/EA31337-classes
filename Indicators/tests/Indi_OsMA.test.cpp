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
 * Test functionality of Indi_OsMA indicator class.
 *
 * The test feeds the tick data from `Indicators.test.input-ticks.csv` into a
 * tick provider, lets the candle (time-frame) indicator build M1 bars out of it
 * and then compares the values calculated by the indicator against the values
 * in the per-scenario expected headers.
 *
 * Four scenarios are run, each with a different parameter set:
 *
 *   1. fast EMA = 12, slow EMA = 26, signal = 9, applied price = PRICE_CLOSE, shift = 0
 *   2. fast EMA = 5, slow EMA = 35, signal = 5, applied price = PRICE_OPEN, shift = 2
 *   3. fast EMA = 21, slow EMA = 55, signal = 13, applied price = PRICE_MEDIAN, shift = 7
 *   4. fast EMA = 34, slow EMA = 89, signal = 21, applied price = PRICE_TYPICAL, shift = 14
 *
 * The indicator exposes 1 value(s) per bar.
 *
 * Besides comparing the output with the expected results, every scenario
 * exports the OHLC bars it ran on and the values it calculated to
 * `Indi_OsMA.test.scenario-<n>.bars-input.csv` and
 * `Indi_OsMA.test.scenario-<n>.bars-output.csv`, together with a
 * verification prompt in `Indi_OsMA.test.scenario-<n>.bars-prompt.md`. The
 * files can be cross-checked against MetaTrader to confirm the expected results.
 */

// Includes.
#include "../Indi_OsMA.mqh"
#include "Indi_OsMA.test.scenario-1.expected.h"
#include "Indi_OsMA.test.scenario-2.expected.h"
#include "Indi_OsMA.test.scenario-3.expected.h"
#include "Indi_OsMA.test.scenario-4.expected.h"

#include "../../Indicator/tests/classes/IndicatorTestRunner.h"

// Maximum allowed difference between the calculated and the expected value.
//
// The expected values are calculated in double precision over the same float32
// prices the framework uses, so the difference stays far below this tolerance.
#define INDI_OSMA_TEST_TOLERANCE 0.000001

// Maximum allowed difference relative to the expected value. Indicators work on
// very different scales (prices around 1.13, oscillators around 50, MACD around
// 1e-5), so a relative tolerance is used as well.
#define INDI_OSMA_TEST_REL_TOLERANCE 0.000001

/**
 * Runs the Indi_OsMA indicator over the test ticks for every scenario and
 * compares each output with its expected results.
 *
 * @return
 *   Number of failed comparisons (0 means the test passed).
 */
int TestOsMA() {
  // Parameters of the four scenarios. The shift is part of the parameters, so
  // every scenario also verifies that the indicator delays its output by the
  // requested number of bars.
  IndiOsMAParams _params[] = {
      IndiOsMAParams(12, 26, 9, PRICE_CLOSE, 0),
      IndiOsMAParams(5, 35, 5, PRICE_OPEN, 2),
      IndiOsMAParams(21, 55, 13, PRICE_MEDIAN, 7),
      IndiOsMAParams(34, 89, 21, PRICE_TYPICAL, 14),
  };

  // Expected results and warm-up of every scenario.
  IndiTestScenarioSpec _specs[] = {
      IndiTestScenarioSpec(indi_osma_scenario_1_expected_results, indi_osma_scenario_1_expected_results_count, 0,
                           "fast EMA = 12, slow EMA = 26, signal = 9, applied price = PRICE_CLOSE, shift = 0", 1),
      IndiTestScenarioSpec(indi_osma_scenario_2_expected_results, indi_osma_scenario_2_expected_results_count, 2,
                           "fast EMA = 5, slow EMA = 35, signal = 5, applied price = PRICE_OPEN, shift = 2", 2),
      IndiTestScenarioSpec(indi_osma_scenario_3_expected_results, indi_osma_scenario_3_expected_results_count, 7,
                           "fast EMA = 21, slow EMA = 55, signal = 13, applied price = PRICE_MEDIAN, shift = 7", 3),
      IndiTestScenarioSpec(indi_osma_scenario_4_expected_results, indi_osma_scenario_4_expected_results_count, 14,
                           "fast EMA = 34, slow EMA = 89, signal = 21, applied price = PRICE_TYPICAL, shift = 14", 4),
  };

  // Metadata shared by the scenarios. The per-scenario parameters, warm-up and
  // file suffix are filled in by IndiTestScenarios().
  IndiTestExportInfo _export("Indi_OsMA", "Moving Average of Oscillator (OsMA)", "iOsMA", "", "0 = OsMA", 0);

  return IndiTestScenarios<Indi_OsMA>(_params, _specs, 4, INDI_OSMA_TEST_TOLERANCE, "Indi_OsMA",
                                         INDI_OSMA_TEST_REL_TOLERANCE, _export);
}

int main(int argc, char **argv) {
  int _failures = TestOsMA();

  return _failures == 0 ? 0 : 1;
}

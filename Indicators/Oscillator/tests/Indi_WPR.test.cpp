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
 * Test functionality of Indi_WPR indicator class.
 *
 * The test feeds the tick data from `Indicators.test.input-ticks.csv` into a
 * tick provider, lets the candle (time-frame) indicator build M1 bars out of it
 * and then compares the values calculated by the indicator against the values
 * in the per-scenario expected headers.
 *
 * Four scenarios are run, each with a different parameter set:
 *
 *   1. period = 14, shift = 0
 *   2. period = 7, shift = 3
 *   3. period = 28, shift = 8
 *   4. period = 21, shift = 14
 *
 * The indicator exposes 1 value(s) per bar.
 *
 * Besides comparing the output with the expected results, every scenario
 * exports the OHLC bars it ran on and the values it calculated to
 * `Indi_WPR.test.scenario-<n>.bars-input.csv` and
 * `Indi_WPR.test.scenario-<n>.bars-output.csv`, together with a
 * verification prompt in `Indi_WPR.test.scenario-<n>.bars-prompt.md`. The
 * files can be cross-checked against MetaTrader to confirm the expected results.
 */

// Includes.
#include "../Indi_WPR.h"
#include "Indi_WPR.test.scenario-1.expected.h"
#include "Indi_WPR.test.scenario-2.expected.h"
#include "Indi_WPR.test.scenario-3.expected.h"
#include "Indi_WPR.test.scenario-4.expected.h"

#include "../../../Indicator/tests/classes/IndicatorTestRunner.h"

// Maximum allowed difference between the calculated and the expected value.
//
// The expected values are calculated in double precision over the same float32
// prices the framework uses, so the difference stays far below this tolerance.
#define INDI_WPR_TEST_TOLERANCE 0.000001

// Maximum allowed difference relative to the expected value. Indicators work on
// very different scales (prices around 1.13, oscillators around 50, MACD around
// 1e-5), so a relative tolerance is used as well.
#define INDI_WPR_TEST_REL_TOLERANCE 0.000001

/**
 * Runs the Indi_WPR indicator over the test ticks for every scenario and
 * compares each output with its expected results.
 *
 * @return
 *   Number of failed comparisons (0 means the test passed).
 */
int TestWPR() {
  // Parameters of the four scenarios. The shift is part of the parameters, so
  // every scenario also verifies that the indicator delays its output by the
  // requested number of bars.
  IndiWPRParams _params[] = {
      IndiWPRParams(14, 0),
      IndiWPRParams(7, 3),
      IndiWPRParams(28, 8),
      IndiWPRParams(21, 14),
  };

  // Expected results and warm-up of every scenario.
  IndiTestScenarioSpec _specs[] = {
      IndiTestScenarioSpec(indi_wpr_scenario_1_expected_results, indi_wpr_scenario_1_expected_results_count, 13,
                           "period = 14, shift = 0", 1),
      IndiTestScenarioSpec(indi_wpr_scenario_2_expected_results, indi_wpr_scenario_2_expected_results_count, 9,
                           "period = 7, shift = 3", 2),
      IndiTestScenarioSpec(indi_wpr_scenario_3_expected_results, indi_wpr_scenario_3_expected_results_count, 35,
                           "period = 28, shift = 8", 3),
      IndiTestScenarioSpec(indi_wpr_scenario_4_expected_results, indi_wpr_scenario_4_expected_results_count, 34,
                           "period = 21, shift = 14", 4),
  };

  // Metadata shared by the scenarios. The per-scenario parameters, warm-up and
  // file suffix are filled in by IndiTestScenarios().
  IndiTestExportInfo _export("Indi_WPR", "Williams' Percent Range (%R)", "iWPR", "", "0 = %R line", 0);

  return IndiTestScenarios<Indi_WPR>(_params, _specs, 4, INDI_WPR_TEST_TOLERANCE,
                                         "Indi_WPR", INDI_WPR_TEST_REL_TOLERANCE, _export);
}

int main(int argc, char **argv) {
  int _failures = TestWPR();

  return _failures == 0 ? 0 : 1;
}

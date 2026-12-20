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
 * Test functionality of Indi_Stochastic indicator class.
 *
 * The test feeds the tick data from `Indicators.test.input-ticks.csv` into a
 * tick provider, lets the candle (time-frame) indicator build M1 bars out of it
 * and then compares the values calculated by the indicator against the values
 * in the per-scenario expected headers.
 *
 * Four scenarios are run, each with a different parameter set:
 *
 *   1. %K period = 5, %D period = 3, slowing = 3, method = MODE_SMA, price field = STO_LOWHIGH, shift = 0
 *   2. %K period = 14, %D period = 3, slowing = 3, method = MODE_SMA, price field = STO_LOWHIGH, shift = 4
 *   3. %K period = 9, %D period = 5, slowing = 2, method = MODE_SMA, price field = STO_CLOSECLOSE, shift = 9
 *   4. %K period = 21, %D period = 7, slowing = 4, method = MODE_SMA, price field = STO_LOWHIGH, shift = 15
 *
 * The indicator exposes 2 value(s) per bar.
 *
 * Besides comparing the output with the expected results, every scenario
 * exports the OHLC bars it ran on and the values it calculated to
 * `Indi_Stochastic.test.scenario-<n>.bars-input.csv` and
 * `Indi_Stochastic.test.scenario-<n>.bars-output.csv`, together with a
 * verification prompt in `Indi_Stochastic.test.scenario-<n>.bars-prompt.md`. The
 * files can be cross-checked against MetaTrader to confirm the expected results.
 */

// Includes.
#include "../Indi_Stochastic.h"
#include "Indi_Stochastic.test.scenario-1.expected.h"
#include "Indi_Stochastic.test.scenario-2.expected.h"
#include "Indi_Stochastic.test.scenario-3.expected.h"
#include "Indi_Stochastic.test.scenario-4.expected.h"

#include "../../../Indicator/tests/classes/IndicatorTestRunner.h"

// Maximum allowed difference between the calculated and the expected value.
//
// The expected values are calculated in double precision over the same float32
// prices the framework uses, so the difference stays far below this tolerance.
#define INDI_STOCHASTIC_TEST_TOLERANCE 0.000001

// Maximum allowed difference relative to the expected value. Indicators work on
// very different scales (prices around 1.13, oscillators around 50, MACD around
// 1e-5), so a relative tolerance is used as well.
#define INDI_STOCHASTIC_TEST_REL_TOLERANCE 0.000001

/**
 * Runs the Indi_Stochastic indicator over the test ticks for every scenario and
 * compares each output with its expected results.
 *
 * @return
 *   Number of failed comparisons (0 means the test passed).
 */
int TestStochastic() {
  // Parameters of the four scenarios. The shift is part of the parameters, so
  // every scenario also verifies that the indicator delays its output by the
  // requested number of bars.
  IndiStochParams _params[] = {
      IndiStochParams(5, 3, 3, MODE_SMA, STO_LOWHIGH, 0),
      IndiStochParams(14, 3, 3, MODE_SMA, STO_LOWHIGH, 4),
      IndiStochParams(9, 5, 2, MODE_SMA, STO_CLOSECLOSE, 9),
      IndiStochParams(21, 7, 4, MODE_SMA, STO_LOWHIGH, 15),
  };

  // Expected results and warm-up of every scenario.
  IndiTestScenarioSpec _specs[] = {
      IndiTestScenarioSpec(indi_stochastic_scenario_1_expected_results, indi_stochastic_scenario_1_expected_results_count, 6,
                           "%K period = 5, %D period = 3, slowing = 3, method = MODE_SMA, price field = STO_LOWHIGH, shift = 0", 1),
      IndiTestScenarioSpec(indi_stochastic_scenario_2_expected_results, indi_stochastic_scenario_2_expected_results_count, 19,
                           "%K period = 14, %D period = 3, slowing = 3, method = MODE_SMA, price field = STO_LOWHIGH, shift = 4", 2),
      IndiTestScenarioSpec(indi_stochastic_scenario_3_expected_results, indi_stochastic_scenario_3_expected_results_count, 14,
                           "%K period = 9, %D period = 5, slowing = 2, method = MODE_SMA, price field = STO_CLOSECLOSE, shift = 9", 3),
      IndiTestScenarioSpec(indi_stochastic_scenario_4_expected_results, indi_stochastic_scenario_4_expected_results_count, 36,
                           "%K period = 21, %D period = 7, slowing = 4, method = MODE_SMA, price field = STO_LOWHIGH, shift = 15", 4),
  };

  // Metadata shared by the scenarios. The per-scenario parameters, warm-up and
  // file suffix are filled in by IndiTestScenarios().
  IndiTestExportInfo _export("Indi_Stochastic", "Stochastic Oscillator", "iStochastic", "", "0 = %K line, 1 = %D line", 0);

  return IndiTestScenarios<Indi_Stochastic>(_params, _specs, 4, INDI_STOCHASTIC_TEST_TOLERANCE,
                                         "Indi_Stochastic", INDI_STOCHASTIC_TEST_REL_TOLERANCE, _export);
}

int main(int argc, char **argv) {
  int _failures = TestStochastic();

  return _failures == 0 ? 0 : 1;
}

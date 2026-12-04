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
 * Test functionality of Indi_MA indicator class.
 *
 * The test feeds the tick data from `Indicators.test.input-ticks.csv` into a
 * tick provider, lets the candle (time-frame) indicator build M1 bars out of it
 * and then compares the MA values calculated by the indicator against the
 * values in the per-scenario expected headers.
 *
 * Four scenarios are run, each with a different period, applied price and
 * shift, and every scenario is verified for all four averaging methods (SMA,
 * EMA, SMMA and LWMA):
 *
 *   1. period = 13, applied price = PRICE_OPEN, shift = 0
 *   2. period = 7, applied price = PRICE_CLOSE, shift = 2
 *   3. period = 21, applied price = PRICE_MEDIAN, shift = 7
 *   4. period = 34, applied price = PRICE_TYPICAL, shift = 14
 *
 * The indicator exposes 1 value(s) per bar.
 *
 * Besides comparing the output with the expected results, every scenario
 * exports the OHLC bars it ran on and the values it calculated to
 * `Indi_MA.test.scenario-<n>.bars-input.csv` and
 * `Indi_MA.test.scenario-<n>.bars-output.csv`, together with a verification
 * prompt in `Indi_MA.test.scenario-<n>.bars-prompt.md`. The files can be
 * cross-checked against MetaTrader to confirm the expected results.
 */

// Includes.
#include "../Indi_MA.h"
#include "Indi_MA.test.scenario-1.expected.h"
#include "Indi_MA.test.scenario-2.expected.h"
#include "Indi_MA.test.scenario-3.expected.h"
#include "Indi_MA.test.scenario-4.expected.h"

#include "../../../Indicator/tests/classes/IndicatorTestRunner.h"

// Maximum allowed difference between the calculated and the expected value.
//
// The expected values are calculated over the same float32 prices the framework
// uses, so the difference stays far below this tolerance.
#define INDI_MA_TEST_TOLERANCE 0.000001

// Maximum allowed difference relative to the expected value.
#define INDI_MA_TEST_REL_TOLERANCE 0.000001

// Averaging methods verified by every scenario.
#define INDI_MA_TEST_METHODS 4

/**
 * Runs one averaging method of one scenario.
 *
 * @param _scenario
 *   Scenario number, starting at 1.
 * @param _method
 *   Averaging method to test.
 * @param _method_name
 *   Name of the averaging method (e.g. "MODE_SMA"), used in the messages and
 *   the exported files.
 * @param _params
 *   Indicator's parameters for the scenario.
 * @param _expected
 *   Expected results for the given method, ordered oldest-first.
 * @param _expected_count
 *   Number of entries in `_expected`.
 * @param _warmup_bars
 *   Number of oldest bars without a value.
 * @param _params_text
 *   Parameters of the scenario, as written in the prompt file.
 *
 * @return
 *   Number of failed comparisons (0 means the scenario passed).
 */
int TestIndiMAMethod(int _scenario, ENUM_MA_METHOD _method, const string &_method_name, IndiMAParams &_params,
                     IndicatorDataEntry *_expected, int _expected_count, int _warmup_bars,
                     const string &_params_text) {
  const string _name = "Indi_MA(" + _method_name + ", scenario " + IntegerToString(_scenario) + ")";

  // Lower-case method name used in the exported file names, e.g. "sma".
  string _method_suffix = _method_name.substr(5);

  for (size_t _i = 0; _i < _method_suffix.size(); ++_i) {
    _method_suffix[_i] = (char)tolower(_method_suffix[_i]);
  }

  // Metadata for the CSV export and the verification prompt. Every scenario and
  // method gets its own files, so the outputs do not overwrite each other.
  IndiTestExportInfo _export("Indi_MA", "Moving Average", "iMA", _params_text + ", method = " + _method_name,
                             "0 = moving average", _warmup_bars, "",
                             ".scenario-" + IntegerToString(_scenario) + "." + _method_suffix);

  return IndiTestScenario<Indi_MA>(_params, _expected, _expected_count, INDI_MA_TEST_TOLERANCE, _name,
                                   INDI_MA_TEST_REL_TOLERANCE, _warmup_bars, IDATA_INDICATOR, _export);
}

/**
 * Runs the MA indicator for all the averaging methods of all the scenarios.
 *
 * @return
 *   Number of failed comparisons (0 means the test passed).
 */
int TestIndiMA() {
  // Scenario parameters: period, applied price, shift and the warm-up (the
  // first `period - 1` bars plus the shift).
  struct Scenario {
    int period;
    ENUM_APPLIED_PRICE applied_price;
    int shift;
    int warmup;
    const char *text;
  };

  const Scenario _scenarios[] = {
      {13, PRICE_OPEN, 0, 12, "period = 13, ma_shift = 0, applied price = PRICE_OPEN, shift = 0"},
      {7, PRICE_CLOSE, 2, 8, "period = 7, ma_shift = 0, applied price = PRICE_CLOSE, shift = 2"},
      {21, PRICE_MEDIAN, 7, 27, "period = 21, ma_shift = 0, applied price = PRICE_MEDIAN, shift = 7"},
      {34, PRICE_TYPICAL, 14, 47, "period = 34, ma_shift = 0, applied price = PRICE_TYPICAL, shift = 14"},
  };

  // Expected results per scenario and method.
  IndicatorDataEntry *_expected[4][INDI_MA_TEST_METHODS] = {
      {indi_ma_scenario_1_sma_expected_results, indi_ma_scenario_1_ema_expected_results,
       indi_ma_scenario_1_smma_expected_results, indi_ma_scenario_1_lwma_expected_results},
      {indi_ma_scenario_2_sma_expected_results, indi_ma_scenario_2_ema_expected_results,
       indi_ma_scenario_2_smma_expected_results, indi_ma_scenario_2_lwma_expected_results},
      {indi_ma_scenario_3_sma_expected_results, indi_ma_scenario_3_ema_expected_results,
       indi_ma_scenario_3_smma_expected_results, indi_ma_scenario_3_lwma_expected_results},
      {indi_ma_scenario_4_sma_expected_results, indi_ma_scenario_4_ema_expected_results,
       indi_ma_scenario_4_smma_expected_results, indi_ma_scenario_4_lwma_expected_results},
  };

  const int _counts[4][INDI_MA_TEST_METHODS] = {
      {indi_ma_scenario_1_sma_expected_results_count, indi_ma_scenario_1_ema_expected_results_count,
       indi_ma_scenario_1_smma_expected_results_count, indi_ma_scenario_1_lwma_expected_results_count},
      {indi_ma_scenario_2_sma_expected_results_count, indi_ma_scenario_2_ema_expected_results_count,
       indi_ma_scenario_2_smma_expected_results_count, indi_ma_scenario_2_lwma_expected_results_count},
      {indi_ma_scenario_3_sma_expected_results_count, indi_ma_scenario_3_ema_expected_results_count,
       indi_ma_scenario_3_smma_expected_results_count, indi_ma_scenario_3_lwma_expected_results_count},
      {indi_ma_scenario_4_sma_expected_results_count, indi_ma_scenario_4_ema_expected_results_count,
       indi_ma_scenario_4_smma_expected_results_count, indi_ma_scenario_4_lwma_expected_results_count},
  };

  const ENUM_MA_METHOD _methods[INDI_MA_TEST_METHODS] = {MODE_SMA, MODE_EMA, MODE_SMMA, MODE_LWMA};
  const char *_method_names[INDI_MA_TEST_METHODS] = {"MODE_SMA", "MODE_EMA", "MODE_SMMA", "MODE_LWMA"};

  int _failures = 0;

  for (int _scenario = 0; _scenario < 4; ++_scenario) {
    const Scenario &_s = _scenarios[_scenario];

    for (int _m = 0; _m < INDI_MA_TEST_METHODS; ++_m) {
      IndiMAParams _params(_s.period, 0, _methods[_m], _s.applied_price, _s.shift);

      _failures += TestIndiMAMethod(_scenario + 1, _methods[_m], _method_names[_m], _params,
                                    _expected[_scenario][_m], _counts[_scenario][_m], _s.warmup, _s.text);
    }
  }

  return _failures;
}

int main(int argc, char **argv) {
  int _failures = TestIndiMA();

  return _failures == 0 ? 0 : 1;
}

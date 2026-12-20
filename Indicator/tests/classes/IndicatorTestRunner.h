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
 * Shared scaffolding for the C++ indicator test scenarios.
 *
 * Every `<indicator_name>.test.cpp` scenario follows the same steps:
 *
 *   1. start from a clean platform state,
 *   2. create a tick provider and an M1 candle indicator on top of it,
 *   3. attach the tested indicator to the candle indicator,
 *   4. feed the ticks from `Indicators.test.input-ticks.csv` and run the whole
 *      pipeline,
 *   5. compare the indicator's output with `<indicator_name>.test.expected.h`.
 *
 * Steps 1-4 are handled by `IndiTestRunner`, step 5 by `IndiTestCompare()`, so
 * a scenario only has to describe the indicator it tests and the expected
 * results. The OHLC bars built by the candle indicator are not verified here:
 * the scenarios only check the indicator's own output.
 *
 * Besides comparing the output with the expected results, a scenario can also
 * export the OHLC bars it ran on and the values it calculated to CSV files
 * (see `IndicatorTestExport.h`). The files are meant to be cross-checked
 * against MetaTrader, so the expected results themselves can be verified
 * against an external source of proof.
 */

#ifndef __MQL__
// Allows the preprocessor to include a header file when it is needed.
#pragma once
#endif

// Includes.
#ifndef __MQL__
  #include <cmath>
#endif

#include "../../IndicatorTest.h"
#include "IndicatorTfDummy.h"
#include "IndicatorTestExport.h"
#include "IndicatorTestTicks.h"
#include "../../../Indicators/Tick/Indi_TickProvider.h"
#include "../../../Platform/Platform.h"
#include "../../../Tester/Tester.h"

// Symbol and time-frame shared by all the indicator test scenarios. Defining
// them in one place keeps the tick data, the candle indicator and the expected
// results in sync.
#ifndef INDI_TEST_SYMBOL
  #define INDI_TEST_SYMBOL "EURUSD"
#endif
#ifndef INDI_TEST_TIMEFRAME
  #define INDI_TEST_TIMEFRAME PERIOD_M1
#endif

/**
 * Prepares the indicator pipeline used by the test scenarios.
 *
 * The runner owns the tick provider and the M1 candle indicator built on top
 * of it. The tested indicator is attached to the candle indicator, so it
 * receives a new bar for every minute of the test ticks.
 */
class IndiTestRunner {
 public:
  // Source of all the ticks used by the scenario.
  Ref<Indi_TickProvider> ticker;

  // Candle indicator which aggregates the ticks into M1 bars.
  Ref<IndicatorTfDummy> tf;

  /**
   * Starts from a clean platform state and builds the tick -> candle pipeline.
   */
  IndiTestRunner() {
    Tester::Reset();
    Tester::Init();

    ticker = new Indi_TickProvider(INDI_TEST_SYMBOL);

    tf = new IndicatorTfDummy(INDI_TEST_TIMEFRAME);
    tf REF_DEREF SetDataSource(ticker.Ptr());
  }

  /**
   * Attaches the tested indicator to the candle indicator and registers it, so
   * `Tester::RunAllTicks()` drives it.
   */
  void Attach(IndicatorData *_indi) {
    _indi PTR_DEREF SetDataSource(tf.Ptr());
    Tester::Add(_indi);
  }

  /**
   * Feeds the ticks from `Indicators.test.input-ticks.csv` and processes all of
   * them.
   */
  void Run() {
    ARRAY(TickTAB<double>, _ticks);

    const IndiTestTicks &_data = IndiTestTicksData();

    for (const TickTAB<double> &_tick : _data.ticks) {
      ArrayPush(_ticks, _tick);
    }

    ticker REF_DEREF Feed(_ticks);
    Tester::RunAllTicks();
  }
};

/**
 * Compares the indicator's output with the expected results, bar by bar.
 *
 * The expected entries are ordered oldest-first, while the indicator's shifts
 * are relative to the newest bar, so the shift is derived from the bar count.
 * Bars marked as invalid in the expected results must be invalid in the
 * indicator's output as well; valid bars are compared with the given tolerance.
 *
 * Every mode present in the expected entry is compared, so the same helper
 * works for single-value indicators (e.g. RSI) and for multi-line ones (e.g.
 * MACD, Bollinger Bands or Alligator).
 *
 * @param _indi
 *   Tested indicator, already run over the test ticks.
 * @param _expected
 *   Expected results, ordered oldest-first.
 * @param _expected_count
 *   Number of entries in `_expected`.
 * @param _tolerance
 *   Maximum allowed absolute difference between the calculated and the expected
 *   value.
 * @param _name
 *   Name of the scenario, used in the failure messages.
 * @param _rel_tolerance
 *   Maximum allowed difference relative to the expected value. Indicators work
 *   on very different scales (prices around 1.13, oscillators around 50, MACD
 *   around 1e-5), so a single absolute tolerance cannot cover all of them.
 * @param _warmup_bars
 *   Number of oldest bars to skip. MetaTrader leaves the warm-up bars empty,
 *   while the framework may report them as zeroes, so those bars are not
 *   compared at all.
 *
 * @return
 *   Number of failed comparisons (0 means the test passed).
 */
inline int IndiTestCompare(IndicatorData *_indi, IndicatorDataEntry *_expected, int _expected_count,
                           double _tolerance, const string &_name, double _rel_tolerance = 0.0,
                           int _warmup_bars = 0) {
  int _failures = 0;
  int _bars = _indi PTR_DEREF GetBars();

  if (_bars != _expected_count) {
    PrintFormat("%s test: expected %d bars, but the indicator produced %d.", C_STR(_name), _expected_count, _bars);
    return 1;
  }

  for (int i = 0; i < _expected_count; ++i) {
    // Expected results are ordered oldest-first, while the indicator's shifts
    // are relative to the newest bar.
    int _shift = _bars - 1 - i;
    IndicatorDataEntry _exp = _expected[i];
    IndicatorDataEntry _act = _indi PTR_DEREF GetEntry(_shift, false);

    if (_act.timestamp != _exp.timestamp) {
      PrintFormat("%s test: bar %d has timestamp %lld, but %lld was expected.", C_STR(_name), i,
                  (long long)_act.timestamp, (long long)_exp.timestamp);
      ++_failures;
      continue;
    }

    if (i < _warmup_bars) {
      // Warm-up bars are not compared: MetaTrader leaves them empty, while the
      // framework may already report zeroes for them.
      continue;
    }

    if (_exp.IsValid() != _act.IsValid()) {
      PrintFormat("%s test: bar %d (%lld) validity mismatch: expected %s, got %s.", C_STR(_name), i,
                  (long long)_exp.timestamp, _exp.IsValid() ? "valid" : "invalid",
                  _act.IsValid() ? "valid" : "invalid");
      ++_failures;
      continue;
    }

    if (!_exp.IsValid()) {
      // Nothing more to compare for bars without a value.
      continue;
    }

    int _modes = _exp.GetSize();

    if (_act.GetSize() < _modes) {
      PrintFormat("%s test: bar %d (%lld) has %d mode(s), but %d were expected.", C_STR(_name), i,
                  (long long)_exp.timestamp, _act.GetSize(), _modes);
      ++_failures;
      continue;
    }

    for (int _mode = 0; _mode < _modes; ++_mode) {
      double _expected_value = _exp.values[_mode].Get<double>();
      double _actual_value = _act.values[_mode].Get<double>();
      double _diff = fabs(_expected_value - _actual_value);
      double _allowed = _tolerance + _rel_tolerance * fabs(_expected_value);

      if (_diff > _allowed) {
        PrintFormat("%s test: bar %d (%lld) mode %d value mismatch: expected %.8f, got %.8f (diff %.8f).",
                    C_STR(_name), i, (long long)_exp.timestamp, _mode, _expected_value, _actual_value, _diff);
        ++_failures;
      }
    }
  }

  if (_failures == 0) {
    PrintFormat("%s test: all %d bars matched the expected results.", C_STR(_name), _expected_count);
  } else {
    PrintFormat("%s test: %d check(s) failed for %d bars.", C_STR(_name), _failures, _expected_count);
  }

  return _failures;
}

/**
 * Runs a single indicator scenario: builds the indicator with the given
 * parameters, feeds it the test ticks and compares its output with the expected
 * results.
 *
 * @param _params
 *   Indicator's parameters.
 * @param _expected
 *   Expected results, ordered oldest-first.
 * @param _expected_count
 *   Number of entries in `_expected`.
 * @param _tolerance
 *   Maximum allowed absolute difference between the calculated and the expected
 *   value.
 * @param _name
 *   Name of the scenario, used in the failure messages.
 * @param _rel_tolerance
 *   Maximum allowed difference relative to the expected value.
 * @param _warmup_bars
 *   Number of oldest bars to skip (see `IndiTestCompare()`).
 * @param _idstype
 *   Data source mode to use. Defaults to `IDATA_INDICATOR`, which is the mode
 *   the native (non-MQL) build calculates in.
 * @param _export_info
 *   Metadata for the CSV export. When `_export_info.enabled` is set and the
 *   comprehensive run was requested (`npm run test -- --comprehensive`), the
 *   OHLC bars the indicator ran on and the values it calculated are written to
 *   `<test_name>.test.bars-input.csv` and
 *   `<test_name>.test.bars-output.csv`, together with a verification prompt in
 *   `<test_name>.test.bars-prompt.md`. The files are written next to the test
 *   source, because the test runner executes every scenario from the test
 *   source's directory.
 *
 * @return
 *   Number of failed comparisons (0 means the test passed).
 */
template <typename TIndi, typename TParams>
int IndiTestScenario(TParams &_params, IndicatorDataEntry *_expected, int _expected_count, double _tolerance,
                     const string &_name, double _rel_tolerance = 0.0, int _warmup_bars = 0,
                     ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_INDICATOR,
                     const IndiTestExportInfo &_export_info = IndiTestExportInfo()) {
  IndiTestRunner _runner;

  Ref<TIndi> _indi = new TIndi(_params, _idstype);
  _runner.Attach(_indi.Ptr());
  _runner.Run();

  if (_export_info.enabled && IndiTestExportEnabled()) {
    // Export before comparing, so the files are available even when the
    // comparison fails and the values need to be investigated.
    IndiTestExportInfo _info = _export_info;

    if (_info.symbol_tf == "") {
      // Every scenario runs on the same symbol and time-frame, so the prompt
      // can state them without the scenario repeating them.
      _info.symbol_tf = string(INDI_TEST_SYMBOL) + ", " + ChartTf::TfToString(INDI_TEST_TIMEFRAME);
    }

    IndiTestExportBars(_indi.Ptr(), _info);
  }

  return IndiTestCompare(_indi.Ptr(), _expected, _expected_count, _tolerance, _name, _rel_tolerance, _warmup_bars);
}

/**
 * Describes one scenario of a multi-scenario test.
 *
 * A scenario pairs a parameter set (passed separately, because its type depends
 * on the indicator) with the expected results generated for it.
 */
struct IndiTestScenarioSpec {
  // Expected results, ordered oldest-first.
  IndicatorDataEntry *expected;

  // Number of entries in `expected`.
  int expected_count;

  // Number of oldest bars without a value.
  int warmup_bars;

  // Parameters used by the scenario, as written in the prompt file.
  string params;

  // Scenario number, starting at 1. Used for the file names
  // (`<test>.test.scenario-<n>.bars-*`) and the prompt.
  int index;

  IndiTestScenarioSpec(IndicatorDataEntry *_expected, int _expected_count, int _warmup_bars, const string &_params,
                       int _index)
      : expected(_expected),
        expected_count(_expected_count),
        warmup_bars(_warmup_bars),
        params(_params),
        index(_index) {}
};

/**
 * Runs several scenarios of the same indicator and compares each of them with
 * its own expected results.
 *
 * Every scenario gets its own CSV export (`<test>.test.scenario-<n>.bars-*`),
 * so the output of each parameter set can be verified against MetaTrader
 * separately.
 *
 * @param _params
 *   Indicator's parameters, one entry per scenario.
 * @param _specs
 *   Scenario descriptions, one entry per scenario.
 * @param _count
 *   Number of scenarios (the length of both arrays).
 * @param _tolerance
 *   Maximum allowed absolute difference between the calculated and the expected
 *   value.
 * @param _name
 *   Name of the indicator, used in the failure messages.
 * @param _rel_tolerance
 *   Maximum allowed difference relative to the expected value.
 * @param _base_info
 *   Export metadata shared by all scenarios (test name, MetaTrader name and
 *   function, output-line descriptions, notes). The per-scenario parameters,
 *   warm-up and file suffix are filled in from `_specs`.
 * @param _idstype
 *   Data source mode to use.
 *
 * @return
 *   Number of failed comparisons (0 means all scenarios passed).
 */
template <typename TIndi, typename TParams>
int IndiTestScenarios(TParams *_params, const IndiTestScenarioSpec *_specs, int _count, double _tolerance,
                      const string &_name, double _rel_tolerance = 0.0,
                      const IndiTestExportInfo &_base_info = IndiTestExportInfo(),
                      ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_INDICATOR) {
  int _failures = 0;

  for (int i = 0; i < _count; ++i) {
    const IndiTestScenarioSpec &_spec = _specs[i];
    const string _scenario_name = _name + " (scenario " + IntegerToString(_spec.index) + ")";

    IndiTestExportInfo _info = _base_info;

    if (_info.enabled) {
      _info.params = _spec.params;
      _info.warmup_bars = _spec.warmup_bars;
      _info.scenario_suffix = ".scenario-" + IntegerToString(_spec.index);
      _info.scenario = IntegerToString(_spec.index) + " of " + IntegerToString(_count);
    }

    _failures += IndiTestScenario<TIndi>(_params[i], _spec.expected, _spec.expected_count, _tolerance,
                                         _scenario_name, _rel_tolerance, _spec.warmup_bars, _idstype, _info);
  }

  return _failures;
}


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

#ifndef __MQL__
// Allows the preprocessor to include a header file when it is needed.
#pragma once
#endif

// Includes.
#include "../Indicator/Indicator.h"
#include "../Storage/ValueStorage.h"
#include "../Storage/Dict/Buffer/BufferStruct.h"

// Structs.
struct IndiACParams : IndicatorParams {
  // Struct constructor.
  IndiACParams(int _shift = 0) : IndicatorParams(INDI_AC) {
    SetCustomIndicatorName("Examples\\Accelerator");
    shift = _shift;
  };
  IndiACParams(IndiACParams &_params) { THIS_REF = _params; };
};

/**
 * Implements the Bill Williams' Accelerator/Decelerator oscillator.
 */
class Indi_AC : public Indicator<IndiACParams> {
 protected:
  /* Protected methods */

  /**
   * Initialize.
   */
  void Init() {
    switch (Get<int>(STRUCT_ENUM(IndicatorDataParams, IDATA_PARAM_IDSTYPE))) {
      case IDATA_ICUSTOM:
        Set<int>(STRUCT_ENUM(IndicatorDataParams, IDATA_PARAM_MAX_MODES), 2);
        break;
    }
  }

 public:
  /**
   * Class constructor.
   */
  Indi_AC(IndiACParams &_p, ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_BUILTIN, IndicatorData *_indi_src = NULL,
          int _indi_src_mode = 0)
      : Indicator(_p, IndicatorDataParams::GetInstance(1, TYPE_DOUBLE, _idstype, IDATA_RANGE_MIXED, _indi_src_mode),
                  _indi_src) {
    Init();
  }

  Indi_AC(int _shift = 0, ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_BUILTIN, IndicatorData *_indi_src = NULL,
          int _indi_src_mode = 0)
      : Indicator(IndiACParams(),
                  IndicatorDataParams::GetInstance(1, TYPE_DOUBLE, _idstype, IDATA_RANGE_MIXED, _indi_src_mode),
                  _indi_src) {
    Init();
  }
  /**
   * Returns possible data source types. It is a bit mask of ENUM_INDI_SUITABLE_DS_TYPE.
   */
  unsigned int GetSuitableDataSourceTypes() override {
    return INDI_SUITABLE_DS_TYPE_CANDLE | INDI_SUITABLE_DS_TYPE_BASE_ONLY;
  }

 public:
  /**
   * Returns possible data source modes. It is a bit mask of ENUM_IDATA_SOURCE_TYPE.
   */
  unsigned int GetPossibleDataModes() override {
    return IDATA_BUILTIN | IDATA_ONCALCULATE | IDATA_ICUSTOM | IDATA_INDICATOR;
  }

  /**
   * Returns the indicator value.
   *
   * @docs
   * - https://docs.mql4.com/indicators/iac
   * - https://www.mql5.com/en/docs/indicators/iac
   */
  static double iAC(string _symbol = NULL, ENUM_TIMEFRAMES _tf = PERIOD_CURRENT, int _shift = 0,
                    IndicatorData *_obj = NULL) {
#ifdef __MQL__
#ifdef __MQL4__
    return ::iAC(_symbol, _tf, _shift);
#else  // __MQL5__
    INDICATOR_BUILTIN_CALL_AND_RETURN(::iAC(_symbol, _tf), 0, _shift);
#endif
#else  // Non-MQL.
    // @todo: Use Platform class.
    RUNTIME_ERROR(
        "Not implemented. Please use an On-Indicator mode and attach "
        "indicator via Platform::Add/AddWithDefaultBindings().");
    return DBL_MAX;
#endif
  }

  /**
   * Calculates AC on the array of values.
   */
  static double iACOnArray(INDICATOR_CALCULATE_PARAMS_LONG, int _abs_shift, IndiBufferCache<double> *_cache,
                           bool _recalculate = false) {
    _cache PTR_DEREF SetPriceBuffer(_open, _high, _low, _close);

    if (!_cache PTR_DEREF HasBuffers()) {
      _cache PTR_DEREF AddBuffer<NativeValueStorage<double>>(1);
    }

    if (_recalculate) {
      _cache PTR_DEREF ResetPrevCalculated();
    }

    _cache PTR_DEREF SetPrevCalculated(Indi_AC::Calculate(INDICATOR_CALCULATE_GET_PARAMS_LONG,
                                                          _cache PTR_DEREF GetBuffer<double>(0)));

    return _cache PTR_DEREF GetTailValue<double>(0, _abs_shift);
  }

  /**
   * On-indicator version of AC.
   */
  static double iAC(IndicatorData *_indi, int _rel_shift = 0) {
    INDI_REQUIRE_BARS_OR_RETURN_EMPTY(_indi, 38);
    INDICATOR_CALCULATE_POPULATE_PARAMS_AND_CACHE_LONG(_indi, "");
    return iACOnArray(INDICATOR_CALCULATE_POPULATED_PARAMS_LONG, _rel_shift, _cache);
  }

  /**
   * OnCalculate() method for AC indicator.
   */
  static int Calculate(INDICATOR_CALCULATE_METHOD_PARAMS_LONG, ValueStorage<double> &_ac_buff) {
    if (rates_total < 38) return 0;

    // AO needs 34 bars, its SMA(5) needs 4 more.
    int start = prev_calculated > 1 ? prev_calculated - 1 : 37;

    for (int i = start; i < rates_total && !IsStopped(); i++) {
      // AO at bar i.
      double _fast = 0.0;
      double _slow = 0.0;

      for (int j = 0; j < 5; j++) {
        _fast += (high[i - j].Get() + low[i - j].Get()) / 2.0;
      }

      for (int j = 0; j < 34; j++) {
        _slow += (high[i - j].Get() + low[i - j].Get()) / 2.0;
      }

      double _ao = _fast / 5.0 - _slow / 34.0;

      // SMA(5) of AO over the last 5 bars.
      double _ao_sum = 0.0;

      for (int j = 0; j < 5; j++) {
        int k = i - j;
        double _f = 0.0;
        double _s = 0.0;

        for (int m = 0; m < 5; m++) {
          _f += (high[k - m].Get() + low[k - m].Get()) / 2.0;
        }

        for (int m = 0; m < 34; m++) {
          _s += (high[k - m].Get() + low[k - m].Get()) / 2.0;
        }

        _ao_sum += _f / 5.0 - _s / 34.0;
      }

      _ac_buff[i] = _ao - _ao_sum / 5.0;
    }

    return rates_total;
  }

  /**
   * Returns the indicator's value.
   */
  virtual IndicatorDataEntryValue GetEntryValue(int _mode = 0, int _abs_shift = 0) override {
    IndicatorDataEntryValue _value = EMPTY_VALUE;
    switch (Get<ENUM_IDATA_SOURCE_TYPE>(STRUCT_ENUM(IndicatorDataParams, IDATA_PARAM_IDSTYPE))) {
      case IDATA_BUILTIN:
        _value = Indi_AC::iAC(GetSymbol(), GetTf(), ToRelShift(_abs_shift), THIS_PTR);
        break;
      case IDATA_ONCALCULATE:
      case IDATA_INDICATOR:
        _value = Indi_AC::iAC(THIS_PTR, ToRelShift(_abs_shift));
        break;
      case IDATA_ICUSTOM:
        _value = iCustom(istate.handle, GetSymbol(), GetTf(), iparams.GetCustomIndicatorName(), _mode,
                         ToRelShift(_abs_shift));
        break;
      default:
        SetUserError(ERR_INVALID_PARAMETER);
    }
    return _value;
  }

  /**
   * Returns reusable indicator with the same candle indicator as given indicator's one.
   */
  static Indi_AC *GetCached(IndicatorData *_indi) {
    Indi_AC *_ptr;
    // There will be only one Indi_AC per IndicatorCandle instance.
    string _key = Util::MakeKey(_indi PTR_DEREF GetCandle() PTR_DEREF GetId());
    if (!Objects<Indi_AC>::TryGet(_key, _ptr)) {
      _ptr = Objects<Indi_AC>::Set(_key, new Indi_AC());
      // Assigning the same candle indicator for AC as in _indi.
      _ptr PTR_DEREF SetDataSource(_indi PTR_DEREF GetCandle());
    }
    return _ptr;
  }
};

#ifndef __MQL4__
// Defines global functions (for MQL4 backward compability).
double iAC(string _symbol, int _tf, int _shift) {
  ResetLastError();
  return Indi_AC::iAC(_symbol, (ENUM_TIMEFRAMES)_tf, _shift);
}
#endif

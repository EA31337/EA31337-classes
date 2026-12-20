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

// Structs.
struct IndiATRParams : IndicatorParams {
  unsigned int period;
  // Struct constructors.
  IndiATRParams(unsigned int _period = 14, int _shift = 0) : IndicatorParams(INDI_ATR), period(_period) {
    shift = _shift;
    SetCustomIndicatorName("Examples\\ATR");
  };
  IndiATRParams(IndiATRParams &_params) { THIS_REF = _params; };
};

/**
 * Implements the Average True Range indicator.
 *
 * Note: It doesn't give independent signals. It is used to define volatility (trend strength).
 */
class Indi_ATR : public Indicator<IndiATRParams> {
 public:
  /**
   * Class constructor.
   */
  Indi_ATR(IndiATRParams &_p, ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_BUILTIN, IndicatorData *_indi_src = NULL,
           int _indi_src_mode = 0)
      : Indicator(_p, IndicatorDataParams::GetInstance(1, TYPE_DOUBLE, _idstype, IDATA_RANGE_MIXED, _indi_src_mode),
                  _indi_src) {}
  Indi_ATR(int _shift = 0, ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_BUILTIN, IndicatorData *_indi_src = NULL,
           int _indi_src_mode = 0)
      : Indicator(IndiATRParams(),
                  IndicatorDataParams::GetInstance(1, TYPE_DOUBLE, _idstype, IDATA_RANGE_MIXED, _indi_src_mode),
                  _indi_src){};
  /**
   * Returns possible data source types. It is a bit mask of ENUM_INDI_SUITABLE_DS_TYPE.
   */
  unsigned int GetSuitableDataSourceTypes() override {
    return INDI_SUITABLE_DS_TYPE_CANDLE | INDI_SUITABLE_DS_TYPE_BASE_ONLY;
  }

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
   * - https://docs.mql4.com/indicators/iatr
   * - https://www.mql5.com/en/docs/indicators/iatr
   */
  static double iATR(string _symbol, ENUM_TIMEFRAMES _tf, unsigned int _period, int _shift = 0,
                     IndicatorData *_obj = NULL) {
#ifdef __MQL__
#ifdef __MQL4__
    return ::iATR(_symbol, _tf, _period, _shift);
#else  // __MQL5__
    INDICATOR_BUILTIN_CALL_AND_RETURN(::iATR(_symbol, _tf, _period), 0, _shift);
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
   * Calculates ATR on the array of values.
   */
  static double iATROnArray(INDICATOR_CALCULATE_PARAMS_LONG, int _period, int _abs_shift,
                            IndiBufferCache<double> *_cache, bool _recalculate = false) {
    _cache PTR_DEREF SetPriceBuffer(_open, _high, _low, _close);

    if (!_cache PTR_DEREF HasBuffers()) {
      _cache PTR_DEREF AddBuffer<NativeValueStorage<double>>(1);
    }

    if (_recalculate) {
      _cache PTR_DEREF ResetPrevCalculated();
    }

    _cache PTR_DEREF SetPrevCalculated(Indi_ATR::Calculate(INDICATOR_CALCULATE_GET_PARAMS_LONG,
                                                           _cache PTR_DEREF GetBuffer<double>(0), _period));

    return _cache PTR_DEREF GetTailValue<double>(0, _abs_shift);
  }

  /**
   * On-indicator version of ATR.
   */
  static double iATR(IndicatorData *_indi, int _period, int _rel_shift = 0) {
    INDI_REQUIRE_BARS_OR_RETURN_EMPTY(_indi, _period);
    INDICATOR_CALCULATE_POPULATE_PARAMS_AND_CACHE_LONG(_indi, Util::MakeKey(_period));
    return iATROnArray(INDICATOR_CALCULATE_POPULATED_PARAMS_LONG, _period, _rel_shift, _cache);
  }

  /**
   * OnCalculate() method for ATR indicator.
   */
  static int Calculate(INDICATOR_CALCULATE_METHOD_PARAMS_LONG, ValueStorage<double> &_atr_buff, int _period) {
    if (rates_total < _period) return 0;

    int start = prev_calculated > 1 ? prev_calculated - 1 : _period - 1;

    for (int i = start; i < rates_total && !IsStopped(); i++) {
      double _tr;

      if (i == 0) {
        _tr = high[0].Get() - low[0].Get();
      } else {
        _tr = MathMax(high[i].Get() - low[i].Get(),
                      MathMax(MathAbs(high[i].Get() - close[i - 1].Get()),
                              MathAbs(low[i].Get() - close[i - 1].Get())));
      }

      if (i == (int)_period - 1) {
        // Seed: simple average of the first `period` true ranges.
        double _sum = 0.0;

        for (int j = 0; j < (int)_period; j++) {
          if (j == 0) {
            _sum += high[0].Get() - low[0].Get();
          } else {
            _sum += MathMax(high[j].Get() - low[j].Get(),
                            MathMax(MathAbs(high[j].Get() - close[j - 1].Get()),
                                    MathAbs(low[j].Get() - close[j - 1].Get())));
          }
        }

        _atr_buff[i] = _sum / (double)_period;
      } else {
        _atr_buff[i] = (_atr_buff[i - 1].Get() * ((double)_period - 1.0) + _tr) / (double)_period;
      }
    }

    return rates_total;
  }

  /**
   * Returns the indicator's value.
   */
  virtual IndicatorDataEntryValue GetEntryValue(int _mode = 0, int _abs_shift = 0) {
    double _value = EMPTY_VALUE;
    switch (Get<ENUM_IDATA_SOURCE_TYPE>(STRUCT_ENUM(IndicatorDataParams, IDATA_PARAM_IDSTYPE))) {
      case IDATA_BUILTIN:
        _value = Indi_ATR::iATR(GetSymbol(), GetTf(), GetPeriod(), ToRelShift(_abs_shift), THIS_PTR);
        break;
      case IDATA_ONCALCULATE:
      case IDATA_INDICATOR:
        _value = Indi_ATR::iATR(THIS_PTR, GetPeriod(), ToRelShift(_abs_shift));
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
  static Indi_ATR *GetCached(IndicatorData *_indi, int _period) {
    Indi_ATR *_ptr;
    // There will be only one Indi_ATR per IndicatorCandle instance and period.
    // The period has to be part of the key: indicators such as the Ultimate
    // Oscillator request several ATRs with different periods over the same
    // candle, and sharing one instance would make them all use the first period.
    string _key = Util::MakeKey(_indi PTR_DEREF GetCandle() PTR_DEREF GetId(), _period);
    if (!Objects<Indi_ATR>::TryGet(_key, _ptr)) {
      IndiATRParams _params(_period);
      _ptr = Objects<Indi_ATR>::Set(_key, new Indi_ATR(_params));
      // Assigning the same candle indicator for ATR as in _indi.
      _ptr PTR_DEREF SetDataSource(_indi PTR_DEREF GetCandle());
    }
    return _ptr;
  }

  /* Getters */

  /**
   * Get period value.
   */
  unsigned int GetPeriod() { return iparams.period; }

  /* Setters */

  /**
   * Set period value.
   */
  void SetPeriod(unsigned int _period) {
    istate.is_changed = true;
    iparams.period = _period;
  }
};

#ifndef __MQL4__
// Defines global functions (for MQL4 backward compability).
double iATR(string _symbol, int _tf, int _period, int _shift) {
  ResetLastError();
  return Indi_ATR::iATR(_symbol, (ENUM_TIMEFRAMES)_tf, _period, _shift);
}
#endif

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
#include "Price/Indi_Price.h"

// Structs.
struct IndiADXParams : IndicatorParams {
  unsigned int period;
  ENUM_APPLIED_PRICE applied_price;
  // Struct constructors.
  IndiADXParams(unsigned int _period = 14, ENUM_APPLIED_PRICE _ap = PRICE_TYPICAL, int _shift = 0)
      : period(_period), applied_price(_ap), IndicatorParams(INDI_ADX) {
    SetShift(_shift);
    if (custom_indi_name == "") {
      SetCustomIndicatorName("Examples\\ADX");
    }
  };
};

/**
 * Implements the Average Directional Movement Index indicator.
 */
class Indi_ADX : public Indicator<IndiADXParams> {
 protected:
  /* Protected methods */

  void Init() {}

 public:
  /**
   * Class constructor.
   */
  Indi_ADX(IndiADXParams &_p, ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_BUILTIN, IndicatorData *_indi_src = NULL,
           int _indi_src_mode = 0)
      : Indicator(_p,
                  IndicatorDataParams::GetInstance(FINAL_INDI_ADX_LINE_ENTRY, TYPE_DOUBLE, _idstype, IDATA_RANGE_RANGE,
                                                   _indi_src_mode),
                  _indi_src) {
    Init();
  }

  Indi_ADX(int _shift = 0, ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_BUILTIN, IndicatorData *_indi_src = NULL,
           int _indi_src_mode = 0)
      : Indicator(IndiADXParams(),
                  IndicatorDataParams::GetInstance(FINAL_INDI_ADX_LINE_ENTRY, TYPE_DOUBLE, _idstype, IDATA_RANGE_RANGE,
                                                   _indi_src_mode),
                  _indi_src) {
    Init();
  }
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
   * Checks if indicator entry values are valid.
   */
  virtual bool IsValidEntry(IndicatorDataEntry &_entry) {
    return Indicator<IndiADXParams>::IsValidEntry(_entry) && _entry.IsWithinRange(0.0, 100.0);
  }

  /**
   * Returns the indicator value.
   *
   * @docs
   * - https://docs.mql4.com/indicators/iadx
   * - https://www.mql5.com/en/docs/indicators/iadx
   */
  static double iADX(string _symbol, ENUM_TIMEFRAMES _tf, unsigned int _period,
                     ENUM_APPLIED_PRICE _applied_price,  // (MT5): not used
                     int _mode = LINE_MAIN_ADX,          // (MT4/MT5): 0 - MODE_MAIN/MAIN_LINE, 1 -
                                                         // MODE_PLUSDI/PLUSDI_LINE, 2 - MODE_MINUSDI/MINUSDI_LINE
                     int _shift = 0, IndicatorData *_obj = NULL) {
#ifdef __MQL__
#ifdef __MQL4__
    return ::iADX(_symbol, _tf, _period, _applied_price, _mode, _shift);
#else  // __MQL5__
    INDICATOR_BUILTIN_CALL_AND_RETURN(::iADX(_symbol, _tf, _period), _mode, _shift);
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
   * Calculates ADX on the array of values.
   */
  static double iADXOnArray(INDICATOR_CALCULATE_PARAMS_LONG, int _period, int _mode, int _abs_shift,
                            IndiBufferCache<double> *_cache, bool _recalculate = false) {
    _cache PTR_DEREF SetPriceBuffer(_open, _high, _low, _close);

    if (!_cache PTR_DEREF HasBuffers()) {
      _cache PTR_DEREF AddBuffer<NativeValueStorage<double>>(FINAL_INDI_ADX_LINE_ENTRY);
    }

    if (_recalculate) {
      _cache PTR_DEREF ResetPrevCalculated();
    }

    _cache PTR_DEREF SetPrevCalculated(Indi_ADX::Calculate(INDICATOR_CALCULATE_GET_PARAMS_LONG,
                                                           _cache PTR_DEREF GetBuffer<double>(0),
                                                           _cache PTR_DEREF GetBuffer<double>(1),
                                                           _cache PTR_DEREF GetBuffer<double>(2), _period));

    return _cache PTR_DEREF GetTailValue<double>(_mode, _abs_shift);
  }

  /**
   * On-indicator version of ADX.
   */
  static double iADX(IndicatorData *_indi, int _period, int _mode = LINE_MAIN_ADX, int _rel_shift = 0) {
    INDI_REQUIRE_BARS_OR_RETURN_EMPTY(_indi, _period * 2);
    INDICATOR_CALCULATE_POPULATE_PARAMS_AND_CACHE_LONG(_indi, Util::MakeKey(_period));
    return iADXOnArray(INDICATOR_CALCULATE_POPULATED_PARAMS_LONG, _period, _mode, _rel_shift, _cache);
  }

  /**
   * OnCalculate() method for ADX indicator.
   */
  static int Calculate(INDICATOR_CALCULATE_METHOD_PARAMS_LONG, ValueStorage<double> &_adx_buff,
                       ValueStorage<double> &_pdi_buff, ValueStorage<double> &_ndi_buff, int _period) {
    if (rates_total < _period * 2) return 0;

    int start = prev_calculated > 1 ? prev_calculated - 1 : _period;

    // Wilder-smoothed sums, seeded with the sum of the first `period` values.
    double _tr_sum = 0.0;
    double _plus_sum = 0.0;
    double _minus_sum = 0.0;

    for (int i = 1; i <= (int)_period; i++) {
      double _up = high[i].Get() - high[i - 1].Get();
      double _down = low[i - 1].Get() - low[i].Get();

      _plus_sum += (_up > _down && _up > 0.0) ? _up : 0.0;
      _minus_sum += (_down > _up && _down > 0.0) ? _down : 0.0;
      _tr_sum += MathMax(high[i].Get() - low[i].Get(),
                         MathMax(MathAbs(high[i].Get() - close[i - 1].Get()),
                                 MathAbs(low[i].Get() - close[i - 1].Get())));
    }

    // DX values are needed to seed the ADX line.
    ARRAY(double, _dx);
    ArrayResize(_dx, rates_total);

    for (int i = 0; i < rates_total; i++) _dx[i] = 0.0;

    for (int i = (int)_period; i < rates_total && !IsStopped(); i++) {
      if (i > (int)_period) {
        double _up = high[i].Get() - high[i - 1].Get();
        double _down = low[i - 1].Get() - low[i].Get();
        double _tr = MathMax(high[i].Get() - low[i].Get(),
                             MathMax(MathAbs(high[i].Get() - close[i - 1].Get()),
                                     MathAbs(low[i].Get() - close[i - 1].Get())));

        _tr_sum = _tr_sum - _tr_sum / (double)_period + _tr;
        _plus_sum = _plus_sum - _plus_sum / (double)_period + ((_up > _down && _up > 0.0) ? _up : 0.0);
        _minus_sum = _minus_sum - _minus_sum / (double)_period + ((_down > _up && _down > 0.0) ? _down : 0.0);
      }

      double _pdi = _tr_sum != 0.0 ? (100.0 * _plus_sum) / _tr_sum : 0.0;
      double _ndi = _tr_sum != 0.0 ? (100.0 * _minus_sum) / _tr_sum : 0.0;

      _pdi_buff[i] = _pdi;
      _ndi_buff[i] = _ndi;

      double _sum = _pdi + _ndi;
      _dx[i] = _sum != 0.0 ? (100.0 * MathAbs(_pdi - _ndi)) / _sum : 0.0;
    }

    // ADX is the Wilder-smoothed DX, seeded with the average of the first
    // `period` DX values.
    int _first_dx = (int)_period;
    int _last_seed = _first_dx + (int)_period - 1;

    if (_last_seed >= rates_total) return rates_total;

    double _dx_sum = 0.0;

    for (int i = _first_dx; i <= _last_seed; i++) _dx_sum += _dx[i];

    double _adx = _dx_sum / (double)_period;
    _adx_buff[_last_seed] = _adx;

    for (int i = _last_seed + 1; i < rates_total && !IsStopped(); i++) {
      _adx = (_adx * ((double)_period - 1.0) + _dx[i]) / (double)_period;
      _adx_buff[i] = _adx;
    }

    return rates_total;
  }

  /**
   * Returns the indicator's value.
   */
  virtual IndicatorDataEntryValue GetEntryValue(int _mode = LINE_MAIN_ADX, int _abs_shift = 0) {
    double _value = EMPTY_VALUE;
    switch (Get<ENUM_IDATA_SOURCE_TYPE>(STRUCT_ENUM(IndicatorDataParams, IDATA_PARAM_IDSTYPE))) {
      case IDATA_BUILTIN:
        _value = Indi_ADX::iADX(GetSymbol(), GetTf(), GetPeriod(), GetAppliedPrice(), _mode, ToRelShift(_abs_shift),
                                THIS_PTR);
        break;
      case IDATA_ONCALCULATE:
      case IDATA_INDICATOR:
        _value = Indi_ADX::iADX(THIS_PTR, GetPeriod(), _mode, ToRelShift(_abs_shift));
        break;
      case IDATA_ICUSTOM:
        _value = iCustom(istate.handle, GetSymbol(), GetTf(), iparams.GetCustomIndicatorName(), /*[*/ GetPeriod() /*]*/,
                         _mode, ToRelShift(_abs_shift));
        break;
      default:
        SetUserError(ERR_INVALID_PARAMETER);
        break;
    }
    return _value;
  }

  /* Getters */

  /**
   * Get period value.
   */
  unsigned int GetPeriod() { return iparams.period; }

  /**
   * Get applied price value.
   *
   * Note: Not used in MT5.
   */
  ENUM_APPLIED_PRICE GetAppliedPrice() override { return iparams.applied_price; }

  /* Setters */

  /**
   * Set period value.
   */
  void SetPeriod(unsigned int _period) {
    istate.is_changed = true;
    iparams.period = _period;
  }

  /**
   * Set applied price value.
   *
   * Note: Not used in MT5.
   */
  void SetAppliedPrice(ENUM_APPLIED_PRICE _applied_price) {
    istate.is_changed = true;
    iparams.applied_price = _applied_price;
  }
};

#ifndef __MQL4__
// Defines global functions (for MQL4 backward compability).
double iADX(string _symbol, int _tf, int _period, int _ap, int _mode, int _shift) {
  ResetLastError();
  return Indi_ADX::iADX(_symbol, (ENUM_TIMEFRAMES)_tf, _period, (ENUM_APPLIED_PRICE)_ap, (ENUM_INDI_ADX_LINE)_mode,
                        _shift);
}
#endif

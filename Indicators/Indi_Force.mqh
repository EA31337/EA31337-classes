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

/**
 * @file
 * Force Index Indicator
 *
 * The Force Index indicator is an oscillator that measures the force behind a price movement.
 * It uses the following three market data options:
 * 1. Direction of price change.
 * 2. Magnitude of price change.
 * 3. Trading volume.
 */

#ifndef __MQL__
// Allows the preprocessor to include a header file when it is needed.
#pragma once
#endif

// Includes.
#include "../Indicator/Indicator.h"
#include "../Indicators/Price/Indi_MA.h"
#include "../Storage/ValueStorage.h"
#include "../Storage/ValueStorage.applied_price.h"
#include "../Storage/ValueStorage.tick_volume.h"

// Structs.
struct IndiForceParams : IndicatorParams {
  unsigned int period;
  ENUM_MA_METHOD ma_method;
  ENUM_APPLIED_PRICE applied_price;
  // Struct constructors.
  IndiForceParams(unsigned int _period = 13, ENUM_MA_METHOD _ma_method = MODE_SMA, ENUM_APPLIED_PRICE _ap = PRICE_CLOSE,
                  int _shift = 0)
      : period(_period), ma_method(_ma_method), applied_price(_ap), IndicatorParams(INDI_FORCE) {
    shift = _shift;
    SetCustomIndicatorName("Examples\\Force_Index");
  };
  IndiForceParams(IndiForceParams &_params) { THIS_REF = _params; };
};

/**
 * Implements the Force Index indicator.
 */
class Indi_Force : public Indicator<IndiForceParams> {
 protected:
 public:
  /**
   * Class constructor.
   */
  Indi_Force(IndiForceParams &_p, ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_BUILTIN, IndicatorData *_indi_src = NULL,
             int _indi_src_mode = 0)
      : Indicator(_p, IndicatorDataParams::GetInstance(1, TYPE_DOUBLE, _idstype, IDATA_RANGE_MIXED, _indi_src_mode),
                  _indi_src) {}
  Indi_Force(int _shift = 0, ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_BUILTIN, IndicatorData *_indi_src = NULL,
             int _indi_src_mode = 0)
      : Indicator(IndiForceParams(),
                  IndicatorDataParams::GetInstance(1, TYPE_DOUBLE, _idstype, IDATA_RANGE_MIXED, _indi_src_mode),
                  _indi_src) {}
  /**
   * Returns possible data source types. It is a bit mask of ENUM_INDI_SUITABLE_DS_TYPE.
   */
  unsigned int GetSuitableDataSourceTypes() override {
    return INDI_SUITABLE_DS_TYPE_AP | INDI_SUITABLE_DS_TYPE_BASE_ONLY;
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
   * - https://docs.mql4.com/indicators/iforce
   * - https://www.mql5.com/en/docs/indicators/iforce
   */
  static double iForce(string _symbol, ENUM_TIMEFRAMES _tf, unsigned int _period, ENUM_MA_METHOD _ma_method,
                       ENUM_APPLIED_PRICE _applied_price, int _shift = 0, IndicatorData *_obj = NULL) {
#ifdef __MQL__
#ifdef __MQL4__
    return ::iForce(_symbol, _tf, _period, _ma_method, _applied_price, _shift);
#else  // __MQL5__
    INDICATOR_BUILTIN_CALL_AND_RETURN(::iForce(_symbol, _tf, _period, _ma_method, VOLUME_TICK), 0, _shift);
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
   * Calculates Force Index on another indicator.
   *
   * The applied price selects the data source's value storage (open, close,
   * median, ...), so the indicator works on any OHLC-compatible source.
   */
  static double iForce(IndicatorData *_target, IndicatorData *_source, unsigned int _period,
                       ENUM_MA_METHOD _ma_method, ENUM_APPLIED_PRICE _ap, int _rel_shift = 0) {
    INDI_REQUIRE_BARS_OR_RETURN_EMPTY(_source, _period + _rel_shift);

    ValueStorage<double> *_data = _source PTR_DEREF GetSpecificAppliedPriceValueStorage(_ap, _target);
    if (_data == NULL) {
      return EMPTY_VALUE;
    }

    bool _series = _data PTR_DEREF IsSeries();
    auto _at = [&](int _s) { return _series ? _data PTR_DEREF Fetch(_s) : _data PTR_DEREF FetchSeries(_s); };

    int _bars = (int)_source PTR_DEREF GetBars();

    ARRAY(double, _raw);
    ArrayResize(_raw, _bars);

    for (int i = 0; i < _bars; i++) {
      // Index 0 is the oldest bar.
      int _shift = _bars - 1 - i;
      double _price = _at(_shift);
      double _prev_price = _shift + 1 < _bars ? _at(_shift + 1) : _price;
      double _volume = (double)_source PTR_DEREF GetTickVolume(_shift);

      _raw[i] = i == 0 ? 0.0 : (_price - _prev_price) * _volume;
    }

    ARRAY(double, _ma);
    ArrayResize(_ma, _bars);

    // Moving average of the raw Force Index values, seeded the same way as
    // Indi_MA (EMA from the first value, the others from the first full
    // window).
    double _smooth = 2.0 / (1.0 + (double)_period);

    for (int i = 0; i < _bars; i++) {
      switch (_ma_method) {
        case MODE_EMA: {
          if (i == 0) {
            _ma[i] = _raw[i];
          } else {
            _ma[i] = _raw[i] * _smooth + _ma[i - 1] * (1.0 - _smooth);
          }
          break;
        }
        case MODE_SMMA: {
          if (i < (int)_period - 1) {
            _ma[i] = 0.0;
          } else if (i == (int)_period - 1) {
            double _sum = 0.0;
            for (int j = 0; j < (int)_period; j++) _sum += _raw[i - j];
            _ma[i] = _sum / (double)_period;
          } else {
            _ma[i] = (_ma[i - 1] * ((double)_period - 1.0) + _raw[i]) / (double)_period;
          }
          break;
        }
        case MODE_LWMA: {
          if (i < (int)_period - 1) {
            _ma[i] = 0.0;
          } else {
            double _sum = 0.0;
            double _weight_sum = 0.0;
            for (int j = 0; j < (int)_period; j++) {
              _sum += ((double)_period - j) * _raw[i - j];
              _weight_sum += (double)_period - j;
            }
            _ma[i] = _sum / _weight_sum;
          }
          break;
        }
        default: {
          if (i < (int)_period - 1) {
            _ma[i] = 0.0;
          } else {
            double _sum = 0.0;
            for (int j = 0; j < (int)_period; j++) _sum += _raw[i - j];
            _ma[i] = _sum / (double)_period;
          }
          break;
        }
      }
    }

    int _index = _bars - 1 - _rel_shift;

    if (_index < (int)_period - 1 || _index >= _bars) {
      return EMPTY_VALUE;
    }

    return _ma[_index];
  }

  /**
   * Returns the indicator's value.
   */
  virtual IndicatorDataEntryValue GetEntryValue(int _mode = 0, int _abs_shift = 0) {
    double _value = EMPTY_VALUE;
    switch (Get<ENUM_IDATA_SOURCE_TYPE>(STRUCT_ENUM(IndicatorDataParams, IDATA_PARAM_IDSTYPE))) {
      case IDATA_BUILTIN:
        _value = Indi_Force::iForce(GetSymbol(), GetTf(), GetPeriod(), GetMAMethod(), GetAppliedPrice(),
                                    ToRelShift(_abs_shift), THIS_PTR);
        break;
      case IDATA_ONCALCULATE:
      case IDATA_INDICATOR:
        _value = Indi_Force::iForce(THIS_PTR, GetDataSource(), GetPeriod(), GetMAMethod(), GetAppliedPrice(),
                                    ToRelShift(_abs_shift));
        break;
      case IDATA_ICUSTOM:
        _value = iCustom(istate.handle, GetSymbol(), GetTf(), iparams.GetCustomIndicatorName(), /*[*/ GetPeriod(),
                         GetMAMethod(), GetAppliedPrice(), VOLUME_TICK /*]*/, 0, ToRelShift(_abs_shift));
        break;
      default:
        SetUserError(ERR_INVALID_PARAMETER);
    }
    return _value;
  }

  /* Getters */

  /**
   * Get period value.
   */
  unsigned int GetPeriod() { return iparams.period; }

  /**
   * Get MA method.
   */
  ENUM_MA_METHOD GetMAMethod() { return iparams.ma_method; }

  /**
   * Get applied price value.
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
   * Set MA method.
   */
  void SetMAMethod(ENUM_MA_METHOD _ma_method) {
    istate.is_changed = true;
    iparams.ma_method = _ma_method;
  }

  /**
   * Set applied price value.
   */
  void SetAppliedPrice(ENUM_APPLIED_PRICE _applied_price) {
    istate.is_changed = true;
    iparams.applied_price = _applied_price;
  }
};

#ifndef __MQL4__
// Defines global functions (for MQL4 backward compability).
double iForce(string _symbol, int _tf, int _period, int _ma_method, int _ap, int _shift) {
  ResetLastError();
  return Indi_Force::iForce(_symbol, (ENUM_TIMEFRAMES)_tf, _period, (ENUM_MA_METHOD)_ma_method, (ENUM_APPLIED_PRICE)_ap,
                            _shift);
}
#endif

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

#ifndef __MQLBUILD__
// Indicator constants.
// @docs
// - https://www.mql5.com/en/docs/constants/indicatorconstants/lines
// Identifiers of indicator lines permissible when copying values of iIchimoku().
#define TENKANSEN_LINE 0    // Tenkan-sen line.
#define KIJUNSEN_LINE 1     // Kijun-sen line.
#define SENKOUSPANA_LINE 2  // Senkou Span A line.
#define SENKOUSPANB_LINE 3  // Senkou Span B line.
#define CHIKOUSPAN_LINE 4   // Chikou Span line.
#endif

// Enums.
// Ichimoku Kinko Hyo identifiers used in Ichimoku indicator.
enum ENUM_ICHIMOKU_LINE {
#ifdef __MQL4__
  LINE_TENKANSEN = MODE_TENKANSEN,      // Tenkan-sen line.
  LINE_KIJUNSEN = MODE_KIJUNSEN,        // Kijun-sen line.
  LINE_SENKOUSPANA = MODE_SENKOUSPANA,  // Senkou Span A line.
  LINE_SENKOUSPANB = MODE_SENKOUSPANB,  // Senkou Span B line.
  LINE_CHIKOUSPAN = MODE_CHIKOUSPAN,    // Chikou Span line.
#else
  LINE_TENKANSEN = TENKANSEN_LINE,      // Tenkan-sen line.
  LINE_KIJUNSEN = KIJUNSEN_LINE,        // Kijun-sen line.
  LINE_SENKOUSPANA = SENKOUSPANA_LINE,  // Senkou Span A line.
  LINE_SENKOUSPANB = SENKOUSPANB_LINE,  // Senkou Span B line.
  LINE_CHIKOUSPAN = CHIKOUSPAN_LINE,    // Chikou Span line.
#endif
  FINAL_ICHIMOKU_LINE_ENTRY,
};

// Structs.
struct IndiIchimokuParams : IndicatorParams {
  unsigned int tenkan_sen;
  unsigned int kijun_sen;
  unsigned int senkou_span_b;
  // Struct constructors.
  IndiIchimokuParams(unsigned int _ts = 9, unsigned int _ks = 26, unsigned int _ss_b = 52, int _shift = 0)
      : IndicatorParams(INDI_ICHIMOKU), tenkan_sen(_ts), kijun_sen(_ks), senkou_span_b(_ss_b) {
    shift = _shift;
    SetCustomIndicatorName("Examples\\Ichimoku");
  };
  IndiIchimokuParams(IndiIchimokuParams &_params) { THIS_REF = _params; };
};

/**
 * Implements the Ichimoku Kinko Hyo indicator.
 */
class Indi_Ichimoku : public Indicator<IndiIchimokuParams> {
 protected:
  /* Protected methods */

  /**
   * Initialize.
   */
  void Init() {}

 public:
  /**
   * Class constructor.
   */
  Indi_Ichimoku(IndiIchimokuParams &_p, ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_BUILTIN,
                IndicatorData *_indi_src = NULL, int _indi_src_mode = 0)
      : Indicator(_p,
                  IndicatorDataParams::GetInstance(FINAL_ICHIMOKU_LINE_ENTRY, TYPE_DOUBLE, _idstype, IDATA_RANGE_PRICE,
                                                   _indi_src_mode),
                  _indi_src) {
    Init();
  }
  Indi_Ichimoku(int _shift = 0, ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_BUILTIN, IndicatorData *_indi_src = NULL,
                int _indi_src_mode = 0)
      : Indicator(IndiIchimokuParams(),
                  IndicatorDataParams::GetInstance(FINAL_ICHIMOKU_LINE_ENTRY, TYPE_DOUBLE, _idstype, IDATA_RANGE_PRICE,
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
   * @param
   * _mode int
   * - MT4: 1 - MODE_TENKANSEN, 2 - MODE_KIJUNSEN, 3 - MODE_SENKOUSPANA, 4 - MODE_SENKOUSPANB, 5 - MODE_CHIKOUSPAN
   * - MT5: 0 - TENKANSEN_LINE, 1 - KIJUNSEN_LINE, 2 - SENKOUSPANA_LINE, 3 - SENKOUSPANB_LINE, 4 - CHIKOUSPAN_LINE
   * @docs
   * - https://docs.mql4.com/indicators/iichimoku
   * - https://www.mql5.com/en/docs/indicators/iichimoku
   */
  static double iIchimoku(string _symbol, ENUM_TIMEFRAMES _tf, int _tenkan_sen, int _kijun_sen, int _senkou_span_b,
                          int _mode, int _shift = 0, IndicatorData *_obj = NULL) {
#ifdef __MQL__
#ifdef __MQL4__
    return ::iIchimoku(_symbol, _tf, _tenkan_sen, _kijun_sen, _senkou_span_b, _mode, _shift);
#else  // __MQL5__
    INDICATOR_BUILTIN_CALL_AND_RETURN(::iIchimoku(_symbol, _tf, _tenkan_sen, _kijun_sen, _senkou_span_b), _mode,
                                      _shift);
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
   * Calculates Ichimoku on the array of values.
   */
  static double iIchimokuOnArray(INDICATOR_CALCULATE_PARAMS_LONG, int _tenkan_sen, int _kijun_sen,
                                 int _senkou_span_b, int _mode, int _rel_shift, IndiBufferCache<double> *_cache,
                                 bool _recalculate = false) {
    _cache PTR_DEREF SetPriceBuffer(_open, _high, _low, _close);

    if (!_cache PTR_DEREF HasBuffers()) {
      _cache PTR_DEREF AddBuffer<NativeValueStorage<double>>(FINAL_ICHIMOKU_LINE_ENTRY);
    }

    if (_recalculate) {
      _cache PTR_DEREF ResetPrevCalculated();
    }

    _cache PTR_DEREF SetPrevCalculated(Indi_Ichimoku::Calculate(
        INDICATOR_CALCULATE_GET_PARAMS_LONG, _cache PTR_DEREF GetBuffer<double>(LINE_TENKANSEN),
        _cache PTR_DEREF GetBuffer<double>(LINE_KIJUNSEN), _cache PTR_DEREF GetBuffer<double>(LINE_SENKOUSPANA),
        _cache PTR_DEREF GetBuffer<double>(LINE_SENKOUSPANB), _cache PTR_DEREF GetBuffer<double>(LINE_CHIKOUSPAN),
        _tenkan_sen, _kijun_sen, _senkou_span_b));

    return _cache PTR_DEREF GetTailValue<double>(_mode, _rel_shift);
  }

  /**
   * On-indicator version of Ichimoku.
   */
  static double iIchimoku(IndicatorData *_indi, int _tenkan_sen, int _kijun_sen, int _senkou_span_b, int _mode,
                          int _rel_shift = 0) {
    INDI_REQUIRE_BARS_OR_RETURN_EMPTY(_indi, _senkou_span_b + _kijun_sen);
    INDICATOR_CALCULATE_POPULATE_PARAMS_AND_CACHE_LONG(_indi, Util::MakeKey(_tenkan_sen, _kijun_sen, _senkou_span_b));
    return iIchimokuOnArray(INDICATOR_CALCULATE_POPULATED_PARAMS_LONG, _tenkan_sen, _kijun_sen, _senkou_span_b, _mode,
                            _rel_shift, _cache);
  }

  /**
   * OnCalculate() method for Ichimoku indicator.
   *
   * Tenkan-sen and Kijun-sen are the midpoints of their high/low ranges. Senkou
   * Span A is the average of the two, Senkou Span B is the midpoint of its own
   * range and Chikou Span is the close price. MetaTrader plots the Senkou spans
   * and the Chikou span `kijun` bars forward/backward, which the framework
   * emulates by reading those buffers `kijun` bars back.
   */
  static int Calculate(INDICATOR_CALCULATE_METHOD_PARAMS_LONG, ValueStorage<double> &_tenkan_buff,
                       ValueStorage<double> &_kijun_buff, ValueStorage<double> &_senkou_a_buff,
                       ValueStorage<double> &_senkou_b_buff, ValueStorage<double> &_chikou_buff, int _tenkan_sen,
                       int _kijun_sen, int _senkou_span_b) {
    if (rates_total < _senkou_span_b) return 0;

    int start = prev_calculated > 1 ? prev_calculated - 1 : 0;

    for (int i = start; i < rates_total && !IsStopped(); i++) {
      // Tenkan-sen.
      if (i >= _tenkan_sen - 1) {
        double _highest = high[i].Get();
        double _lowest = low[i].Get();

        for (int j = 1; j < _tenkan_sen; j++) {
          _highest = MathMax(_highest, high[i - j].Get());
          _lowest = MathMin(_lowest, low[i - j].Get());
        }

        _tenkan_buff[i] = (_highest + _lowest) / 2.0;
      } else {
        _tenkan_buff[i] = 0.0;
      }

      // Kijun-sen.
      if (i >= _kijun_sen - 1) {
        double _highest = high[i].Get();
        double _lowest = low[i].Get();

        for (int j = 1; j < _kijun_sen; j++) {
          _highest = MathMax(_highest, high[i - j].Get());
          _lowest = MathMin(_lowest, low[i - j].Get());
        }

        _kijun_buff[i] = (_highest + _lowest) / 2.0;
      } else {
        _kijun_buff[i] = 0.0;
      }

      // Senkou Span A.
      _senkou_a_buff[i] = i >= _kijun_sen - 1 ? (_tenkan_buff[i].Get() + _kijun_buff[i].Get()) / 2.0 : 0.0;

      // Senkou Span B.
      if (i >= _senkou_span_b - 1) {
        double _highest = high[i].Get();
        double _lowest = low[i].Get();

        for (int j = 1; j < _senkou_span_b; j++) {
          _highest = MathMax(_highest, high[i - j].Get());
          _lowest = MathMin(_lowest, low[i - j].Get());
        }

        _senkou_b_buff[i] = (_highest + _lowest) / 2.0;
      } else {
        _senkou_b_buff[i] = 0.0;
      }

      // Chikou Span.
      _chikou_buff[i] = close[i].Get();
    }

    return rates_total;
  }

  /**
   * Returns the indicator's value.
   */
  IndicatorDataEntryValue GetEntryValue(int _mode = 0, int _abs_shift = 0) override {
    double _value = EMPTY_VALUE;
    switch (Get<ENUM_IDATA_SOURCE_TYPE>(STRUCT_ENUM(IndicatorDataParams, IDATA_PARAM_IDSTYPE))) {
      case IDATA_BUILTIN:
        _value = Indi_Ichimoku::iIchimoku(GetSymbol(), GetTf(), GetTenkanSen(), GetKijunSen(), GetSenkouSpanB(), _mode,
                                          ToRelShift(_abs_shift), THIS_PTR);
        break;
      case IDATA_ONCALCULATE:
      case IDATA_INDICATOR:
        _value = Indi_Ichimoku::iIchimoku(THIS_PTR, GetTenkanSen(), GetKijunSen(), GetSenkouSpanB(), _mode,
                                          ToRelShift(_abs_shift));
        break;
      case IDATA_ICUSTOM:
        _value = iCustom(istate.handle, GetSymbol(), GetTf(), iparams.GetCustomIndicatorName(), /*[*/ GetTenkanSen(),
                         GetKijunSen(), GetSenkouSpanB() /*]*/, _mode, ToRelShift(_abs_shift));
        break;
      default:
        SetUserError(ERR_INVALID_PARAMETER);
    }
    return _value;
  }

  /**
   * Alters indicator's struct value.
   */
  void GetEntryAlter(IndicatorDataEntry &_entry, int _rel_shift) override {
    Indicator<IndiIchimokuParams>::GetEntryAlter(_entry, _rel_shift);
    int _abs_shift = ToAbsShift(_rel_shift);
#ifdef __MQL4__
    // In MQL4 value of LINE_TENKANSEN is 1 (not 0 as in MQL5),
    // so we are duplicating it.
    _entry.values[0] = GetEntryValue(LINE_TENKANSEN, _abs_shift);
#endif
    // The Senkou spans and the Chikou span are read `kijun` bars back, so the
    // newest bars do not have a value yet. Reading past the history would index
    // the buffers with a negative position.
    if (_abs_shift + GetKijunSen() >= GetBars()) {
      _entry.values[LINE_SENKOUSPANA] = EMPTY_VALUE;
      _entry.values[LINE_SENKOUSPANB] = EMPTY_VALUE;
      _entry.values[LINE_CHIKOUSPAN] = EMPTY_VALUE;
      return;
    }
    _entry.values[LINE_SENKOUSPANA] = GetEntryValue(LINE_SENKOUSPANA, _abs_shift + GetKijunSen());
    _entry.values[LINE_SENKOUSPANB] = GetEntryValue(LINE_SENKOUSPANB, _abs_shift + GetKijunSen());
    _entry.values[LINE_CHIKOUSPAN] = GetEntryValue(LINE_CHIKOUSPAN, _abs_shift + GetKijunSen());
  }

  /**
   * Checks if indicator entry values are valid.
   */
  bool IsValidEntry(IndicatorDataEntry &_entry) override {
    return Indicator<IndiIchimokuParams>::IsValidEntry(_entry) && _entry.IsGt<double>(0);
  }

  /* Getters */

  /**
   * Get period of Tenkan-sen line.
   */
  unsigned int GetTenkanSen() { return iparams.tenkan_sen; }

  /**
   * Get period of Kijun-sen line.
   */
  unsigned int GetKijunSen() { return iparams.kijun_sen; }

  /**
   * Get period of Senkou Span B line.
   */
  unsigned int GetSenkouSpanB() { return iparams.senkou_span_b; }

  /* Setters */

  /**
   * Set period of Tenkan-sen line.
   */
  void SetTenkanSen(unsigned int _tenkan_sen) {
    istate.is_changed = true;
    iparams.tenkan_sen = _tenkan_sen;
  }

  /**
   * Set period of Kijun-sen line.
   */
  void SetKijunSen(unsigned int _kijun_sen) {
    istate.is_changed = true;
    iparams.kijun_sen = _kijun_sen;
  }

  /**
   * Set period of Senkou Span B line.
   */
  void SetSenkouSpanB(unsigned int _senkou_span_b) {
    istate.is_changed = true;
    iparams.senkou_span_b = _senkou_span_b;
  }
};

#ifndef __MQL4__
// Defines global functions (for MQL4 backward compability).
double iIchimoku(string _symbol, int _tf, int _ts, int _ks, int _ssb, int _mode, int _shift) {
  ResetLastError();
  return Indi_Ichimoku::iIchimoku(_symbol, (ENUM_TIMEFRAMES)_tf, _ts, _ks, _ssb, _mode, _shift);
}
#endif

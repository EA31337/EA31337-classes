//+------------------------------------------------------------------+
//|                                                EA31337 framework |
//|                                 Copyright 2016-2023, EA31337 Ltd |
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

// Prevents processing this includes file for the second time.
#ifndef INDI_MA_MQH
  #define INDI_MA_MQH

  // Includes.
  #include "../../Indicator/Indicator.h"
  #include "../../Refs.mqh"
  #include "../../Storage/Dict/Dict.h"
  #include "../../Storage/Dict/DictObject.h"
  #include "../../Storage/Singleton.h"
  #include "../../Storage/String.h"
  #include "../../Storage/ValueStorage.h"

  #ifndef __MQL__
// Enums.
// @see: https://www.mql5.com/en/docs/constants/indicatorconstants/enum_ma_method
enum ENUM_MA_METHOD {
  MODE_SMA = 0,  // Simple averaging.
  MODE_EMA,      // Exponential averaging.
  MODE_SMMA,     // Smoothed averaging.
  MODE_LWMA,     // Linear-weighted averaging.
};
  #endif

// Structs.
struct IndiMAParams : IndicatorParams {
  unsigned int period;
  unsigned int ma_shift;
  ENUM_MA_METHOD ma_method;
  ENUM_APPLIED_PRICE applied_array;
  // Struct constructors.
  /**
   * Regarding _ma_shift and _shift:
   * @see https://www.mql5.com/en/forum/146006#comment_3685589
   * "Always use MA shift 0 (ignore it) and use the regular shift, unless you are placing it on the chart for visual".
   */
   IndiMAParams(unsigned int _period = 13, int _ma_shift = 0, ENUM_MA_METHOD _ma_method = MODE_SMA,
                ENUM_APPLIED_PRICE _ap = PRICE_OPEN, int _shift = 10)
       : IndicatorParams(INDI_MA), period(_period), ma_shift(_ma_shift), ma_method(_ma_method), applied_array(_ap) {
    if (custom_indi_name == "") {
  #ifdef __MQL5__
      SetCustomIndicatorName("Examples\\Custom Moving Average");
  #else
      SetCustomIndicatorName("Custom Moving Averages");
  #endif
    }
    shift = _shift;
  };
  IndiMAParams(IndiMAParams &_params) { THIS_REF = _params; };
};

/**
 * Implements the Moving Average indicator.
 */
class Indi_MA : public Indicator<IndiMAParams> {
 public:
  /**
   * Class constructor.
   */
  Indi_MA(IndiMAParams &_p, ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_BUILTIN, IndicatorData *_indi_src = NULL,
          int _indi_src_mode = 0)
      : Indicator(_p, IndicatorDataParams::GetInstance(1, TYPE_DOUBLE, _idstype, IDATA_RANGE_PRICE, _indi_src_mode),
                  _indi_src) {}
  Indi_MA(int _shift = 0, ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_BUILTIN, IndicatorData *_indi_src = NULL,
          int _indi_src_mode = 0)
      : Indicator(IndiMAParams(),
                  IndicatorDataParams::GetInstance(1, TYPE_DOUBLE, _idstype, IDATA_RANGE_PRICE, _indi_src_mode),
                  _indi_src) {}
  /**
   * Returns possible data source types. It is a bit mask of ENUM_INDI_SUITABLE_DS_TYPE.
   */
  unsigned int GetSuitableDataSourceTypes() override { return INDI_SUITABLE_DS_TYPE_AP; }

  /**
   * Returns possible data source modes. It is a bit mask of ENUM_IDATA_SOURCE_TYPE.
   */
  unsigned int GetPossibleDataModes() override {
    return IDATA_BUILTIN | IDATA_ONCALCULATE | IDATA_ICUSTOM | IDATA_INDICATOR;
  }

  /**
   * Checks whether given data source satisfies our requirements.
   */
  bool OnCheckIfSuitableDataSource(IndicatorData *_ds) override {
    if (Indicator<IndiMAParams>::OnCheckIfSuitableDataSource(_ds)) {
      return true;
    }

    // Volume uses volume only.
    return _ds PTR_DEREF HasSpecificValueStorage(INDI_DATA_VS_TYPE_VOLUME);
  }

  /**
   * Returns the indicator value.
   *
   * @docs
   * - https://docs.mql4.com/indicators/ima
   * - https://www.mql5.com/en/docs/indicators/ima
   */
  static double iMA(string _symbol, ENUM_TIMEFRAMES _tf, unsigned int _ma_period, unsigned int _ma_shift,
                    ENUM_MA_METHOD _ma_method, ENUM_APPLIED_PRICE _applied_price, int _shift = 0,
                    IndicatorData *_obj = NULL) {
  #ifdef __MQL__
    #ifdef __MQL4__
    return ::iMA(_symbol, _tf, _ma_period, _ma_shift, _ma_method, _applied_price, _shift);
    #else  // __MQL5__
    INDICATOR_BUILTIN_CALL_AND_RETURN(::iMA(_symbol, _tf, _ma_period, _ma_shift, _ma_method, _applied_price), 0,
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
   * Calculates MA on another indicator.
   */
  static double iMAOnIndicator(IndicatorData *_target, IndicatorData *_source, string symbol, ENUM_TIMEFRAMES tf,
                               int ma_period, int ma_shift,
                               ENUM_MA_METHOD ma_method,  // (MT4/MT5): MODE_SMA, MODE_EMA, MODE_SMMA, MODE_LWMA
                               ENUM_APPLIED_PRICE _ap, int shift = 0) {
    // MetaTrader emits the first MA value at bar index period - 1, so we need
    // period bars (plus the requested shift) to be able to calculate it.
    INDI_REQUIRE_BARS_OR_RETURN_EMPTY(_source, int(ma_period + ma_shift + shift));
    ValueStorage<double> *_data =
        (ValueStorage<double> *)_source PTR_DEREF GetSpecificAppliedPriceValueStorage(_ap, _target);
    return iMAOnArray(PTR_TO_REF(_data), 0, ma_period, ma_shift, ma_method, shift, _target PTR_DEREF GetCache());
  }

  /**
   * Calculates MA on the array of values. Cache is optional.
   */
  static double iMAOnArray(ARRAY_REF(double, price), int total, int ma_period, int ma_shift, ENUM_MA_METHOD ma_method,
                           int shift, IndiBufferCache<double> *cache = NULL) {
  #ifdef __MQL4__
    return ::iMAOnArray(price, total, ma_period, ma_shift, ma_method, shift);
  #else
    // We're reusing the same native array for each consecutive calculation.
    NativeValueStorage<double> *_array_storage = Singleton<NativeValueStorage<double>>::Get();
    _array_storage PTR_DEREF SetData(price);

    return iMAOnArray(PTR_TO_REF((ValueStorage<double> *)_array_storage), total, ma_period, ma_shift, ma_method, shift,
                      cache);
  #endif
  }

  /**
   * Calculates MA on the array of values.
   */
  static double iMAOnArray(ValueStorage<double> &price, int total, int ma_period, int ma_shift,
                           ENUM_MA_METHOD ma_method, int shift, IndiBufferCache<double> *_cache = NULL,
                           bool recalculate = false) {
    // The cache keeps a running sum, so a single empty source value would turn every later value
    // into NaN. Such buffers are averaged window by window instead.
    if (_cache != NULL && HasInvalidPrices(price, price.Size(), ma_period)) {
      return CalculateSkippingInvalidAt(price, price.Size() - shift - ma_shift - 1, ma_method, ma_period);
    }

    if (_cache != NULL) {
      _cache PTR_DEREF SetPriceBuffer(price);

      if (!_cache PTR_DEREF HasBuffers()) {
        _cache PTR_DEREF AddBuffer<NativeValueStorage<double>>();
      }

      if (recalculate) {
        _cache PTR_DEREF ResetPrevCalculated();
      }

      _cache PTR_DEREF SetPrevCalculated(Indi_MA::Calculate(
          INDICATOR_CALCULATE_GET_PARAMS_SHORT, _cache PTR_DEREF GetBuffer<double>(0), ma_method, ma_period));

      // Returns value from the first calculation buffer.
      // Returns first value for as-series array or last value for non-as-series array.
      return _cache PTR_DEREF GetTailValue<double>(0, shift + ma_shift);
    }

    ARRAY(double, arr);
    ARRAY(double, buf);
    double _array, _result, pr;
    int pos, i, k, weight;
    double sum, lsum;
    if (total == 0) total = ArraySize(price);
    if (total > 0 && total < ma_period) return (0);
    if (shift > total - ma_period - ma_shift) return (0);
    bool _was_series = ArrayGetAsSeries(price);
    ArraySetAsSeries(price, true);
    switch (ma_method) {
      case MODE_SMA:
        total = ArrayCopy(arr, price, 0, shift + ma_shift, ma_period);
        if (ArrayResize(buf, total) < 0) return (0);
        sum = 0;
        pos = total - 1;
        for (i = 1; i < ma_period; i++, pos--) sum += arr[pos];
        while (pos >= 0) {
          sum += arr[pos];
          buf[pos] = sum / ma_period;
          sum -= arr[pos + ma_period - 1];
          pos--;
        }
        _result = buf[0];
        break;
      case MODE_EMA:
        if (ArrayResize(buf, total) < 0) return (0);
        pr = 2.0 / (ma_period + 1);
        pos = total - 2;
        while (pos >= 0) {
          if (pos == total - 2) buf[pos + 1] = price[pos + 1].Get();
          buf[pos] = price[pos] * pr + buf[pos + 1] * (1 - pr);
          pos--;
        }
        _result = buf[0];
        break;
      case MODE_SMMA:
        if (ArrayResize(buf, total) < 0) return (0);
        sum = 0;
        pos = total - ma_period;
        while (pos >= 0) {
          if (pos == total - ma_period) {
            for (i = 0, k = pos; i < ma_period; i++, k++) {
              sum += price[k].Get();
              buf[k] = 0;
            }
          } else
            sum = buf[pos + 1] * (ma_period - 1) + price[pos].Get();
          buf[pos] = sum / ma_period;
          pos--;
        }
        _result = buf[0];
        break;
      case MODE_LWMA:
        if (ArrayResize(buf, total) < 0) return (0);
        sum = 0.0;
        lsum = 0.0;
        weight = 0;
        pos = total - 1;
        for (i = 1; i <= ma_period; i++, pos--) {
          _array = price[pos].Get();
          sum += _array * i;
          lsum += _array;
          weight += i;
        }
        pos++;
        i = pos + ma_period;
        while (pos >= 0) {
          buf[pos] = sum / weight;
          if (pos == 0) break;
          pos--;
          i--;
          _array = price[pos].Get();
          sum = sum - lsum + _array * ma_period;
          lsum -= price[i].Get();
          lsum += _array;
        }
        _result = buf[0];
        break;
      default:
        _result = 0;
    }
    ArraySetAsSeries(price, _was_series);
    return _result;
  }

  /**
   * Calculates Simple Moving Average (SMA). The same as in "Example Moving Average" indicator.
   */
  static void CalculateSimpleMA(int rates_total, int prev_calculated, int begin, ValueStorage<double> &price,
                                ValueStorage<double> &_line_buff, int _ma_period) {
    int i, start;
    // First calculation or number of bars was changed.
    if (prev_calculated == 0) {
      start = _ma_period + begin;
      // Set empty value for first start bars.
      for (i = 0; i < start - 1; i++) _line_buff[i] = 0.0;
      // Calculate first visible value.
      double first_value = 0;
      for (i = begin; i < start; i++) first_value += price[i].Get();
      first_value /= _ma_period;
      _line_buff[start - 1] = first_value;
    } else
      start = prev_calculated - 1;
    // Main loop.
    for (i = start; i < rates_total && !IsStopped(); i++) {
      _line_buff[i] = _line_buff[i - 1] + (price[i] - price[i - _ma_period]) / _ma_period;
    }
  }

  /**
   * Calculates Exponential Moving Average (EMA). The same as in "Example Moving Average" indicator.
   */
  static void CalculateEMA(int rates_total, int prev_calculated, int begin, ValueStorage<double> &price,
                           ValueStorage<double> &_line_buff, int _ma_period) {
    int i, limit;
    double SmoothFactor = 2.0 / (1.0 + _ma_period);
    // First calculation or number of bars was changed.
    if (prev_calculated == 0) {
      limit = _ma_period + begin;
      _line_buff[begin] = price[begin];
      for (i = begin + 1; i < limit; i++) {
        _line_buff[i] = price[i] * SmoothFactor + _line_buff[i - 1] * (1.0 - SmoothFactor);
      }
    } else
      limit = prev_calculated - 1;
    // Main loop.
    for (i = limit; i < rates_total && !IsStopped(); i++) {
      _line_buff[i] = price[i] * SmoothFactor + _line_buff[i - 1] * (1.0 - SmoothFactor);
    }
  }

  /**
   * Calculates Linearly Weighted Moving Average (LWMA). The same as in "Example Moving Average" indicator.
   */
  static void CalculateLWMA(int rates_total, int prev_calculated, int begin, ValueStorage<double> &price,
                            ValueStorage<double> &_line_buff, int _ma_period) {
    int i, limit;
    static int weightsum;
    double sum;
    // First calculation or number of bars was changed.
    if (prev_calculated == 0) {
      weightsum = 0;
      limit = _ma_period + begin;
      // Set empty value for first limit bars.
      for (i = 0; i < limit; i++) _line_buff[i] = 0.0;
      // Calculate first visible value.
      double firstValue = 0;
      for (i = begin; i < limit; i++) {
        int k = i - begin + 1;
        weightsum += k;
        firstValue += k * price[i].Get();
      }
      firstValue /= (double)weightsum;
      _line_buff[limit - 1] = firstValue;
    } else
      limit = prev_calculated - 1;
    // Main loop.
    for (i = limit; i < rates_total && !IsStopped(); i++) {
      sum = 0;
      for (int j = 0; j < _ma_period; j++) sum += (_ma_period - j) * price[i - j].Get();
      _line_buff[i] = sum / weightsum;
    }
    //---
  }

  /**
   * Calculates Smoothed Moving Average (SMMA). The same as in "Example Moving Average" indicator.
   */
  static void CalculateSmoothedMA(int rates_total, int prev_calculated, int begin, ValueStorage<double> &price,
                                  ValueStorage<double> &_line_buff, int _ma_period) {
    int i, limit;
    // First calculation or number of bars was changed.
    if (prev_calculated == 0) {
      limit = _ma_period + begin;
      // Set empty value for first limit bars.
      for (i = 0; i < limit - 1; i++) _line_buff[i] = 0.0;
      // Calculate first visible value.
      double firstValue = 0;
      for (i = begin; i < limit; i++) firstValue += price[i].Get();
      firstValue /= _ma_period;
      _line_buff[limit - 1] = firstValue;
    } else
      limit = prev_calculated - 1;
    // Main loop.
    for (i = limit; i < rates_total && !IsStopped(); i++)
      _line_buff[i] = (_line_buff[i - 1] * (_ma_period - 1) + price[i].Get()) / _ma_period;
    //---
  }

  static double ExponentialMA(const int position, const int period, const double prev_value,
                              ValueStorage<double> &price) {
    double result = 0.0;
    // Check period.
    if (period > 0) {
      double pr = 2.0 / (period + 1.0);
      result = price[position] * pr + prev_value * (1 - pr);
    }

    return (result);
  }

  static int ExponentialMAOnBuffer(const int rates_total, const int prev_calculated, const int begin, const int period,
                                   ValueStorage<double> &price, ValueStorage<double> &buffer) {
    if (period <= 1 || period > (rates_total - begin)) return (0);

    bool as_series_array = ArrayGetAsSeries(price);
    bool as_series_buffer = ArrayGetAsSeries(buffer);

    ArraySetAsSeries(price, false);
    ArraySetAsSeries(buffer, false);

    int start_position, i;
    double smooth_factor = 2.0 / (1.0 + period);

    if (prev_calculated == 0) {
      // First calculation or number of bars was changed.
      // Set empty value for first bars.
      for (i = 0; i < begin; i++) buffer[i] = 0.0;
      // Calculate first visible value.
      start_position = period + begin;
      buffer[begin] = price[begin];

      for (i = begin + 1; i < start_position; i++)
        buffer[i] = price[i] * smooth_factor + buffer[i - 1] * (1.0 - smooth_factor);
    } else
      start_position = prev_calculated - 1;

    for (i = start_position; i < rates_total; i++)
      buffer[i] = price[i] * smooth_factor + buffer[i - 1] * (1.0 - smooth_factor);

    ArraySetAsSeries(price, as_series_array);
    ArraySetAsSeries(buffer, as_series_buffer);

    return (rates_total);
  }

  static int SimpleMAOnBuffer(const int rates_total, const int prev_calculated, const int begin, const int period,
                              ValueStorage<double> &price, ValueStorage<double> &buffer) {
    int i;
    // Check period.
    if (period <= 1 || period > (rates_total - begin)) return (0);
    // Save as_series flags.
    bool as_series_price = ArrayGetAsSeries(price);
    bool as_series_buffer = ArrayGetAsSeries(buffer);

    ArraySetAsSeries(price, false);
    ArraySetAsSeries(buffer, false);
    // Calculate start position.
    int start_position;

    if (prev_calculated == 0) {
      // First calculation or number of bars was changed.
      // Set empty value for first bars.
      start_position = period + begin;

      for (i = 0; i < start_position - 1; i++) buffer[i] = 0.0;
      // Calculate first visible value.
      double first_value = 0;

      for (i = begin; i < start_position; i++) first_value += price[i].Get();

      buffer[start_position - 1] = first_value / period;
    } else
      start_position = prev_calculated - 1;
    // Main loop.
    for (i = start_position; i < rates_total; i++) buffer[i] = buffer[i - 1] + (price[i] - price[i - period]) / period;
    // Restore as_series flags.
    ArraySetAsSeries(price, as_series_price);
    ArraySetAsSeries(buffer, as_series_buffer);
    return (rates_total);
  }

  static int LinearWeightedMAOnBuffer(const int rates_total, const int prev_calculated, const int begin,
                                      const int period, ValueStorage<double> &price, ValueStorage<double> &buffer) {
    // Check period.
    if (period <= 1 || period > (rates_total - begin)) return (0);
    // Save as_series flags.
    bool as_series_price = ArrayGetAsSeries(price);
    bool as_series_buffer = ArrayGetAsSeries(buffer);

    ArraySetAsSeries(price, false);
    ArraySetAsSeries(buffer, false);
    // Calculate start position.
    int i, start_position;

    if (prev_calculated <= period + begin + 2) {
      // First calculation or number of bars was changed.
      // Set empty value for first bars.
      start_position = period + begin;

      for (i = 0; i < start_position; i++) buffer[i] = 0.0;
    } else
      start_position = prev_calculated - 2;
    // Calculate first visible value.
    double sum = 0.0, lsum = 0.0;
    int l, weight = 0;

    for (i = start_position - period, l = 1; i < start_position; i++, l++) {
      sum += price[i] * l;
      lsum += price[i].Get();
      weight += l;
    }
    buffer[start_position - 1] = sum / weight;
    // Main loop.
    for (i = start_position; i < rates_total; i++) {
      sum = sum - lsum + price[i] * period;
      lsum = lsum - price[i - period].Get() + price[i].Get();
      buffer[i] = sum / weight;
    }
    // Restore as_series flags.
    ArraySetAsSeries(price, as_series_price);
    ArraySetAsSeries(buffer, as_series_buffer);
    return (rates_total);
  }

  static int LinearWeightedMAOnBuffer(const int rates_total, const int prev_calculated, const int begin,
                                      const int period, ValueStorage<double> &price, ValueStorage<double> &buffer,
                                      int &weight_sum) {
    int i, k;

    // Check period.
    if (period <= 1 || period > (rates_total - begin)) return (0);
    // Save as_series flags.
    bool as_series_price = ArrayGetAsSeries(price);
    bool as_series_buffer = ArrayGetAsSeries(buffer);

    ArraySetAsSeries(price, false);
    ArraySetAsSeries(buffer, false);
    // Calculate start position.
    int start_position;

    if (prev_calculated == 0) {
      // First calculation or number of bars was changed.
      // Set empty value for first bars.
      start_position = period + begin;

      for (i = 0; i < start_position; i++) buffer[i] = 0.0;
      // Calculate first visible value.
      double first_value = 0;
      int wsum = 0;

      for (i = begin, k = 1; i < start_position; i++, k++) {
        first_value += k * price[i].Get();
        wsum += k;
      }

      buffer[start_position - 1] = first_value / wsum;
      weight_sum = wsum;
    } else
      start_position = prev_calculated - 1;
    // Main loop.
    for (i = start_position; i < rates_total; i++) {
      double sum = 0;

      for (int j = 0; j < period; j++) sum += (period - j) * price[i - j].Get();

      buffer[i] = sum / weight_sum;
    }
    // Restore as_series flags.
    ArraySetAsSeries(price, as_series_price);
    ArraySetAsSeries(buffer, as_series_buffer);
    return (rates_total);
  }

  static int LinearWeightedMAOnBuffer(const int rates_total, const int prev_calculated, const int begin,
                                      const int period, ARRAY_REF(double, price), ARRAY_REF(double, buffer),
                                      int &weight_sum) {
    int i, k;

    // Check period.
    if (period <= 1 || period > (rates_total - begin)) return (0);
    // Save as_series flags.
    bool as_series_price = ArrayGetAsSeries(price);
    bool as_series_buffer = ArrayGetAsSeries(buffer);

    ArraySetAsSeries(price, false);
    ArraySetAsSeries(buffer, false);
    // Calculate start position.
    int start_position;

    if (prev_calculated == 0) {
      // First calculation or number of bars was changed.
      // Set empty value for first bars.
      start_position = period + begin;

      for (i = 0; i < start_position; i++) buffer[i] = 0.0;
      // Calculate first visible value.
      double first_value = 0;
      int wsum = 0;

      for (i = begin, k = 1; i < start_position; i++, k++) {
        first_value += k * price[i];
        wsum += k;
      }

      buffer[start_position - 1] = first_value / wsum;
      weight_sum = wsum;
    } else
      start_position = prev_calculated - 1;
    // Main loop.
    for (i = start_position; i < rates_total; i++) {
      double sum = 0;

      for (int j = 0; j < period; j++) sum += (period - j) * price[i - j];

      buffer[i] = sum / weight_sum;
    }
    // Restore as_series flags.
    ArraySetAsSeries(price, as_series_price);
    ArraySetAsSeries(buffer, as_series_buffer);
    return (rates_total);
  }

  static int SmoothedMAOnBuffer(const int rates_total, const int prev_calculated, const int begin, const int period,
                                ValueStorage<double> &price, ValueStorage<double> &buffer) {
    int i;
    // Check period.
    if (period <= 1 || period > (rates_total - begin)) return (0);
    // Save as_series flags.
    bool as_series_price = ArrayGetAsSeries(price);
    bool as_series_buffer = ArrayGetAsSeries(buffer);

    ArraySetAsSeries(price, false);
    ArraySetAsSeries(buffer, false);
    // Calculate start position.
    int start_position;

    if (prev_calculated == 0) {
      // First calculation or number of bars was changed.
      // Set empty value for first bars.
      start_position = period + begin;

      for (i = 0; i < start_position - 1; i++) buffer[i] = 0.0;
      // Calculate first visible value.
      double first_value = 0;

      for (i = begin; i < start_position; i++) first_value += price[i].Get();

      buffer[start_position - 1] = first_value / period;
    } else
      start_position = prev_calculated - 1;
    // Main loop.
    for (i = start_position; i < rates_total; i++) buffer[i] = (buffer[i - 1] * (period - 1) + price[i].Get()) / period;
    // Restore as_series flags.
    ArraySetAsSeries(price, as_series_price);
    ArraySetAsSeries(buffer, as_series_buffer);
    return (rates_total);
  }

  /**
   * Calculates Moving Average. The same as in "Example Moving Average" indicator.
   */
  static int Calculate(const int rates_total, const int prev_calculated, const int begin, ValueStorage<double> &price,
                       ValueStorage<double> &ExtLineBuffer, int _ma_method, int _ma_period) {
    // Check for bars count.
    if (rates_total < _ma_period - 1 + begin) {
      // Not enough bars for calculation.
      return (0);
    }
    if (prev_calculated == 0) {
      // First calculation or number of bars was changed.
      ArrayInitialize(ExtLineBuffer, (double)0);
    }

    // A data source may start with empty values (e.g. an indicator's warm-up bars), which would
    // poison the running sums below with DBL_MAX and turn every later value into NaN.
    if (HasInvalidPrices(price, rates_total, _ma_period)) {
      return CalculateSkippingInvalid(rates_total, begin, price, ExtLineBuffer, _ma_method, _ma_period);
    }

    // Calculation.
    switch (_ma_method) {
      case MODE_EMA:
        CalculateEMA(rates_total, prev_calculated, begin, price, ExtLineBuffer, _ma_period);
        break;
      case MODE_LWMA:
        CalculateLWMA(rates_total, prev_calculated, begin, price, ExtLineBuffer, _ma_period);
        break;
      case MODE_SMMA:
        CalculateSmoothedMA(rates_total, prev_calculated, begin, price, ExtLineBuffer, _ma_period);
        break;
      case MODE_SMA:
        CalculateSimpleMA(rates_total, prev_calculated, begin, price, ExtLineBuffer, _ma_period);
        break;
    }
    // Return value of prev_calculated for next call.
    return (rates_total);
  }

  /**
   * Whether the price buffer holds a value that cannot be averaged (empty or non-finite).
   */
  static bool HasInvalidPrices(ValueStorage<double> &price, int rates_total, int _ma_period) {
    int _size = MathMin(rates_total, price.Size());

    for (int i = 0; i < _size; i++) {
      double _value = price[i].Get();

      if (!MathIsValidNumber(_value) || _value == EMPTY_VALUE) {
        return true;
      }
    }

    return false;
  }

  /**
   * Calculates MA over a price buffer that contains empty values.
   *
   * Every value is averaged from its own window, so an empty value only makes the windows that
   * contain it empty instead of corrupting the whole series. Windows that are not fully valid are
   * emitted as EMPTY_VALUE, which makes the indicator skip those bars.
   */
  static int CalculateSkippingInvalid(int rates_total, int begin, ValueStorage<double> &price,
                                      ValueStorage<double> &_line_buff, int _ma_method, int _ma_period) {
    int _size = MathMin(rates_total, price.Size());

    for (int i = 0; i < _size; i++) {
      if (i < _ma_period - 1 + begin) {
        _line_buff[i] = EMPTY_VALUE;
        continue;
      }

      double _sum = 0;
      bool _valid = true;

      for (int j = 0; j < _ma_period; j++) {
        double _value = price[i - j].Get();

        if (!MathIsValidNumber(_value) || _value == EMPTY_VALUE) {
          _valid = false;
          break;
        }

        _sum += _value;
      }

      if (!_valid) {
        _line_buff[i] = EMPTY_VALUE;
        continue;
      }

      switch (_ma_method) {
        case MODE_EMA: {
          // Seeded from the SMA of the first valid window, then smoothed.
          double _prev = _line_buff[i - 1].Get();
          double _smooth = 2.0 / (1.0 + _ma_period);

          _line_buff[i] = MathIsValidNumber(_prev) && _prev != EMPTY_VALUE
                              ? price[i].Get() * _smooth + _prev * (1.0 - _smooth)
                              : _sum / _ma_period;
          break;
        }
        case MODE_LWMA: {
          double _weighted = 0;
          int _weightsum = 0;

          for (int j = 0; j < _ma_period; j++) {
            int _weight = _ma_period - j;
            _weighted += _weight * price[i - j].Get();
            _weightsum += _weight;
          }

          _line_buff[i] = _weighted / _weightsum;
          break;
        }
        case MODE_SMMA: {
          double _prev = _line_buff[i - 1].Get();

          _line_buff[i] = MathIsValidNumber(_prev) && _prev != EMPTY_VALUE
                              ? (_prev * (_ma_period - 1) + price[i].Get()) / _ma_period
                              : _sum / _ma_period;
          break;
        }
        default:
          _line_buff[i] = _sum / _ma_period;
      }
    }

    return rates_total;
  }

  /**
   * Returns the MA value at the given index of a price buffer that contains empty values.
   *
   * The value is averaged from its own window, so an empty value only makes the windows that
   * contain it empty instead of corrupting the whole series.
   */
  static double CalculateSkippingInvalidAt(ValueStorage<double> &price, int _index, int _ma_method,
                                           int _ma_period) {
    int _size = price.Size();

    if (_index < _ma_period - 1 || _index >= _size) {
      return EMPTY_VALUE;
    }

    double _sum = 0;

    for (int j = 0; j < _ma_period; j++) {
      double _value = price[_index - j].Get();

      if (!MathIsValidNumber(_value) || _value == EMPTY_VALUE) {
        return EMPTY_VALUE;
      }

      _sum += _value;
    }

    switch (_ma_method) {
      case MODE_EMA:
      case MODE_SMMA: {
        // Seeded from the SMA of the first valid window, then smoothed up to the requested index.
        double _smooth = _ma_method == MODE_EMA ? 2.0 / (1.0 + _ma_period) : 1.0 / _ma_period;
        double _prev = EMPTY_VALUE;

        for (int i = _ma_period - 1; i <= _index; i++) {
          double _window = 0;
          bool _valid = true;

          for (int j = 0; j < _ma_period; j++) {
            double _value = price[i - j].Get();

            if (!MathIsValidNumber(_value) || _value == EMPTY_VALUE) {
              _valid = false;
              break;
            }

            _window += _value;
          }

          if (!_valid) {
            _prev = EMPTY_VALUE;
            continue;
          }

          _prev = MathIsValidNumber(_prev) && _prev != EMPTY_VALUE
                      ? price[i].Get() * _smooth + _prev * (1.0 - _smooth)
                      : _window / _ma_period;
        }

        return _prev;
      }
      case MODE_LWMA: {
        double _weighted = 0;
        int _weightsum = 0;

        for (int j = 0; j < _ma_period; j++) {
          int _weight = _ma_period - j;
          _weighted += _weight * price[_index - j].Get();
          _weightsum += _weight;
        }

        return _weighted / _weightsum;
      }
      default:
        return _sum / _ma_period;
    }
  }

  static double SimpleMA(const int position, const int period, const ARRAY_REF(double, price)) {
    double result = 0.0;
    for (int i = 0; i < period; i++) {
      result += price[i];
    }
    result /= period;
    return result;
  }

  static double SimpleMA(const int position, const int period, ValueStorage<double> &price) {
    if (period <= 0 || position < period - 1) return 0.0;

    double result = 0.0;
    for (int i = 0; i < period; i++) result += price[position - i].Get();
    result /= period;
    return result;
  }

  /**
   * Returns the indicator's value.
   */
   IndicatorDataEntryValue GetEntryValue(int _mode = 0, int _abs_shift = 0) override {
     double _value = EMPTY_VALUE;
     switch (Get<ENUM_IDATA_SOURCE_TYPE>(STRUCT_ENUM(IndicatorDataParams, IDATA_PARAM_IDSTYPE))) {
       case IDATA_BUILTIN:
         _value = Indi_MA::iMA(GetSymbol(), GetTf(), GetPeriod(), GetMAShift(), GetMAMethod(), GetAppliedPrice(),
                               ToRelShift(_abs_shift), THIS_PTR);
         break;
       case IDATA_ONCALCULATE:
         _value = Indi_MA::iMAOnIndicator(THIS_PTR, GetDataSource(), GetSymbol(), GetTf(), GetPeriod(), GetMAShift(),
                                          GetMAMethod(), GetAppliedPrice(), ToRelShift(_abs_shift));
         break;
       case IDATA_ICUSTOM:
         _value = iCustom(istate.handle, GetSymbol(), GetTf(), iparams.custom_indi_name, /* [ */ GetPeriod(),
                          GetMAShift(), GetMAMethod() /* ] */, 0, ToRelShift(_abs_shift));
         break;
       case IDATA_INDICATOR:
         // Calculating MA value from specified indicator.
         _value = Indi_MA::iMAOnIndicator(THIS_PTR, GetDataSource(), GetSymbol(), GetTf(), GetPeriod(), GetMAShift(),
                                          GetMAMethod(), GetAppliedPrice(), ToRelShift(_abs_shift));
         break;
       case IDATA_CHART:
         break;
       default:
         SetUserError(ERR_INVALID_PARAMETER);
     }

     return _value;
   }

  /**
   * Returns reusable indicator with the same candle indicator as given indicator's one.
   */
  static Indi_MA *GetCached(IndicatorData *_indi, int _period, int _ma_shift, ENUM_MA_METHOD _ma_method,
                            ENUM_APPLIED_PRICE _ap) {
    Indi_MA *_ptr;
    string _key =
        Util::MakeKey(_indi PTR_DEREF GetCandle() PTR_DEREF GetId(), _period, _ma_shift, (int)_ma_method, (int)_ap);
    if (!Objects<Indi_MA>::TryGet(_key, _ptr)) {
      IndiMAParams _p(_period, _ma_shift, _ma_method, _ap);
      _ptr = Objects<Indi_MA>::Set(_key, new Indi_MA(_p));
      // Assigning the same candle indicator for MA as in _indi.
      _ptr PTR_DEREF SetDataSource(_indi PTR_DEREF GetCandle());
    }
    return _ptr;
  }

  /**
   * Returns value storage of given kind.
   */
  IValueStorage *GetSpecificValueStorage(ENUM_INDI_DATA_VS_TYPE _type) override {
    switch (_type) {
      case INDI_DATA_VS_TYPE_PRICE_ASK:
      case INDI_DATA_VS_TYPE_PRICE_BID:
        // We're returning the same buffer for ask and bid price, as target indicator probably won't bother.
        return GetValueStorage(0);
      default:
        // Trying in parent class.
        return Indicator<IndiMAParams>::GetSpecificValueStorage(_type);
    }
  }

  /**
   * Checks whether indicator support given value storage type.
   */
  bool HasSpecificValueStorage(ENUM_INDI_DATA_VS_TYPE _type) override {
    switch (_type) {
      case INDI_DATA_VS_TYPE_PRICE_ASK:
      case INDI_DATA_VS_TYPE_PRICE_BID:
        return true;
      default:
        // Trying in parent class.
        return Indicator<IndiMAParams>::HasSpecificValueStorage(_type);
    }
  }

  /* Getters */

  /**
   * Get period value.
   *
   * Averaging period for the calculation of the moving average.
   */
  unsigned int GetPeriod() { return iparams.period; }

  /**
   * Get MA shift value.
   *
   * Indicators line offset relate to the chart by timeframe.
   */
  unsigned int GetMAShift() { return iparams.ma_shift; }

  /**
   * Set MA method (smoothing type).
   */
  ENUM_MA_METHOD GetMAMethod() { return iparams.ma_method; }

  /**
   * Get applied price value.
   *
   * The desired price base for calculations.
   */
  ENUM_APPLIED_PRICE GetAppliedPrice() override { return iparams.applied_array; }

  /* Setters */

  /**
   * Set period value.
   *
   * Averaging period for the calculation of the moving average.
   */
  void SetPeriod(unsigned int _period) {
    istate.is_changed = true;
    iparams.period = _period;
  }

  /**
   * Set MA shift value.
   */
  void SetMAShift(int _ma_shift) {
    istate.is_changed = true;
    iparams.ma_shift = _ma_shift;
  }

  /**
   * Set MA method.
   *
   * Indicators line offset relate to the chart by timeframe.
   */
  void SetMAMethod(ENUM_MA_METHOD _ma_method) {
    istate.is_changed = true;
    iparams.ma_method = _ma_method;
  }

  /**
   * Set applied price value.
   *
   * The desired price base for calculations.
   * @docs
   * - https://docs.mql4.com/constants/indicatorconstants/prices#enum_applied_price_enum
   * - https://www.mql5.com/en/docs/constants/indicatorconstants/prices#enum_applied_price_enum
   */
  void SetAppliedPrice(ENUM_APPLIED_PRICE _applied_price) {
    istate.is_changed = true;
    iparams.applied_array = _applied_price;
  }
};

  #ifdef __MQL4__
// MQL4 version of the method doesn't have last parameter.
int LinearWeightedMAOnBuffer(const int rates_total, const int prev_calculated, const int begin, const int period,
                             double &price[], double &buffer[]) {
  int _weight_sum;
  return Indi_MA::LinearWeightedMAOnBuffer(rates_total, prev_calculated, begin, period, price, buffer, _weight_sum);
}
  #else   // !__MQL__4
// Defines global functions (for MQL4 backward compability).
double iMA(string _symbol, int _tf, int _ma_period, int _ma_shift, ENUM_MA_METHOD _ma_method, int _ap, int _shift) {
  ResetLastError();
  return Indi_MA::iMA(_symbol, (ENUM_TIMEFRAMES)_tf, _ma_period, _ma_shift, _ma_method, (ENUM_APPLIED_PRICE)_ap,
                      _shift);
}
double iMAOnArray(ARRAY_REF(double, _arr), int _total, int _period, int _ma_shift, ENUM_MA_METHOD _ma_method,
                  int _abs_shift, IndiBufferCache<double> *_cache = NULL) {
  ResetLastError();
  return Indi_MA::iMAOnArray(_arr, _total, _period, _ma_shift, _ma_method, _abs_shift, _cache);
}
  #endif  // __MQL4__

#ifdef __EMSCRIPTEN__
#include <emscripten/bind.h>

EMSCRIPTEN_BINDINGS(ENUM_MA_METHOD) {
  emscripten::enum_<ENUM_MA_METHOD>("ma_methods")
      .value("SMA", MODE_SMA)
      .value("EMA", MODE_EMA)
      .value("SMMA", MODE_SMMA)
      .value("LWMA", MODE_LWMA);
}

EMSCRIPTEN_BINDINGS(Indi_MA_Params) {
  emscripten::value_object<IndiMAParams>("indicators.MAParams")
      .field("period", &IndiMAParams::period)
      .field("ma_shift", &IndiMAParams::ma_shift)
      .field("ma_method", &IndiMAParams::ma_method)
      .field("applied_price", &IndiMAParams::applied_array)
      // Inherited fields:
      .field("shift", &IndiMAParams::shift);
}

EMSCRIPTEN_BINDINGS(Indi_MABase) {
  emscripten::class_<Indicator<IndiMAParams>, emscripten::base<IndicatorData>>("Indi_MABase");
}

EMSCRIPTEN_BINDINGS(Indi_MA) {
  emscripten::class_<Indi_MA, emscripten::base<Indicator<IndiMAParams>>>("indicators.MA")
      .smart_ptr<Ref<Indi_MA>>("Ref<Indi_MA>")
      .constructor(&make_ref<Indi_MA, IndiMAParams &>)
      .constructor(&make_ref<Indi_MA, IndiMAParams &, ENUM_IDATA_SOURCE_TYPE>)
      .constructor(&make_ref<Indi_MA, IndiMAParams &, ENUM_IDATA_SOURCE_TYPE, IndicatorData *>,
                   emscripten::allow_raw_pointer<emscripten::arg<2>>())
      .constructor(&make_ref<Indi_MA, IndiMAParams &, ENUM_IDATA_SOURCE_TYPE, IndicatorData *, int>,
                   emscripten::allow_raw_pointer<emscripten::arg<2>>());
}

#endif  // __EMSCRIPTEN__

#endif  // INDI_MA_MQH

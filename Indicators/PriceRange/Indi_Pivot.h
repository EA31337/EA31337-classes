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

// Includes.
#include "../../Platform/Chart/Bar.struct.h"
#include "../../Indicator/Indicator.struct.h"
#include "../../Serializer/Serializer.h"
#include "../Special/Indi_Math.mqh"

// Structs.
struct IndiPivotParams : IndicatorParams {
  ENUM_PP_TYPE method;  // Pivot point calculation method.
  // Struct constructor.
  IndiPivotParams(ENUM_PP_TYPE _method = PP_CLASSIC, int _shift = 0) : IndicatorParams(INDI_PIVOT) {
    method = _method;
    shift = _shift;
  };
  IndiPivotParams(IndiPivotParams& _params) { THIS_REF = _params; };
};

/**
 * Implements Pivot indicator.
 */
class Indi_Pivot : public Indicator<IndiPivotParams> {
 protected:
  /* Protected methods */

  /**
   * Initialize.
   */
  void Init() {}

 protected:
  /* Protected methods */

 public:
  /**
   * Class constructor.
   */
  Indi_Pivot(IndiPivotParams& _p, ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_INDICATOR, IndicatorData* _indi_src = NULL,
             int _indi_src_mode = 0)
      : Indicator(_p, IndicatorDataParams::GetInstance(9, TYPE_DOUBLE, _idstype, IDATA_RANGE_PRICE, _indi_src_mode),
                  _indi_src) {
    Init();
  };
  Indi_Pivot(int _shift = 0, ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_INDICATOR, IndicatorData* _indi_src = NULL,
             int _indi_src_mode = 0)
      : Indicator(IndiPivotParams(),
                  IndicatorDataParams::GetInstance(9, TYPE_DOUBLE, _idstype, IDATA_RANGE_PRICE, _indi_src_mode),
                  _indi_src) {
    Init();
  }
  /**
   * Returns possible data source types. It is a bit mask of ENUM_INDI_SUITABLE_DS_TYPE.
   */
  unsigned int GetSuitableDataSourceTypes() override { return INDI_SUITABLE_DS_TYPE_CUSTOM; }

 public:
  /**
   * Returns possible data source modes. It is a bit mask of ENUM_IDATA_SOURCE_TYPE.
   */
  unsigned int GetPossibleDataModes() override { return IDATA_INDICATOR; }

  /**
   * Checks whether given data source satisfies our requirements.
   */
  bool OnCheckIfSuitableDataSource(IndicatorData* _ds) override {
    // Pivot uses OHLC only.
    return _ds PTR_DEREF HasSpecificAppliedPriceValueStorage(PRICE_OPEN) &&
           _ds PTR_DEREF HasSpecificAppliedPriceValueStorage(PRICE_HIGH) &&
           _ds PTR_DEREF HasSpecificAppliedPriceValueStorage(PRICE_LOW) &&
           _ds PTR_DEREF HasSpecificAppliedPriceValueStorage(PRICE_CLOSE);
  }

  /**
   * Returns the indicator's struct entry for the given shift.
   *
   * @see: IndicatorDataEntry.
   *
   * @return
   *   Returns IndicatorDataEntry struct filled with indicator values.
   */
  virtual IndicatorDataEntry GetEntry(int _rel_shift = 0, bool _allow_regenerate = true) override {
    // The indicator's shift delays the output: the value reported for bar
    // `_rel_shift` is calculated from bar `_rel_shift + iparams.shift`. When
    // that bar does not exist yet (the oldest `shift` bars), there is no value
    // to report, so an empty entry is returned instead of reading past the
    // history (which would crash the candle provider).
    if (_rel_shift < 0 || _rel_shift + iparams.shift >= GetBars()) {
      IndicatorDataEntry _empty(Get<int>(STRUCT_ENUM(IndicatorDataParams, IDATA_PARAM_MAX_MODES)));
      _empty.timestamp = GetCandle() PTR_DEREF GetBarTime(_rel_shift);
      _empty.AddFlags(INDI_ENTRY_FLAG_INSUFFICIENT_DATA);
      return _empty;
    }

    int64 _bar_time = GetCandle() PTR_DEREF GetBarTime(_rel_shift);
    IndicatorDataEntry _entry = idata.GetByKey(_bar_time);
    if (_bar_time > 0 && !_entry.IsValid() && !_entry.CheckFlag(INDI_ENTRY_FLAG_INSUFFICIENT_DATA)) {
      ResetLastError();
      BarOHLC _ohlc = GetOHLC(_rel_shift + iparams.shift);
      _entry.timestamp = GetCandle() PTR_DEREF GetBarTime(_rel_shift);
      if (_ohlc.IsValid()) {
        _entry.Resize(Get<int>(STRUCT_ENUM(IndicatorDataParams, IDATA_PARAM_MAX_MODES)));
        _ohlc.GetPivots(GetMethod(), _entry.values[0].value.vdbl, _entry.values[1].value.vdbl,
                        _entry.values[2].value.vdbl, _entry.values[3].value.vdbl, _entry.values[4].value.vdbl,
                        _entry.values[5].value.vdbl, _entry.values[6].value.vdbl, _entry.values[7].value.vdbl,
                        _entry.values[8].value.vdbl);
        for (int i = 0; i <= 8; ++i) {
          _entry.values[i].SetDataType(TYPE_DOUBLE);
        }
      }
      GetEntryAlter(_entry, _rel_shift);
      _entry.SetFlag(INDI_ENTRY_FLAG_IS_VALID, IsValidEntry(_entry));
      if (_entry.IsValid()) {
        idata.Add(_entry, _bar_time);
        istate.is_changed = false;
        istate.is_ready = true;
      } else {
        _entry.AddFlags(INDI_ENTRY_FLAG_INSUFFICIENT_DATA);
      }
    }
    if (_LastError != ERR_NO_ERROR) {
      istate.is_ready = false;
      ResetLastError();
    }
    return _entry;
  }

  /**
   * Returns the indicator's value.
   */
  virtual IndicatorDataEntryValue GetEntryValue(int _mode = 0, int _abs_shift = 0) override {
    return GetEntry(ToRelShift(_abs_shift))[_mode];
  }

  /* Getters */

  /**
   * Returns OHLC struct.
   */
  BarOHLC GetOHLC(int _shift = 0) override {
    BarOHLC _ohlc;
    switch (Get<ENUM_IDATA_SOURCE_TYPE>(STRUCT_ENUM(IndicatorDataParams, IDATA_PARAM_IDSTYPE))) {
      case IDATA_BUILTIN:
        // In this mode, price is fetched from chart.
        _ohlc = GetCandle() PTR_DEREF GetOHLC(_shift);
        break;
      case IDATA_INDICATOR:
        // In this mode, price is fetched from given indicator. Such indicator
        // must have at least 4 buffers and define OHLC in the first 4 buffers.
        // Indi_Price is an example of such indicator.
        if (HasDataSource()) {
          _ohlc.open = GetDataSource() PTR_DEREF GetPrice(PRICE_OPEN, _shift);
          _ohlc.high = GetDataSource() PTR_DEREF GetPrice(PRICE_HIGH, _shift);
          _ohlc.low = GetDataSource() PTR_DEREF GetPrice(PRICE_LOW, _shift);
          _ohlc.close = GetDataSource() PTR_DEREF GetPrice(PRICE_CLOSE, _shift);
        }
        break;
      default:
        SetUserError(ERR_INVALID_PARAMETER);
        break;
    }
    return _ohlc;
  }

  /**
   * Get pivot point calculation method.
   */
  ENUM_PP_TYPE GetMethod() { return iparams.method; }

  /* Setters */

  /**
   * Set pivot point calculation method.
   */
  void SetMethod(ENUM_PP_TYPE _method) {
    istate.is_changed = true;
    iparams.method = _method;
  }

  /**
   * Whether we can and have to select mode when specifying data source.
   */
  virtual bool IsDataSourceModeSelectable() override { return false; }
};

#ifdef __EMSCRIPTEN__
#include <emscripten/bind.h>

EMSCRIPTEN_BINDINGS(ENUM_PP_TYPE) {
  emscripten::enum_<ENUM_PP_TYPE>("pivot_methods")
      .value("CAMARILLA", PP_CAMARILLA)
      .value("CLASSIC", PP_CLASSIC)
      .value("FIBONACCI", PP_FIBONACCI)
      .value("WOODIE", PP_WOODIE);
}

EMSCRIPTEN_BINDINGS(Indi_Pivot_Params) {
  emscripten::value_object<IndiPivotParams>("indicators.PivotParams")
      .field("method", &IndiPivotParams::method)
      .field("shift", &IndiPivotParams::shift);
}

EMSCRIPTEN_BINDINGS(Indi_PivotBase) {
  emscripten::class_<Indicator<IndiPivotParams>, emscripten::base<IndicatorData>>("Indi_PivotBase");
}

EMSCRIPTEN_BINDINGS(Indi_Pivot) {
  emscripten::class_<Indi_Pivot, emscripten::base<Indicator<IndiPivotParams>>>("indicators.Pivot")
      .smart_ptr<Ref<Indi_Pivot>>("Ref<Indi_Pivot>")
      .constructor(&make_ref<Indi_Pivot, IndiPivotParams &>)
      .constructor(&make_ref<Indi_Pivot, IndiPivotParams &, ENUM_IDATA_SOURCE_TYPE>)
      .constructor(&make_ref<Indi_Pivot, IndiPivotParams &, ENUM_IDATA_SOURCE_TYPE, IndicatorData *>,
                   emscripten::allow_raw_pointer<emscripten::arg<2>>())
      .constructor(&make_ref<Indi_Pivot, IndiPivotParams &, ENUM_IDATA_SOURCE_TYPE, IndicatorData *, int>,
                   emscripten::allow_raw_pointer<emscripten::arg<2>>());
}

#endif

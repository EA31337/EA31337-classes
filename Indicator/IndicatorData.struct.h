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
 * Includes IndicatorData's structs.
 */

#ifndef __MQL__
// Allows the preprocessor to include a header file when it is needed.
#pragma once
#endif

// Defines.
#define STRUCT_ENUM_IDATA_PARAM STRUCT_ENUM(IndicatorDataParams, ENUM_IDATA_PARAM)
#define STRUCT_ENUM_INDICATOR_DATA_STATE_PROP STRUCT_ENUM(IndicatorDataState, ENUM_INDICATOR_DATA_STATE_PROP)

// Includes.
#include "../Serializer/SerializerConversions.h"
#include "../Serializer/SerializerNode.enum.h"
#include "IndicatorData.enum.h"

// Type-less value for IndicatorDataEntryValue structure.
union IndicatorDataEntryTypelessValue {
  double vdbl;
  float vflt;
  int vint;
  int64 vlong;
};

// Type-aware value for IndicatorDataEntry class.
struct IndicatorDataEntryValue {
  unsigned char flags;
  IndicatorDataEntryTypelessValue value;

  // Constructors.
  template <typename T>
  IndicatorDataEntryValue(T _value, unsigned char _flags = 0) : flags(_flags) {
    Set(_value);
  }
  IndicatorDataEntryValue(unsigned char _flags = 0) : flags(_flags) {}

  // Returns type of the value.
  ENUM_DATATYPE GetDataType() { return (ENUM_DATATYPE)((flags & 0xF0) >> 4); }

  // Sets type of the value.
  void SetDataType(ENUM_DATATYPE _type) {
    // Clearing type.
    flags &= 0x0F;

    // Setting type.
    flags |= (unsigned char)_type << 4;
  }

  // Union operators.
  template <typename T>
  T operator*(const T _value) {
    return Get<T>() * _value;
  }
  template <typename T>
  T operator+(const T _value) {
    return Get<T>() + _value;
  }
  template <typename T>
  T operator-(const T _value) {
    return Get<T>() - _value;
  }
  template <typename T>
  T operator/(const T _value) {
    return Get<T>() / _value;
  }
  template <typename T>
  bool operator!=(const T _value) {
    return Get<T>() != _value;
  }
  template <typename T>
  bool operator<(const T _value) {
    return Get<T>() < _value;
  }
  template <typename T>
  bool operator<=(const T _value) {
    return Get<T>() <= _value;
  }
  template <typename T>
  bool operator==(const T _value) {
    return Get<T>() == _value;
  }
  template <typename T>
  bool operator>(const T _value) {
    return Get<T>() > _value;
  }
  template <typename T>
  bool operator>=(const T _value) {
    return Get<T>() >= _value;
  }
  template <typename T>
  void operator=(const T _value) {
    Set(_value);
  }
  // Checkers.
  template <typename T>
  bool IsGt(T _value) {
    return Get<T>() > _value;
  }
  template <typename T>
  bool IsLt(T _value) {
    return Get<T>() < _value;
  }
  // Getters.
  double GetDbl() { return GetDouble(); }
  float GetFloat() { return (float)GetDouble(); }
  int GetInt() { return (int)GetInt64(); }
  int64 GetLong() { return GetInt64(); }
  template <typename T>
  void Get(T &_out) {
    _out = Get<T>();
  }
  template <typename T>
  T Get() {
    T _v;
    Get(_v);
    return _v;
  }
  void Get(datetime &_out) { _out = (datetime)GetInt64(); }
  void Get(double &_out) { _out = GetDouble(); }
  void Get(float &_out) { _out = (float)GetDouble(); }
  void Get(int &_out) { _out = (int)GetInt64(); }
  void Get(unsigned int &_out) { _out = (unsigned int)GetInt64(); }
  void Get(int64 &_out) { _out = GetInt64(); }
  void Get(uint64 &_out) { _out = (uint64)GetInt64(); }
  /**
   * Returns the stored value as a double.
   *
   * The value is stored in a union, so reading `vdbl` directly would
   * reinterpret the bits of an integer (e.g. a candle's volume) as a double.
   * The stored data type decides which member holds the value.
   */
  double GetDouble() {
    switch (GetDataType()) {
      case TYPE_FLOAT:
        return (double)value.vflt;
      case TYPE_INT:
      case TYPE_UINT:
        return (double)value.vint;
      case TYPE_LONG:
      case TYPE_ULONG:
        return (double)value.vlong;
      default:
        return value.vdbl;
    }
  }
  /**
   * Returns the stored value as a 64-bit integer.
   *
   * The value is stored in a union, so reading `vlong` directly would pick up
   * uninitialized upper bytes when the value was stored as a 32-bit integer
   * (e.g. a candle's volume). The stored data type decides which member holds
   * the value.
   */
  int64 GetInt64() {
    switch (GetDataType()) {
      case TYPE_DOUBLE:
        return (int64)value.vdbl;
      case TYPE_FLOAT:
        return (int64)value.vflt;
      case TYPE_INT:
      case TYPE_UINT:
        return (int64)value.vint;
      default:
        return value.vlong;
    }
  }
  // Setters.
  template <typename T>
  void Set(T _value) {
    Set(_value);
  }
  void Set(double _value) {
    value.vdbl = _value;
    SetDataType(TYPE_DOUBLE);
  }
  void Set(float _value) {
    value.vflt = _value;
    SetDataType(TYPE_FLOAT);
  }
  void Set(int _value) {
    value.vint = _value;
    SetDataType(TYPE_INT);
  }
  void Set(unsigned int _value) {
    value.vint = (int)_value;
    SetDataType(TYPE_UINT);
  }
  void Set(int64 _value) {
    value.vlong = _value;
    SetDataType(TYPE_LONG);
  }
  void Set(uint64 _value) {
    value.vlong = (int64)_value;
    SetDataType(TYPE_ULONG);
  }
  // Serializers.
  // SERIALIZER_EMPTY_STUB
  SerializerNodeType Serialize(Serializer &_s);
  // To string
  template <typename T>
  string ToString() {
    return (string)Get<T>();
  }
};

/* Structure for indicator data entry. */
struct IndicatorDataEntry {
  int64 timestamp;       // Timestamp of the entry's bar.
  unsigned short flags;  // Indicator entry flags.
  ARRAY(IndicatorDataEntryValue, values);

  // Constructors.
  IndicatorDataEntry(int _size = 1) : timestamp(0), flags(INDI_ENTRY_FLAG_NONE) { Resize(_size); }
  IndicatorDataEntry(const IndicatorDataEntry &_entry) { THIS_REF = _entry; }
  int GetSize() { return ArraySize(values); }
  // Operator overloading methods.
  template <typename T>
  T operator*(const T _value) {
    return values[0].Get<T>() * _value;
  }
  template <typename T>
  T operator+(const T _value) {
    return values[0].Get<T>() + _value;
  }
  template <typename T>
  T operator-(const T _value) {
    return values[0].Get<T>() - _value;
  }
  template <typename T>
  T operator/(const T _value) {
    return values[0].Get<T>() / _value;
  }
  template <typename T, typename I>
  T operator[](I _index) {
    return values[(int)_index].Get<T>();
  }
#ifdef __MQL__
  template <>
#endif
  double operator[](int _index) {
    if (_index >= ArraySize(values)) {
      return 0;
    }
    double _value;
    values[_index].Get(_value);
    return _value;
  }
  // Checkers.
  template <typename T>
  bool HasValue(T _value) {
    bool _result = false;
    int _asize = ArraySize(values);
    T _value2;
    for (int i = 0; i < _asize; i++) {
      values[i].Get(_value2);
      if (_value == _value2) {
        _result = true;
        break;
      }
    }
    return _result;
  }
  template <typename T>
  bool IsGe(T _value) {
    return GetMin<T>() >= _value;
  }
  template <typename T>
  bool IsGt(T _value) {
    return GetMin<T>() > _value;
  }
  template <typename T>
  bool IsLe(T _value) {
    return GetMax<T>() <= _value;
  }
  template <typename T>
  bool IsLt(T _value) {
    return GetMax<T>() < _value;
  }
  template <typename T>
  bool IsWithinRange(T _min, T _max) {
    return GetMin<T>() >= _min && GetMax<T>() <= _max;
  }
  // Getters.
  template <typename T>
  void GetArray(ARRAY_REF(T, _out), int _size = 0) {
    if (_size > 0 && _size > ArraySize(_out)) {
      ArrayResize(_out, _size);
    }    
    int _asize = _size > 0 ? _size : ArraySize(_out);
    for (int i = 0; i < _asize; i++) {
      values[i].Get(_out[i]);
    }
  };
  template <typename T>
  T GetAvg(int _size = 0) {
    int _asize = _size > 0 ? _size : ArraySize(values);
    T _avg = GetSum<T>() / _asize;
    return _avg;
  };
  template <typename T>
  T GetMin(int _size = 0) {
    int _asize = _size > 0 ? _size : ArraySize(values);
    int _index = 0;
    for (int i = 1; i < _asize; i++) {
      _index = values[i].Get<T>() < values[_index].Get<T>() ? i : _index;
    }
    return values[_index].Get<T>();
  };
  template <typename T>
  T GetMax(int _size = 0) {
    int _asize = _size > 0 ? _size : ArraySize(values);
    int _index = 0;
    for (int i = 1; i < _asize; i++) {
      _index = values[i].Get<T>() > values[_index].Get<T>() ? i : _index;
    }
    return values[_index].Get<T>();
  };
  template <typename T>
  T GetSum(int _size = 0) {
    int _asize = _size > 0 ? _size : ArraySize(values);
    T _sum = 0;
    for (int i = 1; i < _asize; i++) {
      _sum = +values[i].Get<T>();
    }
    return _sum;
  };
  template <typename T>
  T GetValue(int _index = 0) {
    return values[_index].Get<T>();
  };
  template <typename T>
  void GetValues(T &_out1, T &_out2) {
    values[0].Get(_out1);
    values[1].Get(_out2);
  };
  template <typename T>
  void GetValues(T &_out1, T &_out2, T &_out3) {
    values[0].Get(_out1);
    values[1].Get(_out2);
    values[2].Get(_out3);
  };
  template <typename T>
  void GetValues(T &_out1, T &_out2, T &_out3, T &_out4) {
    values[0].Get(_out1);
    values[1].Get(_out2);
    values[2].Get(_out3);
    values[3].Get(_out4);
  };

  // Getters.
  int GetDayOfYear() { return DateTimeStatic::DayOfYear(timestamp); }
  int GetMonth() { return DateTimeStatic::Month(timestamp); }
  int GetYear() { return DateTimeStatic::Year(timestamp); }
  int64 GetTime() { return timestamp; };
  ENUM_DATATYPE GetDataType(int _mode) { return values[_mode].GetDataType(); }
  unsigned short GetDataTypeFlags(ENUM_DATATYPE _dt) {
    switch (_dt) {
      case TYPE_BOOL:
      case TYPE_CHAR:
        SetUserError(ERR_INVALID_PARAMETER);
        break;
      case TYPE_INT:
        return INDI_ENTRY_FLAG_NONE;
      case TYPE_LONG:
        return INDI_ENTRY_FLAG_IS_DOUBLED;
      case TYPE_UINT:
        return INDI_ENTRY_FLAG_IS_UNSIGNED;
      case TYPE_ULONG:
        return INDI_ENTRY_FLAG_IS_UNSIGNED | INDI_ENTRY_FLAG_IS_DOUBLED;
      case TYPE_DOUBLE:
        return INDI_ENTRY_FLAG_IS_REAL | INDI_ENTRY_FLAG_IS_DOUBLED;
      case TYPE_FLOAT:
        return INDI_ENTRY_FLAG_IS_REAL;
      case TYPE_STRING:
      case TYPE_UCHAR:
        SetUserError(ERR_INVALID_PARAMETER);
        break;
      default:
        SetUserError(ERR_INVALID_PARAMETER);
        break;
    }
    SetUserError(ERR_INVALID_PARAMETER);
    return INDI_ENTRY_FLAG_NONE;
  }
  // Setters.
  bool Resize(int _size = 0) { return _size > 0 ? ArrayResize(values, _size) > 0 : true; }
  // Value flag methods for bitwise operations.
  bool CheckFlag(INDICATOR_DATA_ENTRY_FLAGS _prop) { return CheckFlags(_prop); }
  bool CheckFlags(unsigned short _flags) { return (flags & _flags) != 0; }
  bool CheckFlagsAll(unsigned short _flags) { return (flags & _flags) == _flags; }
  void AddFlags(unsigned short _flags) { flags |= _flags; }
  void RemoveFlags(unsigned short _flags) { flags &= ~_flags; }
  void SetFlag(INDICATOR_DATA_ENTRY_FLAGS _flag, bool _value) {
    if (_value) {
      AddFlags(_flag);
    } else {
      RemoveFlags(_flag);
    }
  }
  void SetFlags(unsigned short _flags) { flags = _flags; }
  unsigned short GetFlags() { return flags; }
  // Converters.
  // State checkers.
  bool IsValid() { return CheckFlags(INDI_ENTRY_FLAG_IS_VALID); }
  // Serializers.
  void SerializeStub(int _n1 = 1, int _n2 = 1, int _n3 = 1, int _n4 = 1, int _n5 = 1) {
    ArrayResize(values, _n1);
    for (int i = 0; i < _n1; ++i) {
      values[i] = (int)1;
    }
  }
  SerializerNodeType Serialize(Serializer &_s);
  template <typename T>
  string ToCSV() {
    int _asize = ArraySize(values);
    string _result = "";
    for (int i = 0; i < _asize; i++) {
      _result +=
          StringFormat("%s%s", C_STR(SerializerConversions::ValueToString(values[i].Get<T>())), i < _asize ? "," : "");
    }
    return _result;
  }
  template <typename T>
  string ToString() {
    return ToCSV<T>();
  }
};

/* Structure for indicator data parameters. */
struct IndicatorDataParams {
 public:
 protected:
  /* Struct protected variables */
  int data_src_mode;                // Mode used as input from data source.
  int plot_window;                  // Ploting window.
  ENUM_DATATYPE dtype;              // Type of basic data to store values (DTYPE_DOUBLE, DTYPE_INT).
  unsigned int max_modes;           // Max supported indicator modes (values per entry).
  unsigned int max_buffers;         // Max buffers to store.
  ENUM_IDATA_SOURCE_TYPE idstype;   // Indicator's data source type (e.g. IDATA_BUILTIN, IDATA_ICUSTOM).
  ENUM_IDATA_VALUE_RANGE idvrange;  // Indicator's range value data type. E.g., binary, price, range.
  color indi_color;                 // Indicator color.
  // @todo: Move to protected.
  bool is_plot;  // Plot active.
  bool is_fed;   // Whether calc_start_bar is already calculated.
  int src_id;    // Id of the indicator to be used as data source.
  int src_mode;  // Mode of source indicator
 public:
  /* Struct enumerations */
  enum ENUM_IDATA_PARAM {
    IDATA_PARAM_IS_FED = 0,
    IDATA_PARAM_DATA_SRC_MODE,
    IDATA_PARAM_DTYPE,
    IDATA_PARAM_IDSTYPE,
    IDATA_PARAM_IDVRANGE,
    IDATA_PARAM_MAX_BUFFERS,
    IDATA_PARAM_MAX_MODES,
    IDATA_PARAM_SRC_ID,
    IDATA_PARAM_SRC_MODE,
  };

 public:
  /* Special methods */
  // Constructor.
  IndicatorDataParams(unsigned int _max_modes = 1, ENUM_DATATYPE _dtype = TYPE_DOUBLE,
                      ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_BUILTIN,
                      ENUM_IDATA_VALUE_RANGE _idvrange = IDATA_RANGE_UNKNOWN, int _data_src_mode = 0)
      : data_src_mode(_data_src_mode),
        plot_window(0),
        dtype(_dtype),
        max_modes(_max_modes),
        max_buffers(10),
        idstype(_idstype),
        idvrange(_idvrange),
        indi_color(clrNONE),
        is_plot(false),
        is_fed(false),
        src_id(-1),
        src_mode(-1){};
  // Copy constructor.
  IndicatorDataParams(const IndicatorDataParams &_idp) { THIS_REF = _idp; }
  // Deconstructor.
  ~IndicatorDataParams(){};
  /* Getters */
  template <typename T>
  T Get(STRUCT_ENUM_IDATA_PARAM _param) {
    switch (_param) {
      case IDATA_PARAM_IS_FED:
        return (T)is_fed;
      case IDATA_PARAM_DATA_SRC_MODE:
        return (T)data_src_mode;
      case IDATA_PARAM_DTYPE:
        return (T)dtype;
      case IDATA_PARAM_IDSTYPE:
        return (T)idstype;
      case IDATA_PARAM_IDVRANGE:
        return (T)idvrange;
      case IDATA_PARAM_MAX_BUFFERS:
        return (T)max_buffers;
      case IDATA_PARAM_MAX_MODES:
        return (T)max_modes;
      case IDATA_PARAM_SRC_ID:
        return (T)src_id;
      case IDATA_PARAM_SRC_MODE:
        return (T)src_mode;
    }
    SetUserError(ERR_INVALID_PARAMETER);
    return (T)WRONG_VALUE;
  }
  color GetIndicatorColor() const { return indi_color; }
  static IndicatorDataParams GetInstance(unsigned int _max_modes = 1, ENUM_DATATYPE _dtype = TYPE_DOUBLE,
                                         ENUM_IDATA_SOURCE_TYPE _idstype = IDATA_BUILTIN,
                                         ENUM_IDATA_VALUE_RANGE _idvrange = IDATA_RANGE_UNKNOWN,
                                         int _data_src_mode = 0) {
    IndicatorDataParams _instance(_max_modes, _dtype, _idstype, _idvrange, _data_src_mode);
    return _instance;
  }
  /* Setters */
  template <typename T>
  void Set(STRUCT_ENUM_IDATA_PARAM _param, T _value) {
    switch (_param) {
      case IDATA_PARAM_IS_FED:
        is_fed = (bool)_value;
        return;
      case IDATA_PARAM_DATA_SRC_MODE:
        data_src_mode = (int)_value;
        return;
      case IDATA_PARAM_DTYPE:
        dtype = (ENUM_DATATYPE)_value;
        return;
      case IDATA_PARAM_IDSTYPE:
        idstype = (ENUM_IDATA_SOURCE_TYPE)_value;
        return;
      case IDATA_PARAM_IDVRANGE:
        idvrange = (ENUM_IDATA_VALUE_RANGE)_value;
        return;
      case IDATA_PARAM_MAX_BUFFERS:
        max_buffers = (unsigned int)_value;
        return;
      case IDATA_PARAM_MAX_MODES:
        max_modes = (unsigned int)_value;
        return;
      case IDATA_PARAM_SRC_ID:
        src_id = (int)_value;
        return;
      case IDATA_PARAM_SRC_MODE:
        src_mode = (int)_value;
        return;
    }
    SetUserError(ERR_INVALID_PARAMETER);
  }
  void SetPlot(bool _plot = true, int _window = 0) {
    is_plot = _plot;
    plot_window = _window;
  }
  void SetPlot(color _clr, int _window = 0) {
    is_plot = true;
    indi_color = _clr;
    plot_window = _window;
  }
  bool IsPloting() { return is_plot; }

  void SetIndicatorColor(color _clr) { indi_color = _clr; }
};

/* Structure for indicator state. */
struct IndicatorDataState {
 public:            // @todo: Change it to protected.
  int handle;       // Indicator handle (MQL5 only).
  bool is_changed;  // Set when params has been recently changed.
  bool is_ready;    // Set when indicator is ready (has valid values).
 public:
  enum ENUM_INDICATOR_DATA_STATE_PROP {
    INDICATOR_DATA_STATE_PROP_HANDLE,
    INDICATOR_DATA_STATE_PROP_IS_CHANGED,
    INDICATOR_DATA_STATE_PROP_IS_READY,
  };
  // Constructor.
  IndicatorDataState() : handle(INVALID_HANDLE), is_changed(true), is_ready(false) {}
  // Getters.
  template <typename T>
  T Get(STRUCT_ENUM(IndicatorDataState, ENUM_INDICATOR_DATA_STATE_PROP) _prop) {
    switch (_prop) {
      case INDICATOR_DATA_STATE_PROP_HANDLE:
        return (T)handle;
      case INDICATOR_DATA_STATE_PROP_IS_CHANGED:
        return (T)is_changed;
      case INDICATOR_DATA_STATE_PROP_IS_READY:
        return (T)is_ready;
    };
    SetUserError(ERR_INVALID_PARAMETER);
    return (T)WRONG_VALUE;
  }
  // Setters.
  template <typename T>
  void Set(STRUCT_ENUM(IndicatorDataState, ENUM_INDICATOR_DATA_STATE_PROP) _prop, T _value) {
    switch (_prop) {
      case INDICATOR_DATA_STATE_PROP_HANDLE:
        handle = (T)_value;
        break;
      case INDICATOR_DATA_STATE_PROP_IS_CHANGED:
        is_changed = (T)_value;
        break;
      case INDICATOR_DATA_STATE_PROP_IS_READY:
        is_ready = (T)_value;
        break;
      default:
        SetUserError(ERR_INVALID_PARAMETER);
        break;
    };
  }
  // State checkers.
  bool IsChanged() { return is_changed; }
  bool IsReady() { return is_ready; }
};

#ifdef __EMSCRIPTEN__
#include <emscripten/bind.h>
#include <emscripten/val.h>

EMSCRIPTEN_BINDINGS(IndicatorDataEntry) {
  emscripten::class_<IndicatorDataEntry>("IndicatorDataEntry")
      .constructor<int>()
      .property("timestamp", &IndicatorDataEntry::timestamp)
      .property("flags", &IndicatorDataEntry::flags)
      .function("GetSize", &IndicatorDataEntry::GetSize)
      .function("GetValueAt", emscripten::optional_override([](IndicatorDataEntry& obj, int idx) {
        return obj.GetValue<double>(idx);
      }))
      .function("HasValue", emscripten::optional_override([](IndicatorDataEntry& obj, double val) {
        return obj.HasValue<double>(val);
      }))
      .function("IsGe", emscripten::optional_override([](IndicatorDataEntry& obj, double val) {
        return obj.IsGe<double>(val);
      }))
      .function("IsGt", emscripten::optional_override([](IndicatorDataEntry& obj, double val) {
        return obj.IsGt<double>(val);
      }))
      .function("IsLe", emscripten::optional_override([](IndicatorDataEntry& obj, double val) {
        return obj.IsLe<double>(val);
      }))
      .function("IsLt", emscripten::optional_override([](IndicatorDataEntry& obj, double val) {
        return obj.IsLt<double>(val);
      }))
      .function("IsWithinRange", emscripten::optional_override([](IndicatorDataEntry& obj, double min, double max) {
        return obj.IsWithinRange<double>(min, max);
      }))
      .function("GetAvg", emscripten::optional_override([](IndicatorDataEntry& obj, int size) {
        return obj.GetAvg<double>(size);
      }))
      .function("GetMin", emscripten::optional_override([](IndicatorDataEntry& obj, int size) {
        return obj.GetMin<double>(size);
      }))
      .function("GetMax", emscripten::optional_override([](IndicatorDataEntry& obj, int size) {
        return obj.GetMax<double>(size);
      }))
      .function("GetSum", emscripten::optional_override([](IndicatorDataEntry& obj, int size) {
        return obj.GetSum<double>(size);
      }))
      .function("GetValues2", emscripten::optional_override([](IndicatorDataEntry& obj) -> emscripten::val {
        double out1 = 0, out2 = 0;
        obj.GetValues<double>(out1, out2);
        emscripten::val result = emscripten::val::object();
        result.set("val1", emscripten::val(out1));
        result.set("val2", emscripten::val(out2));
        return result;
      }))
      .function("GetValues3", emscripten::optional_override([](IndicatorDataEntry& obj) -> emscripten::val {
        double out1 = 0, out2 = 0, out3 = 0;
        obj.GetValues<double>(out1, out2, out3);
        emscripten::val result = emscripten::val::object();
        result.set("val1", emscripten::val(out1));
        result.set("val2", emscripten::val(out2));
        result.set("val3", emscripten::val(out3));
        return result;
      }))
      .function("GetValues4", emscripten::optional_override([](IndicatorDataEntry& obj) -> emscripten::val {
        double out1 = 0, out2 = 0, out3 = 0, out4 = 0;
        obj.GetValues<double>(out1, out2, out3, out4);
        emscripten::val result = emscripten::val::object();
        result.set("val1", emscripten::val(out1));
        result.set("val2", emscripten::val(out2));
        result.set("val3", emscripten::val(out3));
        result.set("val4", emscripten::val(out4));
        return result;
      }))
      .function("GetDayOfYear", &IndicatorDataEntry::GetDayOfYear)
      .function("GetMonth", &IndicatorDataEntry::GetMonth)
      .function("GetYear", &IndicatorDataEntry::GetYear)
      .function("GetTime", &IndicatorDataEntry::GetTime)
      .function("GetDataType", &IndicatorDataEntry::GetDataType)
      .function("GetDataTypeFlags", &IndicatorDataEntry::GetDataTypeFlags)
      .function("Resize", emscripten::optional_override([](IndicatorDataEntry& obj, int size) {
        return obj.Resize(size);
      }))
      .function("CheckFlag", emscripten::optional_override([](IndicatorDataEntry& obj, unsigned short flag) {
        return obj.CheckFlag((INDICATOR_DATA_ENTRY_FLAGS)flag);
      }))
      .function("CheckFlags", &IndicatorDataEntry::CheckFlags)
      .function("CheckFlagsAll", &IndicatorDataEntry::CheckFlagsAll)
      .function("AddFlags", &IndicatorDataEntry::AddFlags)
      .function("RemoveFlags", &IndicatorDataEntry::RemoveFlags)
      .function("SetFlag", emscripten::optional_override([](IndicatorDataEntry& obj, unsigned short flag, bool val) {
        obj.SetFlag((INDICATOR_DATA_ENTRY_FLAGS)flag, val);
      }))
      .function("SetFlags", &IndicatorDataEntry::SetFlags)
      .function("GetFlags", &IndicatorDataEntry::GetFlags)
      .function("IsValid", &IndicatorDataEntry::IsValid)
      .function("ToCSV", emscripten::optional_override([](IndicatorDataEntry& obj) {
        return obj.ToCSV<double>();
      }))
      .function("ToString", emscripten::optional_override([](IndicatorDataEntry& obj) {
        return obj.ToString<double>();
      }));
}

// IndicatorDataEntryValue as class_<> (value_object<> does not support .function())
EMSCRIPTEN_BINDINGS(IndicatorDataEntryValue) {
  emscripten::class_<IndicatorDataEntryValue>("IndicatorDataEntryValue")
      .constructor<>()
      .property("flags", &IndicatorDataEntryValue::flags)
      .function("GetDataType", &IndicatorDataEntryValue::GetDataType)
      .function("SetDataType", &IndicatorDataEntryValue::SetDataType)
      .function("GetDbl", &IndicatorDataEntryValue::GetDbl)
      .function("GetFloat", &IndicatorDataEntryValue::GetFloat)
      .function("GetInt", &IndicatorDataEntryValue::GetInt)
      .function("GetLong", &IndicatorDataEntryValue::GetLong)
      .function("Get", emscripten::optional_override([](IndicatorDataEntryValue& obj) {
        return obj.Get<double>();
      }))
      .function("Set", emscripten::optional_override([](IndicatorDataEntryValue& obj, double val) {
        obj.Set<double>(val);
      }))
      .function("ToString", emscripten::optional_override([](IndicatorDataEntryValue& obj) {
        return std::to_string(obj.Get<double>());
      }));
}

// Array of IndicatorDataEntry
REGISTER_ARRAY_OF(ArrayIndicatorDataEntry, IndicatorDataEntry, "IndicatorDataEntryArray");

// Array of IndicatorDataEntryValue
REGISTER_ARRAY_OF(ArrayIndicatorDataEntryValue, IndicatorDataEntryValue, "IndicatorDataEntryValueArray");

#endif


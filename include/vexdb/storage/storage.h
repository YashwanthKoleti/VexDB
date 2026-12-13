#pragma once
#include <cassert>
#include <fstream>
#include <queue>
#include <string>
#include <type_traits>
#include <vector>
#include "../types.h"

//check why you need to use inline here and alos
// need to learn about compile time and run time things and
// also inline and about pragma oce
// and also about what data types can be seralized and what cant be

template <typename T> void write_data(std::ofstream &out, const T &value) {
  assert(std::is_trivially_copyable<T>::value);
  out.write(reinterpret_cast<const char *>(&value), sizeof(value));
}

template <typename T> void read_data(std::ifstream &in, T &value) {
  assert(std::is_trivially_copyable<T>::value);
  in.read(reinterpret_cast<char *>(&value), sizeof(value));
}

inline void write_data(std::ofstream &out, const std::string &str) {
  write_data(out, str.size());
  out.write(str.data(), str.size());
}

inline void write_data(std::ofstream &out, const VectorEntry &entry) {
  write_data(out, entry.id);
  write_data(out, entry.data.size());
  for (auto &it1 : entry.data) {
    write_data(out, it1);
  }

  write_data(out, entry.metadata.size());
  for (auto &it1 : entry.metadata) {
    write_data(out, it1.first);
    write_data(out, it1.second);
  }
}

// when you are saving a.size() in binary use size_t to read the data from the .bin file
inline void read_data(std::ifstream &in, std::string &str) {
  size_t size_string = 0;
  read_data(in, size_string);

  str.resize(size_string);
  if (size_string > 0) {
    in.read(&str[0], size_string);
  }
}

inline void read_data(std::ifstream &in, VectorEntry &entry) {
  read_data(in, entry.id);

  size_t vec_size = 0;
  read_data(in, vec_size);
  entry.data.resize(vec_size);
  for (auto &it1 : entry.data) {
    read_data(in, it1);
  }

  size_t meta_size = 0;
  read_data(in, meta_size);
  entry.metadata.resize(meta_size);
  for (size_t i = 0; i < meta_size; i++) {
    read_data(in, entry.metadata[i].first);
    read_data(in, entry.metadata[i].second);
  }
}
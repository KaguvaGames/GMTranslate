// The .gmtr file: one direction of translation in one packed file, made by tools/get_model.py
#pragma once
#include <string>

#include "tl_model.h"

namespace tl {

struct PackFacts {
  std::string from, to, name, license, source;
};
// Checks sizes and checksums. False: `error` says what is wrong
bool read_pack(const uint8_t* data, size_t size, ModelFiles& files, PackFacts& facts, std::string& error);
bool inflate(const uint8_t* from, size_t from_size, uint8_t* to, size_t to_size);  // raw deflate (RFC 1951)
uint32_t crc32(const uint8_t* data, size_t size);

}  // namespace tl

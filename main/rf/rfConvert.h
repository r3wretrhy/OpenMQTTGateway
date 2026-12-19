#ifndef RF_CONVERT_H
#define RF_CONVERT_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

// RCSwitch stores the received code in an unsigned long long. Protocol 11
// (Nice FloR-S) is 52 bits and protocol 12 (Keeloq) is 64 bits. A length above
// 64 is clamped because the value itself is only 64 bits wide.

inline const char* dec2binWzerofill(uint64_t dec, unsigned int bitLength) {
  static char bin[65];
  if (bitLength > 64) {
    bitLength = 64;
  }
  for (unsigned int j = 0; j < bitLength; j++) {
    unsigned int shift = bitLength - 1 - j;
    bin[j] = ((dec >> shift) & 1ULL) ? '1' : '0';
  }
  bin[bitLength] = '\0';
  return bin;
}

// Tri-state pairs, same mapping as the RCSwitch advanced receive example:
// "00" -> '0', "11" -> '1', "01" -> 'F'. Anything else is not a tri-state code.
// The result is capped at 32 symbols (64 binary bits). The returned pointer is
// invalidated by the next call.
inline const char* bin2tristate(const char* bin) {
  static char returnValue[33];
  if (!bin) {
    return "-";
  }
  int pos = 0;
  int pos2 = 0;
  while (bin[pos] != '\0' && bin[pos + 1] != '\0') {
    if (pos2 >= (int)sizeof(returnValue) - 1) {
      returnValue[pos2] = '\0';
      return returnValue;
    }
    if (bin[pos] == '0' && bin[pos + 1] == '0') {
      returnValue[pos2] = '0';
    } else if (bin[pos] == '1' && bin[pos + 1] == '1') {
      returnValue[pos2] = '1';
    } else if (bin[pos] == '0' && bin[pos + 1] == '1') {
      returnValue[pos2] = 'F';
    } else {
      return "-";
    }
    pos = pos + 2;
    pos2++;
  }
  returnValue[pos2] = '\0';
  return returnValue;
}

// Decimal text of a received code for MQTT and Home Assistant discovery.
// 20 digits plus a NUL. Returns false when out is too small.
inline bool rfCodeDecimal(uint64_t code, char* out, size_t outLen) {
  if (out == nullptr || outLen < 21) {
    return false;
  }
  int n = snprintf(out, outLen, "%llu", static_cast<unsigned long long>(code));
  return n > 0 && static_cast<size_t>(n) < outLen;
}

#endif // RF_CONVERT_H

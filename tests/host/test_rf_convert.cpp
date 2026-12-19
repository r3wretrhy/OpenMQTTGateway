#include <cstring>
#include <iostream>
#include <string>

#include "rf/rfConvert.h"

static int failures = 0;

static void expectEq(const char* name, const std::string& got, const std::string& want) {
  if (got != want) {
    std::cerr << "FAIL " << name << "\n  got  [" << got << "]\n  want [" << want << "]\n";
    failures++;
  }
}

static void expectTrue(const char* name, bool ok) {
  if (!ok) {
    std::cerr << "FAIL " << name << "\n";
    failures++;
  }
}

int main() {
  expectEq("zero padded", dec2binWzerofill(0, 8), "00000000");
  expectEq("low bit", dec2binWzerofill(1, 8), "00000001");
  expectEq("nibble", dec2binWzerofill(5, 4), "0101");
  expectEq("24-bit", dec2binWzerofill(0x123456, 24), "000100100011010001010110");
  expectEq("32 ones", dec2binWzerofill(0xFFFFFFFFULL, 32), std::string(32, '1'));
  expectEq("empty", dec2binWzerofill(0xFF, 0), "");

  // bitLength > 32 used to overwrite the only low bit and print all zeros.
  expectEq("40-bit low bit", dec2binWzerofill(1, 40), std::string(39, '0') + "1");

  // Nice FloR-S is 52 bits. The top bit has to survive.
  uint64_t nice = (1ULL << 51) | 1ULL;
  std::string niceBin = dec2binWzerofill(nice, 52);
  expectEq("52-bit length", std::to_string(niceBin.size()), "52");
  expectEq("52-bit ends", std::string(1, niceBin.front()) + niceBin.back(), "11");
  expectEq("52-bit middle", niceBin.substr(1, 50), std::string(50, '0'));

  // Keeloq is 64 bits. The old buffer was 64 bytes, so the NUL wrote one past it,
  // and the value was truncated to unsigned long before conversion.
  uint64_t keeloq = (1ULL << 63) | 1ULL;
  std::string keeloqBin = dec2binWzerofill(keeloq, 64);
  expectEq("64-bit length", std::to_string(keeloqBin.size()), "64");
  expectEq("64-bit ends", std::string(1, keeloqBin.front()) + keeloqBin.back(), "11");
  expectEq("64-bit middle", keeloqBin.substr(1, 62), std::string(62, '0'));

  // A length past 64 must not walk off the buffer. Keep the low 64 bits.
  expectEq("clamped length", dec2binWzerofill(1, 100), std::string(63, '0') + "1");

  expectEq("tristate", bin2tristate("001101"), "01F");
  expectEq("tristate of 24-bit", bin2tristate(dec2binWzerofill(1, 24)), "00000000000F");
  expectEq("not tristate", bin2tristate("00011011"), "-");
  expectEq("null bin", bin2tristate(nullptr), "-");

  // 40 pairs would overflow the old 50-byte tri-state buffer once binary is 64+ bits.
  std::string longPairs(80, '0');
  std::string capped = bin2tristate(longPairs.c_str());
  expectEq("tristate cap", capped, std::string(32, '0'));

  char dec[21];
  expectTrue("decimal ok", rfCodeDecimal(keeloq, dec, sizeof(dec)));
  expectEq("keeloq decimal", dec, "9223372036854775809");
  expectTrue("u64 max", rfCodeDecimal(~0ULL, dec, sizeof(dec)));
  expectEq("u64 max text", dec, "18446744073709551615");
  expectTrue("zero decimal", rfCodeDecimal(0, dec, sizeof(dec)));
  expectEq("zero text", dec, "0");

  // The old discovery buffer was 11 bytes with %lu, so a 52-bit code did not fit.
  char tiny[11];
  expectTrue("reject short buf", !rfCodeDecimal(nice, tiny, sizeof(tiny)));
  expectTrue("52-bit decimal", rfCodeDecimal(nice, dec, sizeof(dec)));
  expectEq("52-bit text", dec, "2251799813685249");
  expectTrue("not the low 32 bits", std::string(dec) != std::to_string(static_cast<uint32_t>(nice)));

  if (failures) {
    std::cerr << failures << " failure(s)\n";
    return 1;
  }
  std::cout << "ok\n";
  return 0;
}

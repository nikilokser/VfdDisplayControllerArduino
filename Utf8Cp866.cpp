#include "Utf8Cp866.h"

String utf8ToCp866(const String& in) {
  String out;
  const int len = in.length();

  for (int i = 0; i < len;) {
    const uint8_t c = static_cast<uint8_t>(in[i]);

    if (c < 0x80) {
      out += static_cast<char>(c);
      ++i;
      continue;
    }

    if ((c == 0xD0 || c == 0xD1) && i + 1 < len) {
      const uint8_t c2 = static_cast<uint8_t>(in[i + 1]);
      const uint16_t u = (c << 8) | c2;
      uint8_t cp866 = 0;

      if (u == 0xD090) cp866 = 0x80;
      if (u == 0xD091) cp866 = 0x81;
      if (u == 0xD092) cp866 = 0x82;
      if (u == 0xD093) cp866 = 0x83;
      if (u == 0xD094) cp866 = 0x84;
      if (u == 0xD095) cp866 = 0x85;
      if (u == 0xD096) cp866 = 0x86;
      if (u == 0xD097) cp866 = 0x87;
      if (u == 0xD098) cp866 = 0x88;
      if (u == 0xD099) cp866 = 0x89;
      if (u == 0xD09A) cp866 = 0x8A;
      if (u == 0xD09B) cp866 = 0x8B;
      if (u == 0xD09C) cp866 = 0x8C;
      if (u == 0xD09D) cp866 = 0x8D;
      if (u == 0xD09E) cp866 = 0x8E;
      if (u == 0xD09F) cp866 = 0x8F;
      if (u == 0xD0A0) cp866 = 0x90;
      if (u == 0xD0A1) cp866 = 0x91;
      if (u == 0xD0A2) cp866 = 0x92;
      if (u == 0xD0A3) cp866 = 0x93;
      if (u == 0xD0A4) cp866 = 0x94;
      if (u == 0xD0A5) cp866 = 0x95;
      if (u == 0xD0A6) cp866 = 0x96;
      if (u == 0xD0A7) cp866 = 0x97;
      if (u == 0xD0A8) cp866 = 0x98;
      if (u == 0xD0A9) cp866 = 0x99;
      if (u == 0xD0AA) cp866 = 0x9A;
      if (u == 0xD0AB) cp866 = 0x9B;
      if (u == 0xD0AC) cp866 = 0x9C;
      if (u == 0xD0AD) cp866 = 0x9D;
      if (u == 0xD0AE) cp866 = 0x9E;
      if (u == 0xD0AF) cp866 = 0x9F;

      if (u == 0xD0B0) cp866 = 0xA0;
      if (u == 0xD0B1) cp866 = 0xA1;
      if (u == 0xD0B2) cp866 = 0xA2;
      if (u == 0xD0B3) cp866 = 0xA3;
      if (u == 0xD0B4) cp866 = 0xA4;
      if (u == 0xD0B5) cp866 = 0xA5;
      if (u == 0xD0B6) cp866 = 0xA6;
      if (u == 0xD0B7) cp866 = 0xA7;
      if (u == 0xD0B8) cp866 = 0xA8;
      if (u == 0xD0B9) cp866 = 0xA9;
      if (u == 0xD0BA) cp866 = 0xAA;
      if (u == 0xD0BB) cp866 = 0xAB;
      if (u == 0xD0BC) cp866 = 0xAC;
      if (u == 0xD0BD) cp866 = 0xAD;
      if (u == 0xD0BE) cp866 = 0xAE;
      if (u == 0xD0BF) cp866 = 0xAF;

      if (u == 0xD180) cp866 = 0xE0;
      if (u == 0xD181) cp866 = 0xE1;
      if (u == 0xD182) cp866 = 0xE2;
      if (u == 0xD183) cp866 = 0xE3;
      if (u == 0xD184) cp866 = 0xE4;
      if (u == 0xD185) cp866 = 0xE5;
      if (u == 0xD186) cp866 = 0xE6;
      if (u == 0xD187) cp866 = 0xE7;
      if (u == 0xD188) cp866 = 0xE8;
      if (u == 0xD189) cp866 = 0xE9;
      if (u == 0xD18A) cp866 = 0xEA;
      if (u == 0xD18B) cp866 = 0xEB;
      if (u == 0xD18C) cp866 = 0xEC;
      if (u == 0xD18D) cp866 = 0xED;
      if (u == 0xD18E) cp866 = 0xEE;
      if (u == 0xD18F) cp866 = 0xEF;

      if (u == 0xD081) cp866 = 0xF0;
      if (u == 0xD191) cp866 = 0xF1;

      if (cp866 != 0) {
        out += static_cast<char>(cp866);
      }

      i += 2;
      continue;
    }

    ++i;
  }

  return out;
}

// Singlish Converter - Sinhala (UTF-8) to Singlish (readable Latin letters) for Arduino.
//
//   #include <Singlish.h>
//   Serial.println(Singlish::convert("ශ්‍රී ලංකා"));        // "Sri Lanka"
//
//   SinglishPrint out(display);       // any Print: Serial, LCD, OLED, TFT...
//   out.print("ආයුබෝවන්");              // shows "ayubovan"
//
// Text can come from anywhere (a string, Serial, an SD file, HTTP, BLE):
// the converter works byte by byte and keeps its place across chunks.
//
// Version 1.1.0
// Copyright (c) 2026 Oshan Dissanayaka. MIT License (see LICENSE).
#pragma once
#include <Arduino.h>

#define SINGLISH_VERSION "1.1.0"

// Sri Lankan place names (කොළඹ -> "Colombo") take about 7 KB of flash, so they
// are left out on AVR boards with less than 64 KB, such as the Uno and Nano. To
// choose yourself, change this or build with -DSINGLISH_PLACE_NAMES=1 (or 0).
#ifndef SINGLISH_PLACE_NAMES
#if defined(__AVR__) && defined(FLASHEND) && FLASHEND < 0xFFFF
#define SINGLISH_PLACE_NAMES 0
#else
#define SINGLISH_PLACE_NAMES 1
#endif
#endif

// How long vowels and similar sounds are written.
enum class SinglishStyle : uint8_t {
  Casual,     // everyday Singlish: "ආයුබෝවන්" -> "ayubovan"  (aa -> a, ee -> e ...)
  Phonetic,   // keeps vowel length: "ආයුබෝවන්" -> "aayuboovan"
};

struct SinglishOptions {
  SinglishStyle style = SinglishStyle::Casual;
  bool wForVa = false;            // ව as "w" ("wasana") instead of "v" ("vasana")
  bool capitalizeWords = false;   // "Shri Lanka"
  // What other scripts and emoji become: a single space (default), any
  // character such as '?', or 0 to drop them.
  char unknown = ' ';
  // Curly quotes, dashes, "…", no-break spaces -> their ASCII twins.
  bool asciiPunctuation = true;
  // Sri Lankan place names in their usual English spelling: කොළඹ -> "Colombo",
  // කොළඹට -> "Colombo-ta". The list is in SinglishPlaces.h.
  // No effect where SINGLISH_PLACE_NAMES is 0 (Uno, Nano...).
  bool placeNames = true;
};

// The converter itself: feed UTF-8 bytes, Singlish comes out of `out`.
// It is a Print, so print()/println()/write() all work.
class SinglishPrint : public Print {
 public:
  explicit SinglishPrint(Print& out);   // uses Singlish::defaultOptions() as they are now
  SinglishPrint(Print& out, const SinglishOptions& options);

  size_t write(uint8_t b) override;
  size_t write(const uint8_t* buffer, size_t size) override;
  using Print::write;

  // Emits anything still held back (the last word). Single write(byte) calls
  // hold it, because the next byte may be a vowel sign or continue the word;
  // call flush() when such a byte stream ends.
  void flush() override;
  // print()/println()/write(buffer) finish their text by default. Turn this
  // off when one word may be split across several write(buffer) calls
  // (e.g. network chunks), then flush() at the end.
  void setAutoFlush(bool on) { _autoFlush = on; }
  // Forgets any half-received character and starts afresh.
  void reset();

  void setOptions(const SinglishOptions& options) { _opt = options; }
  const SinglishOptions& options() const { return _opt; }
  void setOutput(Print& out) { _out = &out; }

 private:
  Print* _out;
  SinglishOptions _opt;
  // UTF-8 decoding
  uint32_t _cp = 0;
  uint8_t _need = 0;
  // Held back until the next character decides: the inherent 'a' of the last
  // consonant, and a pending vowel that may combine (ෙ + ා = ො, අ + ා = ආ).
  bool _pendingA = false;
  uint8_t _pendingSign = 0;
  bool _lastSpace = true;    // collapses runs of unknown characters
  bool _absorbSpace = false; // the space already stands for a removed character
  bool _inUnknown = false;   // inside a run of unknown characters
  bool _wordStart = true;    // for capitalizeWords
  bool _autoFlush = true;
#if SINGLISH_PLACE_NAMES
  bool _longWord = false;    // this word is too long for a place name
  uint8_t _wordLen = 0;
  uint8_t _word[28];         // letters of the current word, while it may be a place name
#endif

  void codepoint(uint32_t cp);
  void sinhala(uint8_t index);
  void releasePending();
  void finish();
#if SINGLISH_PLACE_NAMES
  void releaseWord();
  void hold(uint8_t index);
  bool place(uint8_t n);
  bool phonetic(uint8_t n, char* out, size_t size) const;
#endif
  void emit(const char* s);
  void emitP(const char* progmemString);
  void emitChar(char c);
};

namespace Singlish {
// Default options for convert(), and for SinglishPrint objects created
// afterwards without options (a global one is created before setup() runs).
void setDefaultOptions(const SinglishOptions& options);
const SinglishOptions& defaultOptions();

// Whole strings. Leading/trailing spaces are trimmed.
String convert(const char* utf8);
String convert(const String& utf8);
String convert(const char* utf8, const SinglishOptions& options);
String convert(const String& utf8, const SinglishOptions& options);

// No heap: writes into `out` (always 0-terminated, cut to fit). Returns the
// length written.
size_t convert(const char* utf8, char* out, size_t outSize);
size_t convert(const char* utf8, char* out, size_t outSize, const SinglishOptions& options);

// Everything a Stream delivers until it has nothing more (Serial, an SD
// File, a WiFiClient...), written to `out`. Returns bytes read.
size_t convert(Stream& in, Print& out);
size_t convert(Stream& in, Print& out, const SinglishOptions& options);

// True if the text has any Sinhala letter in it.
bool containsSinhala(const char* utf8);
inline bool containsSinhala(const String& utf8) { return containsSinhala(utf8.c_str()); }
}  // namespace Singlish

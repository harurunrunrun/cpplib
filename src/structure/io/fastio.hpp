#ifndef CPPLIB_SRC_STRUCTURE_IO_FASTIO_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_IO_FASTIO_HPP_INCLUDED

#include <array>
#include <bit>
#include <cstdint>
#include <cstring>
#include <limits>
#include <stdio.h>

#define read_size 1000000
#define write_size 1000000

struct fastio {
private:
  char read_data[read_size];
  int read_pos = 0;
  int read_len = 0;

  char write_data[write_size];
  int write_pos = 0;

  bool input_ready() {
    if (read_pos == read_len) {
      read_len = fread(read_data, 1, read_size, stdin);
      read_pos = 0;
    }
    return read_pos != read_len;
  }

  int getch() {
    return input_ready() ? read_data[read_pos++] : EOF;
  }

  void ungetch() {
    if (read_pos > 0) read_pos--;
  }

  void readspeoln() {
    int c;
    while (true) {
      c = getch();
      if (c == EOF) return;
      if (c != ' ' && c != '\n' && c != '\r' && c != '\t') {
        ungetch();
        return;
      }
    }
  }

  void flush() {
    if (write_pos != 0) {
      fwrite(write_data, 1, write_pos, stdout);
      write_pos = 0;
    }
  }

  static bool read_eight_digits(const char* input, std::uint32_t& value) {
    constexpr auto digit = std::uint64_t{0x3030303030303030};
    constexpr auto upper = std::uint64_t{0xf0f0f0f0f0f0f0f0};
    std::uint64_t bytes;
    std::memcpy(&bytes, input, sizeof(bytes));
    if ((bytes & upper) != digit || ((bytes + 0x0606060606060606ULL) & upper) != digit) {
      return false;
    }
    bytes ^= digit;
    // Combine neighboring digits into pairs, groups of four, and the result.
    const auto pairs = (bytes * 10 + (bytes >> 8)) & 0x00ff00ff00ff00ffULL;
    const auto groups = (pairs * 100 + (pairs >> 16)) & 0x0000ffff0000ffffULL;
    value = static_cast<std::uint32_t>(groups * 10000 + (groups >> 32));
    return true;
  }

  template<class Unsigned>
  Unsigned read_magnitude(bool& negative) {
    negative = false;
    do {
      if (!input_ready()) return 0;
      const char* next = read_data + read_pos;
      const char* end = read_data + read_len;
      while (next != end && (*next == ' ' || *next == '\n' || *next == '\r' || *next == '\t')) {
        ++next;
      }
      read_pos = static_cast<int>(next - read_data);
    } while (read_pos == read_len);
    if (read_data[read_pos] == '-') {
      negative = true;
      ++read_pos;
    }
    if (read_len - read_pos >= 2 && static_cast<unsigned int>(read_data[read_pos + 1] - '0') > 9) {
      const auto digit = static_cast<unsigned int>(read_data[read_pos] - '0');
      if (digit <= 9) {
        ++read_pos;
        return digit;
      }
    }
    Unsigned value = 0;
    while (input_ready()) {
      const char* next = read_data + read_pos;
      const char* end = read_data + read_len;
      if constexpr (std::endian::native == std::endian::little && sizeof(Unsigned) >= 8) {
        std::uint32_t digits;
        while (end - next >= 8 && static_cast<unsigned int>(next[1] - '0') <= 9
            && read_eight_digits(next, digits)) {
          value = value * 100000000 + digits;
          next += 8;
        }
      }
      while (next != end && '0' <= *next && *next <= '9') {
        value = value * 10 + static_cast<unsigned int>(*next - '0');
        ++next;
      }
      read_pos = static_cast<int>(next - read_data);
      if (next != end) break;
    }
    return value;
  }

  static constexpr auto digit_pairs = [] {
    std::array<char, 200> result{};
    for (int i = 0; i < 100; ++i) {
      result[2 * i] = static_cast<char>('0' + i / 10);
      result[2 * i + 1] = static_cast<char>('0' + i % 10);
    }
    return result;
  }();

  template<class Unsigned>
  void write_magnitude(Unsigned value) {
    if (value < 10) {
      write(static_cast<char>('0' + value));
      return;
    }
    char digits[40];
    char* const end = digits + sizeof(digits);
    char* current = end;
    while (value >= 100) {
      const auto pair = 2 * static_cast<unsigned>(value % 100);
      current -= 2;
      std::memcpy(current, digit_pairs.data() + pair, 2);
      value /= 100;
    }
    if (value < 10) {
      *--current = static_cast<char>('0' + value);
    } else {
      current -= 2;
      std::memcpy(current, digit_pairs.data() + 2 * static_cast<unsigned>(value), 2);
    }
    const int count = static_cast<int>(end - current);
    if (count > write_size - write_pos) flush();
    std::memcpy(write_data + write_pos, current, count);
    write_pos += count;
  }

public:
  fastio() {}

  ~fastio() {
    flush();
  }

  void readint(int &x) {
    bool negative;
    const auto value = read_magnitude<unsigned int>(negative);

    if (negative && value == static_cast<unsigned int>(
        std::numeric_limits<int>::max()) + 1U) {
      x = std::numeric_limits<int>::min();
    } else {
      x = negative ? -static_cast<int>(value) : static_cast<int>(value);
    }
  }

  void readll(long long &x) {
    bool negative;
    const auto value = read_magnitude<unsigned long long>(negative);

    if (negative && value == static_cast<unsigned long long>(
        std::numeric_limits<long long>::max()) + 1ULL) {
      x = std::numeric_limits<long long>::min();
    } else {
      x = negative ? -static_cast<long long>(value) : static_cast<long long>(value);
    }
  }

  void readi128(__int128 &x) {
    bool negative;
    const auto value = read_magnitude<__uint128_t>(negative);
    const __uint128_t sign_bit = __uint128_t(1) << 127;
    if (negative && value == sign_bit) {
      x = -static_cast<__int128>(sign_bit - 1) - 1;
    } else {
      x = negative ? -static_cast<__int128>(value)
                   : static_cast<__int128>(value);
    }
  }

  // [a, z]
  void readstr(char *s) {
    readspeoln();

    int c = getch();
    
    while (c != EOF && c != ' ' && c != '\n' && c != '\r' && c != '\t') {
      *s++ = (char)c;
      c = getch();
    }

    if (c != EOF) ungetch();

    *s = '\0';
  }

  void write(char c) {
    if (write_pos == write_size) flush();
    write_data[write_pos++] = c;
  }

  void write(const char *s) {
    while (*s) write(*s++);
  }

  void writeint(int x) {
    auto value = static_cast<unsigned int>(x);
    if (x < 0) {
      write('-');
      value = 0U - value;
    }
    write_magnitude(value);
  }

  void writell(long long x) {
    auto value = static_cast<unsigned long long>(x);
    if (x < 0) {
      write('-');
      value = 0ULL - value;
    }
    write_magnitude(value);
  }

  void writei128(__int128 x) {
    __uint128_t value = static_cast<__uint128_t>(x);
    if (x < 0) {
      write('-');
      value = __uint128_t(0) - value;
    }
    // Only divide in 128 bits when a 64-bit value cannot hold the magnitude.
    constexpr unsigned long long base = 10000000000000000ULL;
    char tail[32];
    char* const end = tail + sizeof(tail);
    char* current = end;
    while (value > std::numeric_limits<unsigned long long>::max()) {
      auto block = static_cast<unsigned long long>(value % base);
      value /= base;
      for (int i = 0; i < 8; ++i) {
        current -= 2;
        std::memcpy(current, digit_pairs.data() + 2 * (block % 100), 2);
        block /= 100;
      }
    }
    write_magnitude(static_cast<unsigned long long>(value));
    if (current != end) {
      const int count = static_cast<int>(end - current);
      if (count > write_size - write_pos) flush();
      std::memcpy(write_data + write_pos, current, count);
      write_pos += count;
    }
  }
};

#endif  // CPPLIB_SRC_STRUCTURE_IO_FASTIO_HPP_INCLUDED

#pragma once

namespace licher {

// Allocated when the patch starts. Resetting the valid length discards a
// tail in constant time without zeroing a second of SDRAM in the callback.
class Line {
  float* data;
  const int length;
  int cursor = 0, filled = 0;
public:
  explicit Line(int size) : data(new float[size]), length(size) {}
  Line(const Line&) = delete;
  Line& operator=(const Line&) = delete;
  ~Line() { delete[] data; }
  void clear() { filled = 0; }
  float read(int age) const {
    if (age < 1 || age > filled) return 0;
    int i = cursor - age;
    return data[i < 0 ? i + length : i];
  }
  float tap(float age) const {
    const int whole = int(age);
    const float a = read(whole);
    return a + (age - whole) * (read(whole + 1) - a);
  }
  float oldest() const { return read(length); }
  void push(float sample) {
    data[cursor] = sample;
    if (++cursor == length) cursor = 0;
    if (filled < length) ++filled;
  }
  float diffuse(float input) {
    const float delayed = oldest();
    const float out = delayed - 0.6f * input;
    push(input + 0.6f * out);
    return out;
  }
};

struct Stereo { float l, r; };
} // namespace licher

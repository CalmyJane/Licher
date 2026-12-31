// Each line is a separate groove. Short hooks, eight-step loops, call and reply.
// A dot is a rest, 1..9 are accents, X is full scale. Spaces mark four pulses.
#pragma once
#include <algorithm>
#include <cstdint>

namespace motion {

struct Phrase {
  const char *hook, *loop, *call, *reply;
};

inline constexpr Phrase phrases[10][8] = {
  { // 0 Foundation: quarter pulses, offbeats, then displaced kicks
    {"X...", "X... 8...", "X... 8... 9... 8...", "X..2 8... 9... 8.4."},
    {"X.3.", "X.3. 8.5.", "X.3. 8.5. X.3. 8.6.", "X.3. 8..4 X.6. 8.56"},
    {"..X.", "..9. ..7.", "..X. ..7. ..9. ..8.", "..X. .37. ..9. ..75"},
    {"X..6", "X..6 ..8.", "X..6 ..8. X..6 .5.7", "X..6 ..8. .3.8 ..95"},
    {"8.6.", "X.6. .7.3", "X.6. .7.3 8.6. .9..", "X.6. .7.3 8..5 .987"},
    {"X4..", "X4.. 8..5", "X4.. 8..5 .6.. 8..3", "X4.. 8..5 .6.2 8.75"},
    {".8.5", ".8.5 ..X.", ".8.5 ..X. .7.3 9...", ".8.5 ..X. .7.3 9.24"},
    {"X36.", "X36. 8.3.", "X36. 8.3. 9.45 8..7", "X36. 8.3. 9.45 8.79"}
  },
  { // 1 Dub: skanks, disappearing downbeats, falling echo answers
    {"..X3", "..X3 ..62", "..X3 ..62 ..83 ...4", "..X3 ..62 ...4 .3.."},
    {".8..", ".8.. .5.3", ".8.. .5.3 .X.. .6.3", ".8.. .5.3 .X.. ..42"},
    {"..7.", "X... ..7.", "X... ..7. .... ..9.", "X..3 ..7. .... .48."},
    {"...9", "...9 .4..", "...9 .4.. ...7 .3.2", "...9 .4.. ..8. .42."},
    {"9..4", "9..4 ..2.", "9..4 ..2. 7..3 ..2.", "9..4 ..2. 7..4 .32."},
    {".2X.", ".2X. .16.", ".2X. .16. ..8. .15.", ".2X. .16. ..8. .354"},
    {"8.42", "8.42 ...6", "8.42 ...6 ..3. 9.42", "8.42 ...6 ..3. 9..3"},
    {".6.9", ".6.9 ..4.", ".6.9 ..4. .5.X .3..", ".6.9 ..4. .5.X ..42"}
  },
  { // 2 Broken beat: backbeats, pickups and ghost notes
    {"X..4", "X..4 9...", "X..4 9... .7.. 9.3.", "X..4 9..2 .7.3 9..6"},
    {"X.7.", "X.7. 9..3", "X.7. 9..3 ..8. 9...", "X.7. 9..3 .4X. 9.32"},
    {".39.", ".39. X..2", ".39. X..2 7.3. X.4.", ".39. X..2 7..4 X..5"},
    {"X5.2", "X5.2 9.6.", "X5.2 9.6. ..7. X.2.", "X5.2 9.6. ..75 X..4"},
    {"..X4", "..X4 8..3", "..X4 8..3 6... X..4", "..X4 8..3 6.32 X.7."},
    {"8.34", "8.34 X.3.", "8.34 X.3. .7.4 X...", "8.34 X.3. .7.4 X.36"},
    {".7.3", ".7.3 X.62", ".7.3 X.62 8..4 .9..", ".7.3 X.62 8..4 .965"},
    {"X246", "X246 9..4", "X246 9..4 .65. X..2", "X246 9..4 .65. X468"}
  },
  { // 3 Crossings: groups of three against four, 3+3+2 and five-pulse cells
    {"X..7", "X..7 ..8.", "X..7 ..8. X..7 ..8.", "X..7 ..8. X.6. .7.."},
    {"X.6.", "X.6. .8..", "X.6. .8.. X.6. .9..", "X.6. .8.. X.6. .9.4"},
    {".9..", ".9.. 7..6", ".9.. 7..6 ..8. .7..", ".9.. 7..6 ..8. .7.5"},
    {"8.47", "8.47 ..6.", "8.47 ..6. .9.. 7..5", "8.47 ..6. .9.. 7.64"},
    {"X..3", "X..3 .8..", "X..3 .8.. 3.9. .4.7", "X..3 .8.. 3.9. .46."},
    {"..85", "..85 .7..", "..85 .7.. 6.X. .8..", "..85 .7.. 6.X. .8.5"},
    {"X.53", "X.53 .8.6", "X.53 .8.6 .7.4 9..3", "X.53 .8.6 .7.4 9.6."},
    {".7.9", ".7.9 ..64", ".7.9 ..64 .X.8 ..5.", ".7.9 ..64 .X.8 .354"}
  },
  { // 4 Acid: accented sixteenths, holes and repeated pushes
    {"X353", "X353 7343", "X353 7343 93X3 7345", "X353 7343 93X3 73.8"},
    {"X.58", "X.58 3.73", "X.58 3.73 9.58 3.74", "X.58 3.73 9.58 .378"},
    {"6X.3", "6X.3 87.3", "6X.3 87.3 69.3 .X53", "6X.3 87.3 69.3 .X.9"},
    {"X63.", "X63. 638.", "X63. 638. 63X. 637.", "X63. 638. 63X. 6389"},
    {"3.9X", "3.9X 4.65", "3.9X 4.65 3.78 4.X.", "3.9X 4.65 3.78 4.X7"},
    {"8.6X", "8.6X .436", "8.6X .436 8.7X .3.6", "8.6X .436 8.7X .36X"},
    {".X65", ".X65 .843", ".X65 .843 .965 .X.3", ".X65 .843 .965 .X89"},
    {"369X", "369X 2358", "369X 2358 36X8 2357", "369X 2358 36X8 .68X"}
  },
  { // 5 Half time: low pulses with a single big reply
    {"X...", "X... ..3.", "X... ..3. 9... ....", "X... ..3. 9... ...5"},
    {"X.2.", "X.2. ...4", "X.2. ...4 9... .3..", "X.2. ...4 9... ..45"},
    {"..8.", "..8. ....", "..8. .... X... ..5.", "..8. ...3 X... ..53"},
    {"9..3", "9..3 ...6", "9..3 ...6 X... ...2", "9..3 ...6 X... .3.2"},
    {".8.2", ".8.2 .4..", ".8.2 .4.. X... .6..", ".8.2 .4.. X... .64."},
    {"X6..", "X6.. ....", "X6.. .... 9.4. ...6", "X6.. ...3 9.4. .6.."},
    {"X..8", "X..8 .4..", "X..8 .4.. .9.. ...3", "X..8 .4.. .9.. ..73"},
    {"..3X", "..3X ..5.", "..3X ..5. 9..3 ....", "..3X ..5. 9..3 .4.6"}
  },
  { // 6 Shakers: moving emphasis over a quiet bed
    {"8363", "8363 7353", "8363 7353 9353 7363", "8363 7353 9353 7384"},
    {"3X43", "3X43 3853", "3X43 3853 3953 3743", "3X43 3853 3953 3748"},
    {"2395", "2395 1373", "2395 1373 2395 1374", "2395 1373 2395 .379"},
    {"7439", "7439 4364", "7439 4364 3973 4736", "7439 4364 3973 473X"},
    {"5.8.", "5.8. 4.9.", "5.8. 4.9. 5.7. 438.", "5.8. 4.9. 5.7. 4385"},
    {"3568", "3568 2357", "3568 2357 3459 2356", "3568 2357 3459 237X"},
    {"9624", "9624 6284", "9624 6284 6274 6294", "9624 6284 6274 628X"},
    {"28.6", "28.6 37.5", "28.6 37.5 29.6 38.5", "28.6 37.5 29.6 3875"}
  },
  { // 7 Skip: two-step bass, clipped interlocking replies
    {"X..5", "X..5 9.3.", "X..5 9.3. ..8. 9..4", "X..5 9.3. .68. 9..4"},
    {"X.5.", "X.5. 9..7", "X.5. 9..7 .3.. 9.6.", "X.5. 9..7 .3.5 9.63"},
    {".8.6", ".8.6 X...", ".8.6 X... .9.4 8..3", ".8.6 X..4 .9.4 8.53"},
    {"..96", "..96 8..5", "..96 8..5 ..74 X...", "..96 8..5 ..74 X.35"},
    {"X3.7", "X3.7 .6.2", "X3.7 .6.2 ..8. 9..6", "X3.7 .6.2 .48. 9..7"},
    {"8..X", "8..X .3.6", "8..X .3.6 8..7 .5..", "8..X .3.6 8..7 .536"},
    {".4X.", ".4X. 8.63", ".4X. 8.63 .47. 9..5", ".4X. 8.63 .47. 9.65"},
    {"X.46", "X.46 8..3", "X.46 8..3 .X.7 .86.", "X.46 8..3 .X.7 .869"}
  },
  { // 8 Tides: swells and answers in opposite directions
    {"2469", "2469 8642", "2469 8642 2357 7531", "2469 8642 3579 X851"},
    {"X742", "X742 .357", "X742 .357 9642 .246", "X742 .357 9642 .48X"},
    {"..59", "..59 X6..", "..59 X6.. ..48 95..", "..59 X6.. .359 X72."},
    {"8.42", "8.42 2.46", "8.42 2.46 9.53 3.57", "8.42 2.46 9.53 3.79"},
    {"3696", "3696 3.2.", "3696 3.2. 2585 2.1.", "3696 3.2. 2585 3579"},
    {"6.9.", "6.9. 7.3.", "6.9. 7.3. 5.8. 6.2.", "6.9. 7.3. 5.8. 6432"},
    {".357", ".357 .68X", ".357 .68X .864 .531", ".357 .68X .864 .58X"},
    {"96.2", "96.2 36.8", "96.2 36.8 X7.3 47.9", "96.2 36.8 X7.3 4789"}
  },
  { // 9 Turnaround: stop-time, flams and rolling fills
    {"X.36", "X... .236", "X... .236 9... 2357", "X... .236 9..4 68X."},
    {"..79", "8... ..79", "8... ..79 .... .48X", "8... ..79 ..56 78X."},
    {"X74.", "X74. 853.", "X74. 853. 942. 753.", "X74. 853. 942. 789X"},
    {".49X", ".49X ...6", ".49X ...6 .389 ...5", ".49X ...6 .389 .67X"},
    {"63.X", "63.X ..48", "63.X ..48 53.9 ..37", "63.X ..48 53.9 .48X"},
    {"9.7X", "9.7X .5.3", "9.7X .5.3 8.69 .4.2", "9.7X .5.3 8.69 467X"},
    {"X..X", "X..X .67.", "X..X .67. X..9 .78.", "X..X .67. X..9 67X."},
    {"468X", "468X 6.3.", "468X 6.3. 3579 5.2.", "468X 6.3. 3579 68X."}
  }
};

inline constexpr const char* endings[] = {
  "9..5 8.67", "..9. .432", ".74. X365", "X..8 ..75", "936X .78X",
  "X... ..53", "6384 579X", "..87 9.46", "9753 2469", "8.56 789X"
};

constexpr bool valid(const char* text, int length) {
  for (int i = 0; i < length; ++i) {
    if (i && i % 4 == 0 && *text++ != ' ') return false;
    char c = *text++;
    if (c != '.' && c != 'X' && (c < '1' || c > '9')) return false;
  }
  return !*text;
}
constexpr bool validateBook() {
  for (auto line : endings) if (!valid(line, 8)) return false;
  for (unsigned bank = 0; bank < 10; ++bank)
    for (unsigned b = 0; b < 8; ++b) {
      const auto& p = phrases[bank][b];
      if (!valid(p.hook, 4) || !valid(p.loop, 8) ||
          !valid(p.call, 16) || !valid(p.reply, 16)) return false;
    }
  return true;
}
static_assert(validateBook());

inline float level(const char* score, unsigned i) {
  const char c = score[i + i / 4];
  return c == '.' ? 0.f : c == 'X' ? 1.f : (c - '0') * 0.1f;
}
inline float mix(float a, float b, float t) { return a + t * (b - a); }
inline float clip(float x) { return std::clamp(x, 0.f, 1.f); }

inline float accent(unsigned preset, unsigned pattern, unsigned length, unsigned i) {
  const auto& p = phrases[preset][pattern];
  if (length == 4) return level(p.hook, i);
  if (length == 8) return level(p.loop, i);
  const unsigned pos = i % 16;
  if (i < 16) return level(p.call, pos);
  if (i < 32) return level(p.reply, pos);
  // Third bar echoes the call one pulse late. The fourth brings the
  // reply back and crosses into the bank's own two-beat turnaround.
  if (i < 48) return 0.83f * level(p.call, pos) + 0.17f * level(p.call, (pos + 15) % 16);
  if (i < 56) return level(p.reply, pos);
  return mix(level(p.reply, pos), level(endings[preset], pos - 8), 0.72f);
}

inline float variation(unsigned preset, unsigned pattern, unsigned length, unsigned i, float a) {
  const float v = accent(preset, pattern, length, i);
  // Three zones: strip ghost accents, anticipate hits, then double with flams.
  const float x = 3.f * clip(a);
  if (x <= 1.f) return mix(v * v * v, v, x);
  const float next = accent(preset, pattern, length, (i + 1) % length);
  const float early = 0.25f * v + 0.75f * next;
  if (x <= 2.f) return mix(v, early, x - 1.f);
  const float prev = accent(preset, pattern, length, (i + length - 1) % length);
  return mix(early, std::max(v, prev * (i % 2 ? 0.66f : 0.38f)), x - 2.f);
}

inline float groove(unsigned preset, unsigned length, unsigned i, float a, float b) {
  const float x = 7.f * clip(b);
  const unsigned left = std::min(6u, unsigned(x));
  const float t = x - left;
  // Ease in and out of each anchor so a small pot wobble is inaudible.
  return mix(variation(preset, left, length, i, a),
             variation(preset, left + 1, length, i, a), t * t * (3.f - 2.f * t));
}

} // namespace motion

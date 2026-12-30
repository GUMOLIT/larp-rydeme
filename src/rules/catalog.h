// The people who ride, and what they write about it.
#pragma once
#include "dialog.h"

namespace rydeme {

struct Person {
    const char* name;
    bool woman;
    Voice voice;
    int rating;  // hundredths of a star
};

inline constexpr Person kPeople[] = {
    {"Maria G.", true, Voice::Friendly, 496},   {"Dwayne P.", false, Voice::Plain, 488},     {"Tiffany R.", true, Voice::Friendly, 479},
    {"Carlos M.", false, Voice::Brief, 482},    {"Brenda K.", true, Voice::Casual, 451},     {"Chad W.", false, Voice::Friendly, 433},
    {"Yolanda S.", true, Voice::Casual, 475},   {"Earl T.", false, Voice::Brief, 491},       {"Destiny J.", true, Voice::Plain, 484},
    {"Hector V.", false, Voice::Friendly, 499}, {"Crystal B.", true, Voice::Casual, 428},    {"Randy L.", false, Voice::Brief, 441},
    {"Marisol D.", true, Voice::Impatient, 462}, {"Kyle H.", false, Voice::Plain, 470},      {"Patrice N.", true, Voice::Friendly, 493},
    {"Otis F.", false, Voice::Casual, 486},     {"Amber C.", true, Voice::Plain, 477},       {"Luis A.", false, Voice::Plain, 495},
    {"Gladys O.", true, Voice::Friendly, 500},  {"Trent Z.", false, Voice::Brief, 419},      {"Simone E.", true, Voice::Impatient, 466},
    {"Bubba J.", false, Voice::Casual, 455},    {"Ximena Q.", true, Voice::Plain, 489},      {"Walt I.", false, Voice::Impatient, 437},
    {"Kayleigh U.", true, Voice::Friendly, 474}, {"Marcus Y.", false, Voice::Brief, 485},    {"Rosa P.", true, Voice::Plain, 497},
    {"Dale M.", false, Voice::Casual, 446},     {"Jasmine T.", true, Voice::Impatient, 458}, {"Vinny C.", false, Voice::Impatient, 424},
};
inline constexpr int kPersonCount = static_cast<int>(sizeof(kPeople) / sizeof(kPeople[0]));

// What spoiled a ride the most.
enum class Fault { None, Late, Slow, Detour, Rough, Police, CutShort };

struct Review {
    Fault fault;
    const char* words;
};
inline constexpr Review kReviews[] = {
    {Fault::None, "Smooth ride, no small talk. Perfect."},
    {Fault::None, "Clean car and a calm driver."},
    {Fault::None, "Got me there without a scratch. In this city!"},
    {Fault::None, "Would ride again."},
    {Fault::None, "Knew the way without looking at the phone."},
    {Fault::None, "Actually used the turn signal."},
    {Fault::Late, "Waited forever at the curb."},
    {Fault::Late, "Nice enough, but I stood in the sun for ages."},
    {Fault::Late, "I watched the little car go round in circles."},
    {Fault::Slow, "My grandma drives faster."},
    {Fault::Slow, "Missed the first half of the movie."},
    {Fault::Slow, "Got there. Eventually."},
    {Fault::Detour, "Took the scenic route. Nobody asked for it."},
    {Fault::Detour, "Turned the wrong way and hoped I wouldn't notice."},
    {Fault::Rough, "Hit more things than a pinball."},
    {Fault::Rough, "I still hear the crunch."},
    {Fault::Rough, "My coffee is on the ceiling."},
    {Fault::Police, "Did not order a police chase."},
    {Fault::Police, "Sirens the whole way. I ducked."},
    {Fault::CutShort, "Jumped out in the middle of nowhere. Best decision today."},
    {Fault::CutShort, "I would rather crawl."},
};

}  // namespace rydeme

// What passengers write before the ride and say during it. Each has one of these voices.
#pragma once
#include "random.h"

namespace rydeme {

enum class Voice {
    Plain,      // Straightforward, with ordinary spelling.
    Friendly,   // Warm, with the occasional exclamation point.
    Brief,      // One to four words, no punctuation.
    Casual,     // Lowercase, with a little shorthand.
    Impatient,  // Has somewhere to be.
};

enum class Cue {
    OnMyWay, Here, Where, FirstText, LateText, GivesUp,                      // written
    Hello, Crash, Police, Detour, Speeding, WantsOut, GoodBye, BadBye,       // said in the car
};
inline constexpr int kCues = 14;

inline constexpr int kMostTakes = 3;
inline constexpr const char* kDialog[5][kCues][kMostTakes] = {
    {  // Plain
        {"Okay, thanks.", "Got it. I'll look out for you.", "See you in a bit."},
        {"I'm out front.", "Coming to you now.", "I see your car, I think."},
        {"I'm right at the pin.", "By the curb, at the pin.", "Standing exactly where the pin is."},
        {"What car are you driving?", "I'm at the pin already.", "Is there room for a bag?"},
        {"Are you still coming?", "How far out are you?", "The app says you're late."},
        {"I'll find another ride.", "Cancelled. It took too long."},
        {"Hi. You have the address, right?", "Hey. Thanks for picking me up.", "Hello. Straight there, please."},
        {"Whoa. Careful.", "What was that?", "Please watch the road."},
        {"Are those police for us?", "Why are the cops behind us?"},
        {"I think you missed the turn.", "Isn't it the other way?"},
        {"Could you slow down a bit?", "We're going pretty fast."},
        {"Stop the car. I'm getting out.", "That's enough. Let me out here."},
        {"This is me. Thanks.", "Thanks for the ride.", "Have a good one."},
        {"I'll walk next time.", "Well. We got here."},
    },
    {  // Friendly
        {"Awesome, see you soon!", "Perfect, thank you!", "Great, I'll be ready!"},
        {"I see you! Coming!", "Hey, I'm right here!", "On my way over to you!"},
        {"I'm right at the pin, waving!", "By the curb, you can't miss me!", "At the pin! I'll wave."},
        {"Hi! I'm all ready when you are.", "Hey! No rush, drive safe.", "Hi! I'll be by the curb."},
        {"Hey! Are you getting close?", "Hi, still on your way?", "Everything okay out there?"},
        {"Sorry, I had to get another ride!", "I can't wait any longer, sorry!"},
        {"Hi there! How's your day going?", "Hey! Love the car.", "Hello! Thanks so much for coming."},
        {"Oh my gosh! Are you okay?", "Yikes! Easy there!", "Oh! That was close!"},
        {"Um, is that siren for us?", "Oh no, are those cops?"},
        {"Oh, I think it was back there!", "Hey, I think you passed the turn!"},
        {"Ha, no need to fly!", "Maybe a little slower? Please?"},
        {"I'm sorry, I really need to get out.", "Please stop, I'll walk from here."},
        {"Thanks so much, bye!", "You're the best, drive safe!", "Five stars, thank you!"},
        {"Okay, that was... something.", "Um, thanks. Take care of yourself."},
    },
    {  // Brief
        {"ok", "cool", "thanks"},
        {"outside", "coming", "see you"},
        {"at the pin", "by the curb", "on the corner"},
        {"what car", "im ready", "at the pin"},
        {"how long", "still coming", "any update"},
        {"cancelled", "got another ride"},
        {"Hey.", "Hi.", "You know the way?"},
        {"Hey!", "Careful.", "Seriously?"},
        {"Cops.", "That's police."},
        {"Wrong way.", "You missed it."},
        {"Slow down.", "Too fast."},
        {"Stop. I'm out.", "Let me out."},
        {"Thanks.", "Later.", "Good ride."},
        {"Yeah. Bye.", "Never again."},
    },
    {  // Casual
        {"ok cool", "sick see u soon", "alright bet"},
        {"yo im right here", "i see u", "omw to the car"},
        {"im right at the pin lol", "by the curb", "literally at the pin"},
        {"hey can i eat in the car", "is it cool if i vape", "yo im outside"},
        {"yo u good", "where u at", "u still coming or what"},
        {"nvm got another one", "took too long my bad"},
        {"Yo, what's good?", "Hey, you got a charger?", "What's up? Nice ride."},
        {"Yo, what the hell!", "Bro. Bro!", "Dude, my drink!"},
        {"Uh, are they after you?", "Yo, cops. Be cool."},
        {"Wait, where are we going?", "Pretty sure that was the turn, man."},
        {"Okay, speed racer.", "This is kinda sketchy, man."},
        {"Nah, I'm good. Let me out.", "Yo, stop the car, I'm done."},
        {"Appreciate it, man.", "Cool, later!", "That was smooth."},
        {"I need to lie down.", "Yeah, that's one star."},
    },
    {  // Impatient
        {"Hurry, please.", "Good. I'm already late.", "Fine. How long?"},
        {"Finally. Coming.", "I'm out here already.", "I've been outside a while."},
        {"At the pin. Where else?", "Where the pin is.", "By the curb. Look up."},
        {"I'm in a hurry.", "Please be quick.", "I needed to leave five minutes ago."},
        {"What's taking so long?", "Where are you?", "Your little car isn't moving."},
        {"Forget it. I'm taking a cab.", "Too slow. Cancelled."},
        {"Finally. Let's go.", "Step on it, I'm late.", "Go, go. I'll buckle up on the way."},
        {"Are you serious?", "Do you even have a license?", "Watch where you're going!"},
        {"I do not have time for police.", "Tell me those aren't for you."},
        {"Where are you going? It's the other way.", "I'm not paying for a detour."},
        {"I said quick, not dead.", "I'm late, not suicidal. Slow down."},
        {"Stop the car. Now.", "Let me out. I'm reporting this."},
        {"Good. That was quick.", "Finally. Thanks.", "Made it. Thanks."},
        {"Unbelievable.", "You'll hear from support."},
    },
};

inline const char* lineOf(Voice voice, Cue cue, Random& random) {
    const auto& takes = kDialog[static_cast<int>(voice)][static_cast<int>(cue)];
    int count = 0;
    while (count < kMostTakes && takes[count]) count++;
    return takes[random.below(count)];
}

}  // namespace rydeme

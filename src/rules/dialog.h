// What customers write. Each has one of these voices, and a few lines for every occasion.
#pragma once
#include <string>

#include "random.h"

namespace hotbox {

enum class Voice {
    Plain,  // Straightforward, with ordinary spelling and punctuation.
    Polite,  // Full sentences, with a please or a thank you.
    Brief,  // One to four words, no punctuation.
    Friendly,  // Warm and conversational, with the occasional exclamation point.
    Casual,  // Lowercase texts with a little shorthand.
    Impatient,  // Short on patience and ready to eat.
};

enum class Cue {
    OnMyWay, StillWaiting, FrontDoor, BackDoor, Corner, HereWaiting, HereComing, HereLeave,
    FirstText, ImpatientText, WrongTurnText, ThanksGood, ThanksLate, ThanksRuined,
};

inline constexpr int kMostTakes = 3;
inline constexpr const char* kDialog[6][14][kMostTakes] = {
    {  // Plain
        {"Okay, thanks.", "See you in a bit.", "Got it. I'll watch for you."},
        {"That's fine.", "Okay, thanks for the update.", "Did they say how much longer?"},
        {"Use the front door.", "It's the one out front."},
        {"Come around to the back door.", "The door in the back."},
        {"I'm standing on the corner.", "I'm at the corner by the curb."},
        {"I'm already outside.", "I'm out here. Where are you?", "I'm outside. I think I see you."},
        {"Be right there.", "Okay, I'm heading out now.", "Give me a minute, I'm coming."},
        {"You can leave it at the door.", "Just set it by the door, thanks.", "Okay, leave it outside my door."},
        {"Can you get a fork with that?", "Hey, can you make sure it's all in there?", "Can you ask for ketchup?"},
        {"How far out are you?", "Are you almost here?", "Hey, what time do you think you'll be here?"},
        {"I think you missed the turn.", "Pretty sure it's the other way."},
        {"Got it. Thanks.", "Thanks, have a good one.", "Just grabbed it, thank you."},
        {"Got it. Took a while, huh?", "I was starting to wonder. Thanks.", "Well, at least it's here."},
        {"Hey, the bag's soaked.", "What happened? It's all over the bag.", "The whole thing's upside down."},
    },
    {  // Polite
        {"Thank you for letting me know.", "I'll see you soon. Thank you.", "Great, I'll keep an eye out for you."},
        {"That's all right. Thank you.", "I appreciate the update.", "Please let me know when it's ready."},
        {"Please come to the front door.", "It's the front door. Thank you."},
        {"Please use the back door.", "Could you come to the back door, please?"},
        {"I'm waiting on the street corner.", "Please meet me out on the corner."},
        {"I'm outside now. Thank you.", "I'm outside. Can you see me?", "I'm already outside. Where are you?"},
        {"Thank you. I'll be right out.", "I'm coming out now.", "Could you give me a moment? I'm on my way."},
        {"Please leave it at my door.", "You can set it by the door. Thank you.", "Would you leave it at the door, please?"},
        {"Could you please ask for extra sauce?", "Would you mind getting some napkins?", "Could you check for utensils, please?"},
        {"Do you have an updated arrival time?", "Could you let me know how far away you are?", "Will you be here soon?"},
        {"I think you may have missed the turn.", "Sorry, I think it's the other way."},
        {"Thank you very much. Have a nice day.", "Thank you for getting here so quickly.", "I have it now. Thank you, drive safely."},
        {"Thank you. I hope it's still warm.", "It's a bit late, but thank you.", "I wish I'd known it would take so long."},
        {"I'm sorry, but the food's spilled everywhere.", "The bottom of the bag is torn open.", "Did something happen on the way? It's a mess."},
    },
    {  // Brief
        {"ok", "thanks", "see you soon"},
        {"no problem", "ok thanks", "how much longer"},
        {"front door", "use the front"},
        {"back door", "round back"},
        {"at the corner", "on the street corner"},
        {"already outside", "out here now", "outside waiting"},
        {"coming", "be right out", "on my way"},
        {"leave at door", "by the door please", "at my door thanks"},
        {"extra napkins please", "can you get ketchup", "need a fork please"},
        {"how far", "any update", "almost here"},
        {"wrong way", "you missed the turn"},
        {"thanks", "got it thanks", "appreciate it"},
        {"finally", "took a while", "better late than never"},
        {"what happened", "the bag ripped", "it all spilled"},
    },
    {  // Friendly
        {"Great, thanks!", "Awesome, see you soon!", "Perfect, I'll look out for you."},
        {"No worries at all!", "Thanks for keeping me posted.", "All good, thanks for waiting!"},
        {"Right up front, thanks!", "The front door, please!"},
        {"It's the back door, thanks!", "Come on around to the back door."},
        {"I'm right here on the corner!", "Meet me at the street corner, thanks!"},
        {"I'm outside! I think I see you.", "Hey, I'm already out here!", "I'm outside waving at you!"},
        {"Great, I'm coming out!", "Be right out, thanks!", "Just grabbing my shoes, see you in a sec!"},
        {"By the door would be great!", "You can leave it at my door, thanks!", "Just pop it by the door please!"},
        {"Hi! Could you grab a couple of forks?", "Hey, mind asking for some hot sauce?", "Can you grab a few napkins? Thanks!"},
        {"Hey! Are you getting close?", "Hi, how much longer do you think it'll be?", "Hey, still on your way? I'm so hungry!"},
        {"Hey, I think you passed the turn!", "You missed the turn! Just come back around."},
        {"Got it, thanks so much!", "Oh, that smells good. Thanks!", "Thanks! You got here fast."},
        {"Hey, glad it made it. Thanks!", "Long wait, but it's here. Thanks!", "I was getting pretty hungry! Thanks."},
        {"Oh no, it's all spilled!", "Oh wow, did the bag break?", "Aw, the food's all over the place."},
    },
    {  // Casual
        {"ok cool", "sounds good thanks", "alright see u soon"},
        {"np", "all good im not going anywhere", "ok lmk when you leave"},
        {"front door pls", "the one out front"},
        {"back door thanks", "use the door out back"},
        {"im on the corner", "right on the street corner"},
        {"im outside already", "im outside where are you", "i think i see u im outside"},
        {"omw out", "ok coming now", "gimme a sec im coming out"},
        {"just leave it i look terrible rn", "at my door is fine thanks", "drop it at the door pls"},
        {"hey can u grab some ranch", "if theres extra fries im not saying no", "hey make sure nothings missing pls"},
        {"hey how far are u", "you close yet? im starving", "still coming?"},
        {"uh i think you missed the turn", "wait where are u going lol"},
        {"got it thanks", "oh nice still hot", "youre the best thanks"},
        {"damn that took a minute", "its cold but ill eat it", "yeah its late but thanks"},
        {"oh man its leaking", "damn what happened to the bag", "bro did you sit on it"},
    },
    {  // Impatient
        {"Okay. How long from there?", "Good, I skipped lunch for this.", "Alright. See you soon."},
        {"Still? How much longer?", "Can you ask what's taking so long?", "Okay. Let me know when you leave."},
        {"The front door.", "Just use the front door."},
        {"Back door.", "It's the door out back."},
        {"I'm on the corner already.", "Street corner. I'm standing right there."},
        {"I'm already out here.", "I'm outside. Where are you?", "Been outside for a while now."},
        {"Coming now.", "Give me a sec. I'm coming.", "I'm on my way out."},
        {"Just leave it at the door.", "Put it by the door. No need to wait.", "Leave it at my door please."},
        {"Can you check they got everything?", "Can you get extra napkins?", "Ask for extra sauce please."},
        {"What's taking so long?", "How many more minutes?", "You almost here? It's getting late."},
        {"You're going the wrong way.", "Where are you going? It's the other way."},
        {"Got it. I'm starving.", "Good, it's still hot. Thanks.", "Finally some food. Thanks."},
        {"That took forever.", "I've been waiting a long time.", "Finally. Is it even warm?"},
        {"Seriously? It's all over the bag.", "How am I supposed to eat this?", "The whole order's ruined."},
    },
};

inline std::string lineOf(Voice voice, Cue cue, Random& random) {
    const auto& takes = kDialog[static_cast<int>(voice)][static_cast<int>(cue)];
    int count = 0;
    while (count < kMostTakes && takes[count]) count++;
    return takes[random.below(count)];
}

}  // namespace hotbox

// What customers write and say. Each has one of these voices, and a few lines for every occasion.
#pragma once
#include <string>

#include "random.h"

namespace hotbox {

enum class Voice {
    BreakRoom,  // They get one short break and have to talk a coworker into covering it.
    WatchParty,  // They pass the phone around a room full of people who all have opinions about the delivery.
    LowProfile,  // They want to keep a perfectly ordinary purchase out of the neighborhood gossip.
    BlockCaptain,  // They run the block from a window and remember every vehicle that has ever parked there.
    Caretaker,  // They worry about the person bringing dinner and will try to feed them too.
    BoatOwner,  // They are forever halfway through fixing a boat that was supposed to be in the water by now.
};

enum class Cue {
    OnMyWay, StillWaiting, FrontDoor, BackDoor, Corner, HereWaiting, HereComing, HereLeave,
    FirstText, ImpatientText, CrashText, Greeting, Pin, ThanksGood, ThanksLate, ThanksRuined,
};

inline constexpr const char* kPinMark = "{pin}";  // stands for the four digits of the customer

inline constexpr int kMostTakes = 3;
inline constexpr const char* kDialog[6][16][kMostTakes] = {
    {  // BreakRoom
        {"ok gonna clock out when i see you", "good i got somebody on the register", "perfect i can sit down for this one"},
        {"ok i'll stay on the clock", "thanks i'll switch breaks with somebody", "ok tell me when they actually give it to you"},
        {"front door by the street", "use the front door please i'm on break"},
        {"back door. quicker for me", "around back to the back door"},
        {"street corner so i can see you pull up", "corner please i only get 15"},
        {"i'm out here on my break", "right here looking at the time", "yep i'm the one with the phone out"},
        {"coming out just gotta clock out", "on my way out. they found coverage", "coming now i just punched out"},
        {"leave it there i'll get it on break", "just set it down there i'm stuck", "leave it there please i can't get away"},
        {"hey is that time usually right", "can you lmk when you leave i get 15", "if they ask yes i need the receipt"},
        {"how close i gotta punch back in", "i got 4 minutes can i make it", "hey the person covering me has to go"},
        {"did you just go thru a building", "you ok? it showed you in the canal"},
        {"That's me. Can I get it real quick?", "Hi. I had to trade a Saturday for this.", "Oh good, I can still sit down."},
        {"It's {pin}. That's my punch code too.", "Hang on, I'm looking at my hours. Here. {pin}."},
        {"Thanks. I got the whole break left.", "Oh good, I don't have to eat at the register.", "Thank you. I'm gonna go sit in the air."},
        {"Well, there goes my break.", "Thanks. I'll eat it standing up.", "I gotta get back. Can you just pass it here?"},
        {"Oh, I can't take that in where I work.",
         "Is that coming out the bottom? This is my only clean shirt.",
         "Damn. I was gonna eat that in my car."},
    },
    {  // WatchParty
        {"we see you lol", "ok i told everybody quit asking", "good they can stop looking out the window"},
        {"ok i'll tell em it's the kitchen", "take your time we're still arguing", "ok they wanna know how many people in line"},
        {"front door we can all see it", "front door please we voted"},
        {"back door we're all in back", "go round to the back door everybody's there"},
        {"meet me on the corner just me", "corner. i'll keep the others here"},
        {"i'm right here they sent me", "out here already everyone else is inside", "it's me i'm the one waving"},
        {"coming out i got picked", "on my way out oh god here they all come", "coming now don't give it to anybody else"},
        {"leave it there i'll send somebody", "just put it down there we see it", "leave it there they're fighting over who goes"},
        {"hey theres a lot of us check the bag pls", "everyone here wants to know how big it is", "can we get enough napkins for like 9"},
        {"they made me ask where you are", "hey they're starting on the ice", "we got a bet going are you lost"},
        {"whole room just went OHHH you ok", "do that again my cousin missed it"},
        {"Hey! Everybody, it's here!", "I said I'd get it. Now look how many came.", "Is that all one bag? Wait till they see this."},
        {"It's {pin}. We all know it by now.", "Quit yelling numbers. I got it. {pin}."},
        {"Thanks! I get first pick for coming out.", "Right on time. I owe somebody ten bucks.", "Thank you. Listen to how quiet it gets."},
        {"Half of 'em left. Works out for me.", "You missed a hell of an argument.", "They sent me out to ask what happened."},
        {"Oh, I'm making you show them that.", "Who's gonna tell everybody? 'Cause I'm not.", "Hold it like that. I need a picture for the group."},
    },
    {  // LowProfile
        {"ok keep it between us", "good no need to call", "ok if anybody asks you're visiting"},
        {"fine just don't put me on speaker", "ok no need to say my name in there", "good that'll give them time to leave"},
        {"front door. act like you know me", "front door please skip the bell"},
        {"back door less foot traffic", "use the back door out of camera range"},
        {"corner. don't pull up to the address", "street corner i'll find you"},
        {"i'm right here don't wave", "yes i see you stop looking around", "already out here put the phone away"},
        {"coming out now look natural", "on my way out don't say my name", "coming out now let me check the hall"},
        {"leave it there crop out the plates", "put it down there and keep moving", "leave it there just the bag in the pic"},
        {"does my full name show on your end", "hey can people see what i ordered", "please don't post anything from here"},
        {"how much longer they're coming back", "hey i had a whole window here", "you close? the blinds just moved"},
        {"you went thru a fence was it ours", "did you hit something do they need my info"},
        {"Hey. We went to school together, okay?",
         "Hey, just talk to me like we do this all the time.",
         "Hi. If you hear somebody ask, it's for next door."},
        {"It's {pin}. Don't repeat it.", "Come in a little closer. {pin}."},
        {"Good. Nobody even got up. Thank you.", "Thanks. I appreciate you keeping it down.", "Thanks. I don't think the dog even heard you."},
        {"Well, they all know now.", "Thanks. I had to say you were family.", "I told them you were looking for a dog."},
        {"How am I supposed to sneak that past anybody?", "Oh hell, that's gonna leave a trail.", "Can you turn the wet side in toward me?"},
    },
    {  // BlockCaptain
        {"Good. I'll watch for you.", "Thanks. Mind the sprinklers.", "Fine. You can use the loading space."},
        {"That's fine. I know the manager.", "Thank you for the update. I'll make a note.", "No hurry. They're towing someone now."},
        {"Front door. Numbers face the road.", "Main entrance. Front door."},
        {"Back door. Gate swings toward you.", "Back door please. Stay off the sod."},
        {"Street corner. Keep the ramp clear.", "The corner. Don't block the crossing."},
        {"I'm out here. I saw you pull in.", "Right here. You're fine for two minutes.", "I'm outside already. That's me waving."},
        {"Coming out to meet you now.", "I'll be right out. I'm locking up.", "On my way out. Watch the curb."},
        {"Leave it there. I have it on camera.", "Set it there please. Clear of the swing.", "Leave it there. I'll bring it in."},
        {"Please keep all four wheels off the grass.", "Just so you know, the tow sign is real.", "Are you in the vehicle on file?"},
        {"I cleared a space. Are you close?", "Do I need to extend the parking pass?", "Your time changed twice. Is that correct?"},
        {"Did you take out the median sign again?", "Your dot went right over the new sod."},
        {"Hello. You're fine there, I called it in.", "Hi. We usually have a cone there.", "Hello. Did you happen to see who moved that bin?"},
        {"The number is {pin}. That's for today only.", "I wrote it down. {pin}. You can keep the slip."},
        {"Very nice. I'll put a good word in.", "Thank you. You can use our exit gate.", "Excellent. I wish we could request people."},
        {"I'll put down the time you actually got here.", "You're here. I'll let the office know.", "Was that the bridge again? I'll put bridge."},
        {"Hold it over the grass, please.", "Oh dear. Do you have a form for this?", "That's fresh sealant you're dripping on."},
    },
    {  // Caretaker
        {"Good honey watch those turns", "Ok take it easy in this heat", "Thank you keep your eyes on the road"},
        {"That's ok are they letting you sit", "Don't be sorry you don't cook it", "Ok wait inside if they'll let you"},
        {"Front door honey there's shade", "Come to the front door watch your step"},
        {"Back door dear mind the hose", "Use the back door it's cooler"},
        {"Meet me on the corner stay in the shade", "The corner honey don't cross twice"},
        {"Right here honey look up a little", "Already out here dear take your time", "I'm here waving with both hands"},
        {"Coming out honey stay put", "Be right out let me get my shoes", "Coming now you stay where it's cool"},
        {"Leave it there honey get out of the sun", "Just set it down there save your back", "Leave it right there I'll get it dear"},
        {"Honey do they give you gas money", "You got water with you today?", "If it's heavy make two trips please"},
        {"Everything ok out there honey?", "You should be here by now I'm worried", "Just let me know you're alright"},
        {"Oh honey did your car roll", "Saw that jump please tell me you're ok"},
        {"Hey, look at you carrying all that.", "Hi honey. When did you eat last?", "Come here, let me take some of that weight."},
        {"Oh, the little number. {pin}.", "I saved it for you, honey. {pin}."},
        {"Still warm! You want some for the ride?",
         "Thanks, honey. Go get yourself a cold drink.",
         "Look at that. You got here before I set the table."},
        {"There you are. I was about to come look.", "Oh, I'm glad you're okay. I can heat it up.", "Long ride, huh? Here, give me that."},
        {"Never mind the bag. Let me see your hands.",
         "Oh honey, did any of that get on you?",
         "Is that glass? Honey, did you drive here like that?"},
    },
    {  // BoatOwner
        {"good i'll wash up", "ok i can get one more bolt in", "great i'll shut this thing off"},
        {"fine by me tide's out anyway", "ok back under the boat i go", "no sweat i'm waiting on a part too"},
        {"front door don't try to squeeze past the boat", "front door by the road bud"},
        {"back door past the trailer", "come to the back door mind the hitch"},
        {"corner so you don't have to back in", "street corner bud more room to turn"},
        {"out here already bud", "i'm right here hands are filthy", "right here looking right at ya"},
        {"coming out gotta wipe my hands", "headed out now got one shoe on", "be right out let me kill the motor"},
        {"set it down there hands are full", "leave it there bud i'll grab it", "leave it right there i'll wash up first"},
        {"hey can you ask for extra paper towels", "need a fork if they got one mine's bent", "anything in there gotta stay upright"},
        {"how far out i got a tide to catch", "hey bud you having engine trouble", "you close i'm losing daylight here"},
        {"you launch off that bridge or what", "hell of a turn there bud still with us"},
        {"How we doing? Mind the grease.", "Hey there. Smell gas or is it just me?", "Hey bud. You know anything about outboards?"},
        {"Yeah, {pin}. Same as the trailer lock.", "Let me get my good glasses. {pin}."},
        {"Thanks bud. I can get out before low tide.", "Oh yeah, that's still plenty hot.", "Appreciate it. Saved me cleaning up to go into town."},
        {"Well, missed the tide. Might as well eat.",
         "Got the whole thing running waiting on you.",
         "That's all right. Boat's been ten minutes from done since April."},
        {"How deep was the water you went through?", "Hell, let me get a bucket under that.", "You had that tied down, didn't you?"},
    },
};

inline std::string lineOf(Voice voice, Cue cue, Random& random) {
    const auto& takes = kDialog[static_cast<int>(voice)][static_cast<int>(cue)];
    int count = 0;
    while (count < kMostTakes && takes[count]) count++;
    return takes[random.below(count)];
}

}  // namespace hotbox

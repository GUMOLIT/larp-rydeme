#pragma once
#include "dialog.h"
#include "places.h"

namespace hotbox {

struct Customer {
    const char* name;
    bool woman;
    Voice voice;
};

inline constexpr Customer kCustomers[] = {
    {"Maria G.", true, Voice::Friendly}, {"Dwayne P.", false, Voice::Polite}, {"Tiffany R.", true, Voice::Friendly},
    {"Carlos M.", false, Voice::Brief}, {"Brenda K.", true, Voice::Casual}, {"Chad W.", false, Voice::Friendly},
    {"Yolanda S.", true, Voice::Casual}, {"Earl T.", false, Voice::Brief}, {"Destiny J.", true, Voice::Plain},
    {"Hector V.", false, Voice::Friendly}, {"Crystal B.", true, Voice::Casual}, {"Randy L.", false, Voice::Brief},
    {"Marisol D.", true, Voice::Impatient}, {"Kyle H.", false, Voice::Plain}, {"Patrice N.", true, Voice::Friendly},
    {"Otis F.", false, Voice::Casual}, {"Amber C.", true, Voice::Plain}, {"Luis A.", false, Voice::Polite},
    {"Gladys O.", true, Voice::Polite}, {"Trent Z.", false, Voice::Brief}, {"Simone E.", true, Voice::Impatient},
    {"Bubba J.", false, Voice::Polite}, {"Ximena Q.", true, Voice::Plain}, {"Walt I.", false, Voice::Impatient},
    {"Kayleigh U.", true, Voice::Polite}, {"Marcus Y.", false, Voice::Brief}, {"Rosa P.", true, Voice::Plain},
    {"Dale M.", false, Voice::Casual}, {"Jasmine T.", true, Voice::Impatient}, {"Vinny C.", false, Voice::Impatient},
};
inline constexpr int kCustomerCount = static_cast<int>(sizeof(kCustomers) / sizeof(kCustomers[0]));

inline constexpr int kDishesPerMenu = 7;
struct Menu {
    Food food;
    const char* dishes[kDishesPerMenu];
};
inline constexpr Menu kMenus[] = {
    {Food::Burgers, {"Double cheeseburger", "Bacon burger", "Large fries", "Onion rings", "Vanilla shake", "Kids meal, no toy", "Large cola, light ice"}},
    {Food::Barbecue, {"Prairie sandwich box meal", "Brisket sandwich", "Rodeo burger", "Curly fries", "Corn on the cob", "Pecan pie", "Large root beer"}},
    {Food::Chicken, {"10 pc. bucket", "Spicy chicken sandwich", "Mashed potatoes", "Coleslaw", "Buttermilk biscuit", "Hot wings", "Sweet tea"}},
    {Food::Tacos, {"Da Bomb burrito", "Three hard tacos", "Loaded nachos", "Quesadilla", "Cinnamon twists", "Extra fire sauce, all of it", "Blue slush"}},
    {Food::Latin, {"Ropa vieja", "Vaca frita", "Yuca fries", "Empanadas, three", "Sweet plantains", "Arroz con pollo", "Guava pastry"}},
    {Food::Waffles, {"Pecan waffle", "Hash browns", "Two eggs, scrambled", "Side of bacon", "Waffle, burnt on purpose", "Orange juice", "Black coffee"}},
    {Food::Seafood, {"Conch fritters", "Grouper sandwich", "Peel and eat shrimp", "Crab legs", "Gator bites", "Key lime pie", "Hush puppies"}},
};
inline const Menu& menuOf(Food food) { return kMenus[static_cast<int>(food)]; }

enum class Spot { FrontDoor, BackDoor, Corner };
inline constexpr Spot kSpots[] = {Spot::FrontDoor, Spot::BackDoor, Spot::Corner};
inline const char* spotWords(Spot spot) {
    switch (spot) {
        case Spot::BackDoor: return "at the back door";
        case Spot::Corner: return "on the corner";
        default: return "at the front door";
    }
}

struct Instruction {
    Spot spot;
    bool inPerson;  // otherwise the order is left there
    const char* text;
};
inline constexpr bool kLeaveIt = false, kInPerson = true;
inline constexpr Instruction kInstructions[] = {
    {Spot::FrontDoor, kLeaveIt, "Leave it by the front door, thanks."},
    {Spot::FrontDoor, kLeaveIt, "Please set the bag next to the front door."},
    {Spot::FrontDoor, kLeaveIt, "Front door please, just leave it there."},
    {Spot::FrontDoor, kLeaveIt, "Leave at front door. No need to knock."},
    {Spot::FrontDoor, kLeaveIt, "Please leave it outside my front door."},
    {Spot::FrontDoor, kLeaveIt, "Set it down by the front door and ring once."},
    {Spot::FrontDoor, kLeaveIt, "Leave it at the front door and text me."},
    {Spot::FrontDoor, kLeaveIt, "Just put it by the front door please."},
    {Spot::FrontDoor, kLeaveIt, "Leave by front door. Please don't ring the bell."},
    {Spot::FrontDoor, kLeaveIt, "Please leave it to the left of the front door."},
    {Spot::FrontDoor, kInPerson, "I'll take it at the front door."},
    {Spot::FrontDoor, kInPerson, "I'll be at the front door."},
    {Spot::FrontDoor, kInPerson, "Meet me at the front door please."},
    {Spot::FrontDoor, kInPerson, "Hand it to me at the front door, thanks."},
    {Spot::FrontDoor, kInPerson, "I'll meet you out front at the door."},
    {Spot::FrontDoor, kInPerson, "I'll be waiting by the front door."},
    {Spot::FrontDoor, kInPerson, "I'll be standing at the front door."},
    {Spot::FrontDoor, kInPerson, "Look for me at the front door."},
    {Spot::BackDoor, kLeaveIt, "Leave it at the back door please."},
    {Spot::BackDoor, kLeaveIt, "Set the bag by the back door, thanks."},
    {Spot::BackDoor, kLeaveIt, "Please leave it outside the back door."},
    {Spot::BackDoor, kLeaveIt, "Leave at back door. No knock needed."},
    {Spot::BackDoor, kLeaveIt, "Just put it down by the door out back."},
    {Spot::BackDoor, kLeaveIt, "Leave it by the back door and send me a text."},
    {Spot::BackDoor, kLeaveIt, "Please leave at the back door and knock."},
    {Spot::BackDoor, kLeaveIt, "Go around back and leave it by the door."},
    {Spot::BackDoor, kInPerson, "I'll meet you at the back door."},
    {Spot::BackDoor, kInPerson, "Hand it to me at the back door please."},
    {Spot::BackDoor, kInPerson, "I'll be at the back door."},
    {Spot::BackDoor, kInPerson, "I'll be by the door out back."},
    {Spot::BackDoor, kInPerson, "Come to the back door. I'll take it there."},
    {Spot::BackDoor, kInPerson, "I'll be waiting at the back door."},
    {Spot::Corner, kInPerson, "I'll meet you on the street corner."},
    {Spot::Corner, kInPerson, "I'm waiting on the corner. Meet me there please."},
    {Spot::Corner, kInPerson, "I'll be standing on the corner. Hand it to me there."},
    {Spot::Corner, kInPerson, "Meet me at the corner by the curb."},
    {Spot::Corner, kInPerson, "I'll be waiting for you on the street corner."},
    {Spot::Corner, kInPerson, "Look for me on the corner. I'll take it there."},
    {Spot::Corner, kInPerson, "Please meet me on the corner of the street."},
    {Spot::Corner, kInPerson, "I'll grab it from you at the street corner."},
};
inline constexpr int kInstructionCount = static_cast<int>(sizeof(kInstructions) / sizeof(kInstructions[0]));

// What a customer writes, for the delivery they had.
struct Review {
    int stars;
    bool isLate, isDamaged;
    const char* words;

    bool suits(int given, bool wasLate, bool wasDamaged) const {
        if (stars != given || (isLate && !wasLate) || (isDamaged && !wasDamaged)) return false;
        return isLate || isDamaged || !(wasLate || wasDamaged);
    }
};
inline constexpr Review kReviews[] = {
    {1, false, true, "Everything spilled out in the bag."},
    {1, false, true, "The food was crushed. Couldn't eat it."},
    {1, false, true, "My drink spilled all over the food."},
    {1, false, true, "The bag was torn open and half the food fell out."},
    {1, false, true, "Whole order was soaked through."},
    {1, false, true, "All the containers came open. What a mess."},
    {1, false, true, "Food was upside down and completely ruined."},
    {1, false, true, "Nothing left to eat by the time it got here."},
    {2, true, true, "Really late and the bag was leaking."},
    {2, true, true, "Arrived late and half my drink was in the bag."},
    {2, true, true, "Late and the food was squashed."},
    {2, true, false, "Almost an hour late."},
    {2, true, false, "Took forever. Food was ice cold."},
    {2, true, false, "Got here way past the delivery time."},
    {2, true, false, "Over half an hour late and cold."},
    {2, true, false, "Had to wait way too long for this."},
    {2, false, true, "Quick, but the food was all over the bag."},
    {2, false, true, "Got here on time but half of it had spilled."},
    {2, false, true, "The driver was nice. The food was a mess."},
    {3, true, false, "Delivery was late but the food was fine."},
    {3, true, false, "Got here late."},
    {3, true, false, "Arrived late and a little cold."},
    {3, true, false, "Nice driver, just took too long."},
    {3, true, false, "Came later than the app said."},
    {3, true, false, "Order was right but it was late."},
    {3, true, false, "Had to wait an extra 20 minutes."},
    {3, true, false, "Late delivery. Everything else was okay."},
    {4, true, false, "A few minutes late but still hot."},
    {4, true, false, "Good delivery, just a little behind schedule."},
    {4, true, false, "Got here a little late. Nice driver though."},
    {4, true, false, "Five minutes late, otherwise great."},
    {4, true, false, "A little slow but the food was warm."},
    {4, false, true, "Bag was a bit wet on the bottom. Food was fine."},
    {4, false, true, "Box was dented but everything inside was fine."},
    {4, false, true, "Small spill in the bag, nothing major."},
    {4, false, false, "Good delivery."},
    {4, false, false, "All good, thanks."},
    {4, false, false, "No problems with my order."},
    {5, false, false, "Right on time, thanks!"},
    {5, false, false, "Everything was still hot."},
    {5, false, false, "Quick delivery and a nice driver."},
    {5, false, false, "Got here early. Thank you!"},
    {5, false, false, "Super fast, thank you!"},
    {5, false, false, "Food arrived hot and on time."},
    {5, false, false, "Great service, no issues."},
    {5, false, false, "Thanks for the quick delivery!"},
};

// What they write when the bag stood where it shouldn't.
inline constexpr const char* kBlockedReviews[] = {
    "Bag was right against the door. Couldn't open it.",
    "Knocked the bag over with the door.",
    "Left it right in front of the door.",
    "Please don't block the door next time.",
};
inline constexpr const char* kFarReviews[] = {
    "Not left at the door. Had to go find it.",
    "Left it way out front instead of at the door.",
    "Had to walk out to get my food.",
    "Bag was nowhere near the door.",
};

}  // namespace hotbox

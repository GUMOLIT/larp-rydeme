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
    {Spot::FrontDoor, kInPerson, "Knock on the front door and I'll get it."},
    {Spot::FrontDoor, kInPerson, "Meet me at the front door please."},
    {Spot::FrontDoor, kInPerson, "Hand it to me at the front door, thanks."},
    {Spot::FrontDoor, kInPerson, "I'll meet you out front at the door."},
    {Spot::FrontDoor, kInPerson, "Ring the front doorbell and wait for me please."},
    {Spot::FrontDoor, kInPerson, "Please wait for me at the front door."},
    {Spot::FrontDoor, kInPerson, "Text when you're here. I'll meet you at the front door."},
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
    {Spot::BackDoor, kInPerson, "Knock at the back door. I'll come get it."},
    {Spot::BackDoor, kInPerson, "Please wait for me by the door out back."},
    {Spot::BackDoor, kInPerson, "Come to the back door. I'll take it there."},
    {Spot::BackDoor, kInPerson, "Text me and I'll meet you at the back door."},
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

inline constexpr int kReviewsPerStar = 8;
inline constexpr const char* kReviews[5][kReviewsPerStar] = {
    {"Everything spilled out in the bag.",
     "The food was crushed. Couldn't eat it.",
     "My drink spilled all over the food.",
     "The bag was torn open and half the food fell out.",
     "Whole order was soaked through.",
     "All the containers came open. What a mess.",
     "Food was upside down and completely ruined.",
     "Nothing left to eat by the time it got here."},
    {"Almost an hour late.",
     "Really late and the bag was leaking.",
     "Took forever. Food was ice cold.",
     "Arrived late and half my drink was in the bag.",
     "Got here way past the delivery time.",
     "Over half an hour late and cold.",
     "Late and the food was squashed.",
     "Had to wait way too long for this."},
    {"Delivery was late but the food was fine.",
     "Got here late.",
     "Arrived late and a little cold.",
     "Nice driver, just took too long.",
     "Came later than the app said.",
     "Order was right but it was late.",
     "Had to wait an extra 20 minutes.",
     "Late delivery. Everything else was okay."},
    {"A few minutes late but still hot.",
     "Good delivery, just a little behind schedule.",
     "Bag was a bit wet on the bottom. Food was fine.",
     "Got here a little late. Nice driver though.",
     "Box was dented but everything inside was fine.",
     "Five minutes late, otherwise great.",
     "A little slow but the food was warm.",
     "Small spill in the bag, nothing major."},
    {"Right on time, thanks!",
     "Everything was still hot.",
     "Quick delivery and a nice driver.",
     "Got here early. Thank you!",
     "Super fast, thank you!",
     "Food arrived hot and on time.",
     "Great service, no issues.",
     "Thanks for the quick delivery!"},
};

}  // namespace hotbox

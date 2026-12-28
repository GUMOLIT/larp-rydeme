#pragma once
#include "places.h"

namespace hotbox {

struct Customer {
    const char* name;
    bool woman;
};

inline constexpr Customer kCustomers[] = {
    {"Maria G.", true},   {"Dwayne P.", false}, {"Tiffany R.", true},  {"Carlos M.", false}, {"Brenda K.", true},
    {"Chad W.", false},   {"Yolanda S.", true}, {"Earl T.", false},    {"Destiny J.", true}, {"Hector V.", false},
    {"Crystal B.", true}, {"Randy L.", false},  {"Marisol D.", true},  {"Kyle H.", false},   {"Patrice N.", true},
    {"Otis F.", false},   {"Amber C.", true},   {"Luis A.", false},    {"Gladys O.", true},  {"Trent Z.", false},
    {"Simone E.", true},  {"Bubba J.", false},  {"Ximena Q.", true},   {"Walt I.", false},   {"Kayleigh U.", true},
    {"Marcus Y.", false}, {"Rosa P.", true},    {"Dale M.", false},    {"Jasmine T.", true}, {"Vinny C.", false},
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

enum class Spot { FrontDoor, BackDoor, Mailbox, Corner };
inline constexpr Spot kSpots[] = {Spot::FrontDoor, Spot::BackDoor, Spot::Mailbox, Spot::Corner};
inline const char* spotWords(Spot spot) {
    switch (spot) {
        case Spot::BackDoor: return "at the back door";
        case Spot::Mailbox: return "by the mailbox";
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
    {Spot::FrontDoor, kLeaveIt, "Leave it at my door. Baby asleep, do NOT knock."},
    {Spot::FrontDoor, kLeaveIt, "Leave at my door. The gator in the yard is mine."},
    {Spot::FrontDoor, kLeaveIt, "Leave it on the step. The HOA is watching."},
    {Spot::FrontDoor, kLeaveIt, "Put it by the door and text me. I'm live streaming."},
    {Spot::FrontDoor, kLeaveIt, "Leave at my door. If my ex answers, wrong house."},
    {Spot::FrontDoor, kLeaveIt, "At the door. The dog is friendly. Mostly."},
    {Spot::FrontDoor, kInPerson, "Hand it to me. I'm the one in the bathrobe."},
    {Spot::FrontDoor, kInPerson, "Hand it to me. Raccoons got the last three."},
    {Spot::FrontDoor, kInPerson, "Hand it to me please. The bell is broken."},
    {Spot::FrontDoor, kInPerson, "Hand it to me. I will be counting the fries."},
    {Spot::BackDoor, kLeaveIt, "Leave it at the back door. My diet starts out front."},
    {Spot::BackDoor, kLeaveIt, "Go around back. The front door is just for cops."},
    {Spot::BackDoor, kLeaveIt, "Back door please. My roommate eats everything."},
    {Spot::BackDoor, kLeaveIt, "Around the back, on the step. Ignore the still."},
    {Spot::BackDoor, kInPerson, "Come around back. I'm not telling my wife."},
    {Spot::BackDoor, kInPerson, "I'm out back. Follow the smell of lighter fluid."},
    {Spot::BackDoor, kInPerson, "Meet me at the back door. Front's painted shut."},
    {Spot::Mailbox, kLeaveIt, "Leave it by the mailbox. The dog knows the porch."},
    {Spot::Mailbox, kLeaveIt, "By the mailbox. The porch is not up to code."},
    {Spot::Mailbox, kInPerson, "I'll be at the mailbox. I need the steps."},
    {Spot::Mailbox, kInPerson, "Meet me at the mailbox. My in-laws are in there."},
    {Spot::Corner, kInPerson, "I'm on the corner. Not like that."},
    {Spot::Corner, kInPerson, "Meet me on the corner. My car just got towed."},
    {Spot::Corner, kInPerson, "I'm at the crossing. Look for the hungry one."},
    {Spot::Corner, kInPerson, "On the corner. My boss thinks I'm at the dentist."},
    {Spot::Corner, kInPerson, "Bring it to the corner. I don't tell apps where I live."},
};
inline constexpr int kInstructionCount = static_cast<int>(sizeof(kInstructions) / sizeof(kInstructions[0]));

inline constexpr const char* kReviews[5][3] = {
    {"My soup is now a rug.", "Food arrived. Barely food.", "I ordered lunch. Got a crime scene."},
    {"Cold. Like my ex.", "Late, and the bag was dented somehow.", "Fries were in the drink."},
    {"It was fine.", "Food was food.", "Right house, wrong decade."},
    {"Pretty quick, thanks!", "Good. Bag only slightly squashed.", "Nice driver. Loud car."},
    {"Still hot! Unreal.", "Best driver in Leonida.", "Fast, polite, did not run over my mailbox."},
};

}  // namespace hotbox

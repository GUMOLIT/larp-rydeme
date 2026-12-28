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
    {"Maria G.", true, Voice::BlockCaptain}, {"Dwayne P.", false, Voice::Caretaker}, {"Tiffany R.", true, Voice::BoatOwner},
    {"Carlos M.", false, Voice::BreakRoom}, {"Brenda K.", true, Voice::WatchParty}, {"Chad W.", false, Voice::LowProfile},
    {"Yolanda S.", true, Voice::BreakRoom}, {"Earl T.", false, Voice::LowProfile}, {"Destiny J.", true, Voice::WatchParty},
    {"Hector V.", false, Voice::BlockCaptain}, {"Crystal B.", true, Voice::LowProfile}, {"Randy L.", false, Voice::BreakRoom},
    {"Marisol D.", true, Voice::Caretaker}, {"Kyle H.", false, Voice::WatchParty}, {"Patrice N.", true, Voice::BoatOwner},
    {"Otis F.", false, Voice::BlockCaptain}, {"Amber C.", true, Voice::Caretaker}, {"Luis A.", false, Voice::BoatOwner},
    {"Gladys O.", true, Voice::BreakRoom}, {"Trent Z.", false, Voice::BlockCaptain}, {"Simone E.", true, Voice::WatchParty},
    {"Bubba J.", false, Voice::Caretaker}, {"Ximena Q.", true, Voice::LowProfile}, {"Walt I.", false, Voice::BoatOwner},
    {"Kayleigh U.", true, Voice::BlockCaptain}, {"Marcus Y.", false, Voice::BreakRoom}, {"Rosa P.", true, Voice::BoatOwner},
    {"Dale M.", false, Voice::WatchParty}, {"Jasmine T.", true, Voice::LowProfile}, {"Vinny C.", false, Voice::Caretaker},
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
    {Spot::FrontDoor, kLeaveIt, "Leave at front door. Baby asleep, do NOT knock."},
    {Spot::FrontDoor, kLeaveIt, "Leave by front door. Bell rings in both units."},
    {Spot::FrontDoor, kLeaveIt, "Set it by the front door off the wet paint."},
    {Spot::FrontDoor, kLeaveIt, "Leave at front door. Dog knows the word delivery."},
    {Spot::FrontDoor, kLeaveIt, "Leave outside front door. I can see through the flag."},
    {Spot::FrontDoor, kLeaveIt, "Leave on front step. Keep the gate latched this time."},
    {Spot::FrontDoor, kLeaveIt, "Leave at front door. Please keep my feet out of pic."},
    {Spot::FrontDoor, kLeaveIt, "Leave by front door. Mat's still drying."},
    {Spot::FrontDoor, kLeaveIt, "Set it at the front door. Ignore the open house sign."},
    {Spot::FrontDoor, kLeaveIt, "Leave at front door. Knock once if the TV's on."},
    {Spot::FrontDoor, kInPerson, "Hand it to me at the front door. I'll sign if needed."},
    {Spot::FrontDoor, kInPerson, "Front door, hand it to me. Ants got here first once."},
    {Spot::FrontDoor, kInPerson, "Meet me at the front door. Bell shocks people."},
    {Spot::FrontDoor, kInPerson, "Front door. Hand it to me over the baby gate."},
    {Spot::FrontDoor, kInPerson, "Hand it to me at front door. No need to buzz all 6."},
    {Spot::FrontDoor, kInPerson, "Meet me at the front door. Give me time on the locks."},
    {Spot::FrontDoor, kInPerson, "Front door, hand it to me. Don't let the bird out."},
    {Spot::FrontDoor, kInPerson, "Hand to me at front door. Raccoons wait here."},
    {Spot::BackDoor, kLeaveIt, "Leave at back door. Front is a whole other rental."},
    {Spot::BackDoor, kLeaveIt, "Leave by back door. Don't wake the ducks."},
    {Spot::BackDoor, kLeaveIt, "Set it by the back door where the roof still is."},
    {Spot::BackDoor, kLeaveIt, "Leave on back step. Please shut the pool gate."},
    {Spot::BackDoor, kLeaveIt, "Leave at back door. Watch the fishing line."},
    {Spot::BackDoor, kLeaveIt, "Leave by back door. Gate lifts up then slides."},
    {Spot::BackDoor, kLeaveIt, "Leave at back door. Front bell calls my landlord."},
    {Spot::BackDoor, kLeaveIt, "Set it down at back door. Careful, tile gets slick."},
    {Spot::BackDoor, kInPerson, "Meet me at the back door. Front's painted shut."},
    {Spot::BackDoor, kInPerson, "Hand it to me at back door. I'm still on the clock."},
    {Spot::BackDoor, kInPerson, "Back door. Hand it to me before the dogs notice."},
    {Spot::BackDoor, kInPerson, "Meet me at the back door. Ignore the yard sale."},
    {Spot::BackDoor, kInPerson, "Hand it to me at back door. Front steps are gone."},
    {Spot::BackDoor, kInPerson, "Meet me at back door. Walk wide around the grill."},
    {Spot::Corner, kInPerson, "Meet me on the corner. My car just got towed."},
    {Spot::Corner, kInPerson, "Hand it to me on the corner. I'll walk the rest."},
    {Spot::Corner, kInPerson, "Meet me at the corner. Gate code changes hourly."},
    {Spot::Corner, kInPerson, "Meet me on the corner. I'm saving a parking spot."},
    {Spot::Corner, kInPerson, "Corner please. Hand it to me, I'm between buses."},
    {Spot::Corner, kInPerson, "Meet me at the corner. They charge to pull in here."},
    {Spot::Corner, kInPerson, "Hand it to me on the corner. Don't get in the line."},
    {Spot::Corner, kInPerson, "Meet me on the corner. I quit, can't go back in."},
};
inline constexpr int kInstructionCount = static_cast<int>(sizeof(kInstructions) / sizeof(kInstructions[0]));

inline constexpr int kReviewsPerStar = 8;
inline constexpr const char* kReviews[5][kReviewsPerStar] = {
    {"Bag was dripping before they got out.",
     "There's road grit inside the bag.",
     "Had to show support a picture of my lap.",
     "They handed me the handles and the rest fell out.",
     "The paper bag was full of water. How long was it in?",
     "I could see my order through the bottom of the bag.",
     "Had to hose off the whole front walk.",
     "They asked if I had another bag ready."},
    {"Late and I had to peel the receipt off my food.",
     "Everything slid to one end and stayed there.",
     "They were nice. I still want my money back.",
     "Got here cold. I could've walked there.",
     "One dry napkin left in the whole order.",
     "Food was upside down. Bag was right side up.",
     "I watched them pass me three separate times.",
     "Took so long the people I ordered for went home."},
    {"Fine once I got it warmed up.",
     "They got here right when I gave up and called.",
     "Bag a little flat. Nothing missing.",
     "Had to go looking but we found each other.",
     "Made it with a minute left on my break.",
     "Food was fine. I know way too much about their ex.",
     "Took about as long as it said the second time.",
     "Took a while. At least they kept me posted."},
    {"Nice driver. Loud car.",
     "Still warm. Could use fewer updates.",
     "Quick once they got on the right side of the canal.",
     "Good. They even put the cone back.",
     "Little late but they did warn me.",
     "Got everything. Took us a minute to do the code.",
     "Pretty quick for beach traffic.",
     "Bag tipped a little. They caught it."},
    {"Still hot and the ice still rattled.",
     "First person to ever find this place on one try.",
     "They shut the gate. You have no idea.",
     "They waited while I found the number on my phone.",
     "Even the napkins were still folded.",
     "Beat the rain by about six seconds.",
     "They saw the dog getting ready and blocked it.",
     "Got here before my bank told me I spent the money."},
};

}  // namespace hotbox

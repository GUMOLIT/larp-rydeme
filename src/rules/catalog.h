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
    {Food::Chicken, {"10 pc. bucket", "Spicy chicken sandwich", "Mashed potatoes", "Coleslaw", "Buttermilk biscuit", "Hot wings", "Sweet tea"}},
    {Food::Latin, {"Ropa vieja", "Vaca frita", "Yuca fries", "Empanadas, three", "Sweet plantains", "Arroz con pollo", "Guava pastry"}},
    {Food::Waffles, {"Pecan waffle", "Hash browns", "Two eggs, scrambled", "Side of bacon", "Waffle, burnt on purpose", "Orange juice", "Black coffee"}},
    {Food::Deli, {"Cuban sandwich", "Turkey club", "Pastrami on rye", "Potato salad", "Dill pickle", "Black and white cookie", "Cafecito"}},
    {Food::Seafood, {"Conch fritters", "Grouper sandwich", "Peel and eat shrimp", "Crab legs", "Gator bites", "Key lime pie", "Hush puppies"}},
    {Food::Ramen, {"Tonkotsu ramen", "Spicy tuna roll", "Edamame", "Pork gyoza", "Miso soup", "Dragon roll", "Green tea"}},
    {Food::Diner, {"All day breakfast", "Patty melt", "Chicken noodle soup", "Grilled cheese", "Slice of cherry pie", "Chocolate shake", "Side of gravy"}},
    {Food::Pizza, {"Pepperoni slice", "Cheese slice, folded", "Garlic knots", "Hawaiian slice, no shame", "Meatball sub", "Side of ranch", "Large cola, light ice"}},
    {Food::Cakes, {"Red velvet cupcake", "Birthday cake, wrong name", "Key lime cupcake", "Box of macarons", "Carrot cake", "Cake pops", "Iced latte"}},
};
inline const Menu& menuOf(Food food) { return kMenus[static_cast<int>(food)]; }

enum class Handoff { LeaveAtDoor, HandItToMe, MeetOutside };
inline bool inPerson(Handoff handoff) { return handoff != Handoff::LeaveAtDoor; }

struct Instruction {
    Handoff handoff;
    const char* text;
};
inline constexpr Instruction kInstructions[] = {
    {Handoff::LeaveAtDoor, "Leave it at my door. Baby asleep, do NOT knock."},
    {Handoff::LeaveAtDoor, "Leave at my door. The gator in the yard is mine."},
    {Handoff::LeaveAtDoor, "Leave it on the step. The HOA is watching."},
    {Handoff::LeaveAtDoor, "Put it by the door and text me. I'm live streaming."},
    {Handoff::LeaveAtDoor, "Leave at my door. If my ex answers, wrong house."},
    {Handoff::LeaveAtDoor, "Please leave it at my door. Thank you, hon!"},
    {Handoff::LeaveAtDoor, "At the door. The dog is friendly. Mostly."},
    {Handoff::LeaveAtDoor, "Leave at my door. Ignore the smell."},
    {Handoff::HandItToMe, "Hand it to me. I'm the one in the bathrobe."},
    {Handoff::HandItToMe, "Hand it to me. Raccoons got the last three."},
    {Handoff::HandItToMe, "Hand it to me, quietly. I'm not telling my wife."},
    {Handoff::HandItToMe, "Hand it to me please. The bell is broken."},
    {Handoff::HandItToMe, "Hand it to me. I will be counting the fries."},
    {Handoff::HandItToMe, "I'm at the door. Honk and I'm calling the cops."},
    {Handoff::MeetOutside, "I'm on the corner. Not like that."},
    {Handoff::MeetOutside, "Meet me on the corner. My car just got towed."},
    {Handoff::MeetOutside, "I'm at the crossing. Look for the hungry one."},
    {Handoff::MeetOutside, "On the corner. My boss thinks I'm at the dentist."},
    {Handoff::MeetOutside, "Waiting on the corner. My ride is an hour late."},
    {Handoff::MeetOutside, "Bring it to the corner. I don't tell apps where I live."},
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

"""Words for the preview, as long as the longest the plugin writes."""

RED, GREY = True, False

BUTTON_WORDS = [
    [("Go online", RED), ("Directions to hotspot", GREY), ("Earnings", GREY), ("Ratings", GREY)],
    [("Earn by Offer", RED), ("Earn by Time", GREY)],
    [("Directions to hotspot", GREY), ("Pause orders", GREY), ("Earnings", GREY), ("Go offline", GREY)],
    [("Resume", RED), ("Remind me at rush hour", GREY), ("Go offline", GREY)],
    [("Accept  0:38", RED), ("Decline", GREY)],
    [("Decline offer", RED), ("Keep offer", GREY)],
    [("Arrived at store", RED), ("Help", GREY)],
    [("Confirm pickup", RED), ("Say you're still waiting", GREY), ("Help", GREY)],
    [("Directions", RED), ("Help", GREY)],
    [("Take photo", RED), ("Message customer", GREY), ("Help", GREY)],
    [("Unassign order", RED), ("Keep order", GREY)],
    [("Keep driving", RED), ("Go offline", GREY)],
    [("Done", RED), ("Remind me at rush hour", GREY)],
    [("Cash out $41.00", RED), ("Last days", GREY), ("Back", GREY)],
    [("Back", GREY)],
    [("Back", GREY)],
    [("Message customer", GREY), ("Take a break after this order", GREY), ("Unassign", GREY), ("Back", GREY)],
    [("Still waiting for the kitchen", GREY), ("Which entrance?", GREY), ("Call", GREY), ("Back", GREY)],
    [("4 8 2 1", GREY), ("4 8 2 7", GREY), ("4 8 9 1", GREY), ("Ask again", GREY)],
    [("Add to route  0:38", RED), ("Decline", GREY)],
    [],
]

SWITCHES_ON = {
    *(f"day_{i}_shown" for i in range(7)), "has_badge", "chat_0_mine", "chat_1_theirs", "chat_2_mine", "chat_3_theirs",
    "needs_photo", "dish_0", "dish_1", "dish_2", "dish_3", "dish_0_packed", "dish_1_packed", "late"}
WIDTHS = {"countdown": 560, "condition": 640, "wait": 400, **{f"day_{i}_bar": 784 - i * 90 for i in range(7)}}

WORDS = {
    "week": "$142.60",
    "busy": "Very Busy",
    "zone": "LEONIDA: Vice City Downtown",
    "headline": "Stay busy with lots of offers",
    "wait": "1 to 2 min",
    "hotspot_words": "Nearest hotspot",
    "hotspot_name": "Pollo Diablo",
    "hotspot_away": "1.2 mi, half the wait",
    "hotspot_line": "Hotspot: Pollo Diablo, 1.2 mi away",
    "by_offer": "$2 to $4 peak pay right now",
    "by_time": "$14.50 per hour + tips",
    "looking": "Looking for offers...",
    "looking_hint": "You can put the phone away. It buzzes when an order comes in.",
    "shift_earned": "$38.25",
    "shift_deliveries": "4",
    "shift_acceptance": "5 of 7",
    "shift_time": "1 hr 12 min",
    "shift_active": "1 hr 2 min",
    "shift_line": "4 deliveries, $38.25 this shift",
    "offer_pay": "$11.75",
    "offer_pay_note": "Guaranteed (incl. tips), may be higher",
    "offer_trip": "2.4 mi  -  by 11:42 PM",
    "offer_badge": "Red Hot priority",
    "offer_store": "Beach Ramen & Sushi",
    "offer_items": "Pickup, 3 items",
    "offer_dropoff": "Meet them on the corner",
    "decline_words": "This is your second decline within an hour. Hotbox takes you off Earn by Time and you go on by offer.",
    "unassign_words": "Your completion rate counts the last 100 orders you accepted. Hotbox drivers must stay at 90% or more.",
    "reminder": "Hotbox will tell you when lunch, dinner and their peak pay begin.",
    "offer_dropoff_title": "2 customer dropoffs",
    "add_on_words": "Saying no doesn't change this order.",
    "names": "Kayleigh U. + Dwayne P.",
    "help_order": "Beach Ramen & Sushi for Kayleigh U.",
    "leave_title": "If you unassign now",
    "leave_words": "Your completion rate goes to 97%. Hotbox drivers must stay at 90% or more.",
    "after_this": "You take a break after this order. No new offers until you resume.",
    "chat_0": "Still waiting for the kitchen. Sorry!",
    "chat_1": "Take your time. I'm not going anywhere.",
    "chat_2": "Which entrance is it?",
    "chat_3": "The front door. Big flat thing with a handle.",
    "pin_words": "Kayleigh U. told you four digits as you handed over the order. Which ones?",
    "meeting_title": "Waiting for Kayleigh U.",
    "meeting_words": "If nobody comes, support sorts it out with you.",
    "acceptance_after": "86%",
    "completion_after": "97%",
    "deadline": "Late by 1 min",
    "away": "1.2 mi away",
    "store_name": "Beach Ramen & Sushi",
    "store_place": "Ocean Drive & 5th Street",
    "door_place": "Washington Avenue & 14th Street",
    "customer": "Kayleigh U.",
    "item_count": "3 items",
    "store_tip": "The bag waits on the table outside. Keep it upright on the way: bumps cost you stars.",
    "dish_0": "1x  Spicy chicken sandwich",
    "dish_1": "2x  10 pc. bucket",
    "dish_2": "1x  Waffle, burnt on purpose",
    "dish_3": "1x  Large cola, light ice",
    "kitchen": "Still being prepared",
    "handoff": "Meet them on the corner",
    "note": "Bring it to the corner. I don't tell apps where I live.",
    "photo_hint": "Show the bag where you left it",
    "paid_total": "$14.50",
    "paid_time": "Delivered 2 min early",
    "paid_base_words": "Base, 21 min x $14.50/hr",
    "paid_base": "$4.50",
    "paid_peak_words": "Peak, 21 min x $2.50/hr",
    "paid_peak": "$2.50",
    "paid_tip": "$7.50",
    "stars": "5 out of 5",
    "review": "Fast, polite, did not run over my mailbox.",
    "deposit": "$38 is in your wallet. $0.25 stays in the app.",
    "balance": "$42.60",
    "all_time": "$1,204.75",
    "lifetime": "132",
    "fast_pay": "Get your balance now for $1.99, once a day. Free when you go offline.",
    **{f"day_{i}": name for i, name in enumerate(["Today", "Wed", "Tue", "Mon", "Sun", "Sat", "Fri"])},
    **{f"day_{i}_work": "12 orders, 1 hr 12 min" for i in range(7)},
    **{f"day_{i}_pay": "$1,142.60" for i in range(7)},
    "last_tip": "Kayleigh U. added $6.00 to their tip after the delivery.",
    "tier": "Red Hot driver",
    "tier_hint": "Red Hot needs 97% completion",
    "rating": "4.92",
    "acceptance": "86%",
    "completion": "98%",
    "on_time": "95%",
}


def has_map(page):
    return page in ("home", "looking", "offer", "add_on", "to_store", "to_customer")


def along(points, part):
    """The place at PART of the way through POINTS."""
    at = part * (len(points) - 1)
    i = min(int(at), len(points) - 2)
    (x, y), (u, v) = points[i], points[i + 1]
    return x + (u - x) * (at - i), y + (v - y) * (at - i)


def spot(page, name):
    """Where something stands on the preview's map; None hides it."""
    kind, _, index = name.rpartition("_")
    first, second = [(150, 330), (300, 340), (330, 250), (430, 240)], [(430, 240), (560, 230), (590, 130), (700, 120)]
    streets = [[(0, 340), (864, 330)], [(330, 0), (330, 560)], [(0, 60), (590, 130), (864, 420)], [(600, 0), (560, 230), (430, 560)]]
    shows = {
        "offer": ("driver", "store", "door", "to_store", "to_door"), "add_on": ("driver", "store", "door", "second_door", "to_store", "to_door"),
        "to_store": ("driver", "store", "to_store"), "to_customer": ("driver", "door", "to_door"),
    }.get(page, ("driver", "hotspot", "to_store"))
    if kind == "street":
        return along(streets[int(index) // 40], int(index) % 40 / 39)
    if kind in shows and kind != "hotspot":
        return along(first if kind == "to_store" else second, int(index) / 59)
    if kind == "hotspot" and "hotspot" in shows:
        return [(430, 240), (640, 300), (740, 420), (90, 420)][int(index)]
    places = {"driver": second[0] if page == "to_customer" else first[0], "store": first[-1], "door": second[-1], "second_door": (780, 260)}
    return places[name] if name in shows else None

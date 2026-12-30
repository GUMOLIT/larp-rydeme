"""Words for the preview, as long as the longest the plugin writes."""

PINK, GREY = True, False

BUTTON_WORDS = [
    [("Go online", PINK), ("Directions to busy area", GREY), ("Earnings", GREY), ("Ratings", GREY)],
    [("Standard", PINK), ("Premium", GREY)],
    [("Directions to busy area", GREY), ("Pause requests", GREY), ("Earnings", GREY), ("Go offline", GREY)],
    [("Resume", PINK), ("Stop rush hour reminders", GREY), ("Go offline", GREY)],
    [("Accept  0:38", PINK), ("Decline", GREY)],
    [("Decline ride", PINK), ("Keep request", GREY)],
    [("Directions", PINK), ("Message", GREY), ("Help", GREY)],
    [("Say you're here", PINK), ("Message", GREY), ("Help", GREY)],
    [("Directions", PINK), ("Help", GREY)],
    [("Cancel ride", PINK), ("Keep ride", GREY)],
    [("Keep driving", PINK), ("Go offline", GREY)],
    [("Done", PINK), ("Stop rush hour reminders", GREY)],
    [("Cash out $1,141", PINK), ("Last days", GREY), ("Back", GREY)],
    [("Back", GREY)],
    [("Back", GREY)],
    [("Message", GREY), ("Take a break after this ride", GREY), ("Cancel ride", GREY), ("Back", GREY)],
    [("On my way", GREY), ("Where are you?", GREY), ("Call", GREY), ("Back", GREY)],
    [],
]

SWITCHES_ON = {*(f"day_{i}_shown" for i in range(7)), "has_badge", "chat_0_mine", "chat_1_theirs", "chat_2_mine", "chat_3_theirs", "waits"}
WIDTHS = {"countdown": 640, "wait": 400, "comfort_bar": 640, **{f"day_{i}_bar": 784 - i * 90 for i in range(7)}}

WORDS = {
    "week": "$1,142.60",
    "busy": "Very busy",
    "zone": "Washington Avenue & 14th Street",
    "headline": "Everybody needs a ride right now",
    "wait": "About 40 sec",
    "surge": "Surge +50%",
    "area_words": "You're in a busy area",
    "area_name": "Pollo Diablo",
    "area_away": "1.2 mi, +20% surge",
    "area_line": "Busy area: half the wait, +20%",
    "standard_line": "Surge +50% right now",
    "premium_line": "Premium: Unlocks after 5 more trips",
    "looking": "Finding rides...",
    "looking_hint": "You can put the phone away. It buzzes when someone needs a ride.",
    "shift_earned": "$138.25",
    "shift_trips": "14",
    "shift_accepted": "15 of 17",
    "shift_time": "1 hr 12 min",
    "shift_active": "1 hr 2 min",
    "shift_line": "14 trips, $138.25 this shift",
    "reminder": "RydeMe will tell you when a rush hour begins.",
    "request_badge": "Diamond priority",
    "request_pay": "$27.75",
    "passenger": "Kayleigh U.",
    "passenger_rating": "4.74 stars",
    "request_note": "Standard Ryde, surge +50% included",
    "request_pickup": "0.8 mi away",
    "request_pickup_place": "Washington Avenue & 14th Street",
    "request_dropoff": "2.4 mi trip, 13 min",
    "request_dropoff_place": "1234 Washington Avenue",
    "decline_words": "Your acceptance rate counts your last 100 requests. The request keeps running while you think.",
    "acceptance_after": "86%",
    "cancel_words": "Your passenger gets out right here and gives you one star. Your completion rate goes to 97%.",
    "completion_after": "97%",
    "after_this": "You take a break after this ride. No new requests until you resume.",
    "deadline": "Pick up by 11:42 PM",
    "away": "1.2 mi away",
    "place": "Washington Avenue & 14th",
    "place_hint": "They walk to your car from the front door",
    "chat_last": "\"I'm at the corner by the palm tree, the pink bag is me.\"",
    "chat_0": "Where are you exactly?",
    "chat_1": "Right at the corner, by the palm tree.",
    "chat_2": "I'm at the pickup.",
    "chat_3": "Okay, I see you. Coming!",
    "meeting_title": "Waiting for Kayleigh U.",
    "meeting_words": "If nobody comes, you are paid for the wait.",
    "trip_fare": "$27.75",
    "trip_miles": "2.4 mi",
    "comfort": "Relaxed",
    "said": "Kayleigh U.: Is this the way? My phone says we should have turned left back there.",
    "paid_title": "Trip complete!",
    "paid_total": "$34.50",
    "paid_line": "Kayleigh U., 2.4 mi",
    "paid_fare_words": "Fare",
    "paid_surge_words": "Surge +50%",
    "paid_fare": "$18.50",
    "paid_surge": "$9.25",
    "paid_tip": "$6.75",
    "stars": "5 stars",
    "review": "\"Jumped out in the middle of nowhere. Best decision today.\"",
    "deposit": "$138 is yours to spend. $0.25 stays in the app until next time.",
    "balance": "$1,142.60",
    "all_time": "$12,204.75",
    "lifetime": "1132",
    "instant_pay": "Used today. Come back tomorrow, or go offline to be paid free of charge.",
    **{f"day_{i}": name for i, name in enumerate(["Today", "Wed", "Tue", "Mon", "Sun", "Sat", "Fri"])},
    **{f"day_{i}_work": "12 trips, 1 hr 12 min" for i in range(7)},
    **{f"day_{i}_pay": "$1,142.60" for i in range(7)},
    "last_tip": "Kayleigh U. added a $6.00 tip after the trip.",
    "tier": "Diamond driver",
    "tier_hint": "Diamond needs 95% completion",
    "rating": "4.92",
    "acceptance": "86%",
    "completion": "98%",
}


def has_map(page):
    return page in ("home", "looking", "request", "to_pickup", "on_trip")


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
        "request": ("driver", "pickup", "dropoff", "to_pickup", "to_dropoff"),
        "to_pickup": ("driver", "pickup", "to_pickup"), "on_trip": ("driver", "dropoff", "to_dropoff"),
    }.get(page, ("driver", "area", "to_pickup"))
    if kind == "street":
        return along(streets[int(index) // 40], int(index) % 40 / 39)
    if kind == "area":
        return [(430, 240), (640, 300), (740, 420), (90, 420)][int(index)] if "area" in shows else None
    if index.isdigit():
        return along(first if kind == "to_pickup" else second, int(index) / 59) if kind in shows else None
    places = {"driver": second[0] if page == "on_trip" else first[0], "pickup": first[-1], "dropoff": second[-1]}
    return places[name] if name in shows else None

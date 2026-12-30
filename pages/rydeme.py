"""The RydeMe driver app's pages, in the order of `rydeme::Page` in src/rules/steps.h, with the splash last."""

from art import *

BUTTONS = 4
MAP_TOP = 500  # of the sheet over the map
DAYS = 7  # that the record keeps
BUTTON_HEIGHT, BUTTON_GAP = 112, 4
DRAWER_HEAD, DRAWER_FOOT = 52, 28  # above and below its buttons
CHOICE_HEIGHT = 664


BUTTONS_ON = {
    "home": 4, "choose_product": 2, "looking": 4, "paused": 3, "request": 2, "confirm_decline": 2, "to_pickup": 3, "at_pickup": 3,
    "on_trip": 2, "confirm_cancel": 2, "paid": 2, "ended": 2, "earnings": 3, "ratings": 1, "history": 1, "help_page": 4, "messages": 4,
    "splash": 1,
}


def drawer_top(count):
    """How far up the drawer comes with COUNT buttons in it."""
    return HEIGHT - DRAWER_FOOT - count * BUTTON_HEIGHT - (count - 1) * BUTTON_GAP - DRAWER_HEAD


def map_page(*words):
    chip = [
        rect(MARGIN, 40, 320, 120, NIGHT, 60),
        text(MARGIN, 50, 320, slot="week", size=44, bold=True, align="CENTER"),
        text(MARGIN, 102, 320, "This week", size=32, color=SOFT, align="CENTER"),
    ]
    busy = [
        rect(WIDTH - MARGIN - 280, 60, 280, 76, PINK, 38),
        text(WIDTH - MARGIN - 280, 70, 280, slot="busy", size=40, color=NIGHT, bold=True, align="CENTER"),
    ]
    return [*chip, *busy, *sheet(MAP_TOP), *words]


def home():
    top, half = MAP_TOP, INNER // 2
    return map_page(
        text(MARGIN, top + 24, INNER, slot="zone", size=40, color=SOFT),
        text(MARGIN, top + 74, INNER, slot="headline", size=56, bold=True, lines=2),
        card(top + 250, 190),
        text(MARGIN + 28, top + 268, half - 40, "Avg. wait", size=36, color=SOFT),
        text(MARGIN + 28, top + 318, half - 40, slot="wait", size=44, bold=True),
        text(MARGIN + 28, top + 378, half - 40, slot="surge", size=36, color=PINK),
        text(MARGIN + half, top + 268, half - 20, slot="area_words", size=36, color=SOFT),
        text(MARGIN + half, top + 318, half - 20, slot="area_name", size=44, bold=True),
        text(MARGIN + half, top + 378, half - 20, slot="area_away", size=36, color=SOFT),
    )


def choose_product():
    return paper("What do you drive?")  # and the cards of `choices`


def looking():
    top = MAP_TOP
    return map_page(
        text(MARGIN, top + 24, INNER, slot="looking", size=56, bold=True),
        text(MARGIN, top + 100, INNER, slot="looking_hint", size=40, color=SOFT, lines=2),
        text(MARGIN, top + 214, INNER, slot="area_line", size=40, bold=True, color=PINK),
        divider(top + 284),
        *stat(MARGIN, top + 304, 261, "shift_earned", "This shift"),
        *stat(MARGIN + 261, top + 304, 261, "shift_trips", "Trips"),
        *stat(MARGIN + 522, top + 304, 261, "shift_accepted", "Accepted"),
    )


def paused():
    return [
        *paper("Paused"),
        text(MARGIN, 200, INNER, "You won't get requests until you resume.", size=44, color=SOFT, lines=2),
        card(380, 180),
        *stat(MARGIN, 410, 261, "shift_earned", "This shift"),
        *stat(MARGIN + 261, 410, 261, "shift_trips", "Trips"),
        *stat(MARGIN + 522, 410, 261, "shift_accepted", "Accepted"),
        text(MARGIN, 610, INNER, slot="reminder", size=44, color=SOFT, lines=2),
    ]


def request():
    top = MAP_TOP
    return [
        *sheet(top),
        meter(MARGIN, top + 34, INNER, 12, PINK, "countdown"),
        rect(MARGIN + 404, top - 48, 380, 72, WHITE, 36, when="has_badge"),
        text(MARGIN + 404, top - 38, 380, slot="request_badge", size=40, bold=True, color=NIGHT, align="CENTER", when="has_badge"),
        text(MARGIN, top + 62, 470, slot="request_pay", size=104, bold=True),
        text(MARGIN + 480, top + 76, INNER - 480, slot="passenger", size=44, bold=True, align="RIGHT"),
        text(MARGIN + 480, top + 134, INNER - 480, slot="passenger_rating", size=40, color=SOFT, align="RIGHT"),
        text(MARGIN, top + 200, INNER, slot="request_note", size=40, color=PINK, bold=True),
        divider(top + 270),
        *ends(top + 316, 180),
        text(MARGIN + 60, top + 296, INNER - 60, slot="request_pickup", size=48, bold=True),
        text(MARGIN + 60, top + 360, INNER - 60, slot="request_pickup_place", size=40, color=SOFT),
        text(MARGIN + 60, top + 476, INNER - 60, slot="request_dropoff", size=48, bold=True),
        text(MARGIN + 60, top + 540, INNER - 60, slot="request_dropoff_place", size=40, color=SOFT),
    ]


def confirm(title, words, slot):
    return [
        *paper(title),
        text(MARGIN, 210, INNER, slot=words, size=44, color=SOFT, lines=4),
        card(560, 200),
        text(MARGIN, 584, INNER, slot=slot, size=72, bold=True, align="CENTER"),
        text(MARGIN, 682, INNER, "after this", size=36, color=SOFT, align="CENTER"),
    ]


def confirm_decline():
    return confirm("Decline this ride?", "decline_words", "acceptance_after")


def on_the_way(title):
    top = 420
    return [
        *sheet(top),
        *two_colors("late", RED, SOFT, MARGIN, top + 36, 480, slot="deadline", size=40, bold=True),
        text(MARGIN + 480, top + 36, INNER - 480, slot="away", size=40, color=SOFT, align="RIGHT"),
        text(MARGIN, top + 96, INNER, title, size=40, color=PINK, bold=True),
        text(MARGIN, top + 146, INNER, slot="place", size=52, bold=True),
        text(MARGIN, top + 220, INNER, slot="place_hint", size=40, color=SOFT),
        divider(top + 290),
    ]


def to_pickup():
    top = 420
    return [
        *on_the_way("Pickup"),
        text(MARGIN, top + 314, 500, slot="passenger", size=60, bold=True),
        text(MARGIN + 500, top + 326, INNER - 500, slot="passenger_rating", size=44, color=SOFT, align="RIGHT"),
        card(top + 420, 200),
        text(MARGIN + 28, top + 440, INNER - 56, slot="chat_last", size=40, color=SOFT, lines=3),
    ]


def at_pickup():
    return [
        *paper("At the pickup"),
        text(MARGIN, 180, INNER, slot="place", size=44, color=SOFT),
        card(290, 420),
        picture(352, 330, 160, "APP_ICON_TAXI"),
        text(MARGIN + 28, 510, INNER - 56, slot="passenger", size=64, bold=True, align="CENTER"),
        text(MARGIN + 28, 604, INNER - 56, slot="passenger_rating", size=44, color=SOFT, align="CENTER"),
        text(MARGIN, 760, INNER, slot="meeting_title", size=52, bold=True, align="CENTER"),
        text(MARGIN, 840, INNER, slot="meeting_words", size=44, color=SOFT, align="CENTER", lines=3),
        meter(MARGIN + 60, 1040, INNER - 120, 16, PINK, "wait", when="waits"),
    ]


def on_trip():
    top = 420
    return [
        *on_the_way("Drop-off"),
        *stat(MARGIN, top + 312, 391, "trip_fare", "Fare"),
        *stat(MARGIN + 391, top + 312, 391, "trip_miles", "Trip"),
        divider(top + 440),
        text(MARGIN, top + 464, 400, "Comfort", size=40, color=SOFT),
        text(MARGIN + 400, top + 464, INNER - 400, slot="comfort", size=40, bold=True, align="RIGHT"),
        meter(MARGIN, top + 526, INNER, 16, GREEN, "comfort_bar", color_if=("shaken", RED, GREEN)),
        card(top + 562, 180),
        text(MARGIN + 28, top + 576, INNER - 56, slot="said", size=44, lines=3),
    ]


def confirm_cancel():
    return confirm("Cancel this ride?", "cancel_words", "completion_after")


def paid():
    return [
        *paper(slot="paid_title"),
        rect(0, BAR_HEIGHT, WIDTH, 560 - BAR_HEIGHT, PINK),
        text(MARGIN, 200, INNER, slot="paid_total", size=156, bold=True, color=NIGHT, align="CENTER"),
        text(MARGIN, 420, INNER, slot="paid_line", size=44, color=NIGHT, align="CENTER"),
        *money_row(600, None, "paid_fare", words_slot="paid_fare_words"),
        *money_row(672, None, "paid_surge", words_slot="paid_surge_words"),
        *money_row(744, "Tip", "paid_tip"),
        divider(824),
        text(MARGIN, 854, INNER, slot="stars", size=64, bold=True, align="CENTER"),
        text(MARGIN, 944, INNER, slot="review", size=44, color=SOFT, align="CENTER", lines=2),
        text(MARGIN, 1100, INNER, slot="shift_line", size=40, color=SOFT, align="CENTER"),
    ]


def ended():
    return [
        *paper("Shift summary"),
        text(MARGIN, 170, INNER, slot="shift_earned", size=156, bold=True, align="CENTER"),
        text(MARGIN, 370, INNER, "earned this shift", size=44, color=SOFT, align="CENTER"),
        card(460, 330),
        *money_row(480, "Time online", "shift_time"),
        *money_row(556, "Active time", "shift_active"),
        *money_row(632, "Trips", "shift_trips"),
        *money_row(708, "Accepted", "shift_accepted"),
        text(MARGIN + 28, 830, INNER - 56, slot="deposit", size=44, lines=3),
        text(MARGIN, 1030, INNER, slot="reminder", size=40, color=SOFT, lines=2),
    ]


def earnings():
    return [
        *paper("Earnings"),
        text(MARGIN, 220, INNER, slot="week", size=130, bold=True),
        text(MARGIN, 390, INNER, "This week", size=44, color=SOFT),
        card(490, 330),
        *money_row(520, "Balance", "balance", bold=True),
        *money_row(620, "All time", "all_time"),
        *money_row(720, "Lifetime trips", "lifetime"),
        text(MARGIN + 28, 862, INNER - 56, "Instant Pay", size=48, bold=True, color=PINK),
        text(MARGIN + 28, 926, INNER - 56, slot="instant_pay", size=40, color=SOFT, lines=3),
    ]


def ratings():
    def rate(y, words, slot, hint):
        return [
            text(MARGIN + 28, y, 480, words, size=48, bold=True),
            text(MARGIN + 28, y + 62, 560, hint, size=34, color=SOFT),
            text(MARGIN + 480, y + 10, INNER - 508, slot=slot, size=60, bold=True, align="RIGHT"),
        ]

    return [
        *paper("Ratings"),
        rect(MARGIN, 200, INNER, 150, PINK, 24, color_if=("at_risk", RED, PINK)),
        text(MARGIN + 28, 214, INNER - 56, slot="tier", size=56, bold=True, color=NIGHT),
        text(MARGIN + 28, 288, INNER - 56, slot="tier_hint", size=36, color=NIGHT),
        *rate(410, "Your rating", "rating", "Last 100 trips, minimum 4.2"),
        divider(540),
        *rate(570, "Acceptance rate", "acceptance", "Last 100 requests, no minimum"),
        divider(700),
        *rate(730, "Completion rate", "completion", "Last 100 rides, minimum 80%"),
        divider(860),
        *rate(890, "Trips", "lifetime", "Lifetime"),
        divider(1020),
        text(MARGIN + 28, 1050, INNER - 56, slot="premium_line", size=40, color=PINK, bold=True),
    ]


def history():
    rows = []
    for i in range(DAYS):
        y, when = 210 + i * 130, f"day_{i}_shown"
        rows += [
            text(MARGIN, y, 200, slot=f"day_{i}", size=44, bold=True, when=when),
            text(MARGIN + 210, y + 4, 360, slot=f"day_{i}_work", size=36, color=SOFT, when=when),
            text(MARGIN + 570, y, INNER - 570, slot=f"day_{i}_pay", size=44, bold=True, align="RIGHT", when=when),
            meter(MARGIN, y + 66, INNER, 16, PINK, f"day_{i}_bar", when=when),
        ]
    return [
        *paper("Last days"),
        *rows,
        text(MARGIN, 1150, INNER, slot="last_tip", size=44, color=SOFT, lines=2),
    ]


def help_page():
    return [
        *paper("Help"),
        text(MARGIN, 180, INNER, slot="passenger", size=52, bold=True),
        text(MARGIN, 250, INNER, slot="place", size=44, color=SOFT),
        card(350, 330),
        text(MARGIN + 28, 374, INNER - 56, "If you cancel now", size=44, bold=True),
        text(MARGIN + 28, 440, INNER - 56, slot="cancel_words", size=40, color=SOFT, lines=4),
        text(MARGIN, 730, INNER, slot="after_this", size=40, color=SOFT, lines=2),
    ]


def messages():
    bubbles = []
    for i in range(4):
        y, mine, theirs = 190 + i * 190, f"chat_{i}_mine", f"chat_{i}_theirs"
        bubbles += [
            rect(MARGIN + 160, y, INNER - 160, 170, PINK, 36, when=mine),
            text(MARGIN + 190, y + 20, INNER - 220, slot=f"chat_{i}", size=44, color=NIGHT, lines=2, when=mine),
            rect(MARGIN, y, INNER - 160, 170, CARD, 36, when=theirs),
            text(MARGIN + 30, y + 20, INNER - 220, slot=f"chat_{i}", size=44, lines=2, when=theirs),
        ]
    return [
        *paper(slot="passenger"),
        *bubbles,
        text(MARGIN, 210, INNER, "Nothing yet. A short message goes a long way.", size=44, color=SOFT, lines=2, when="chat_empty"),
    ]


def splash():
    return [
        rect(0, 0, WIDTH, HEIGHT, NIGHT),
        picture(0, 0, WIDTH, "TAXIAPP_BG_SPLASH", height=HEIGHT),
        styled(20, 20, WIDTH - 40, HEIGHT - 40, OUTLINE),
        picture(252, 480, 360, "APP_ICON_TAXI"),
        text(MARGIN, 880, INNER, "RydeMe", size=128, bold=True, align="CENTER"),
        text(MARGIN, 1050, INNER, "Driver", size=52, color=PINK, align="CENTER"),
    ]


PAGES = [
    home, choose_product, looking, paused, request, confirm_decline, to_pickup, at_pickup, on_trip, confirm_cancel,
    paid, ended, earnings, ratings, history, help_page, messages, splash,
]


def pressable(index, name, shown, height, *looks):
    """What the thumb can stand on and press: the plugin hears BUTTON_<index>. The pink ring marks the one it stands on."""
    enabled = [
        link(f"BehaviorSet.Behaviors.{behavior}.Enabled", names.use(names.switches, shown))
        for behavior in ("focusable", "focus", "selectable")
    ]
    event = [node("EventChannel", text="CELLPHONE"), node("HashParameter", text=f"LARPRYDEME_BUTTON_{index}")]
    focused = node(
        "Item",
        node("MemberPath", node("PathType", text="PATH_LOCAL"), node("Path", text="Visible")),
        node("BindingSetup", node("PathType", text="PATH_LOCAL"), node("Path", text="^.^.BehaviorSet.Behaviors.focusable.Focused")),
    )
    ring = rect(0, 0, INNER, height, WHITE, 24, alpha=0, edge=(PINK, 4), visible=focused)
    return node(
        "Item",
        layout(0, 0, INNER, height),
        node(
            "BehaviorSet",
            node(
                "Behaviors",
                node("Item", node("Name", text="focusable"), type="uiScreenFocusableBehavior"),
                node("Item", node("Name", text="focus"), *event, type="uiFocusedScriptEventBehavior"),
                node(
                    "Item",
                    node("Name", text="selectable"),
                    node("ScriptEventOp", *event),
                    node("HintText", text="IB_SELECT"),
                    node("HintVisible", value="bool:false"),
                    node("Message", text="rage__fwuiInputMessageAccept"),
                    type="uiScreenSelectableBehavior",
                ),
            ),
        ),
        links(shown_if(shown), *enabled),
        node("Name", text=name),
        node("Children", *looks, ring),
        type="rage__fwuiPanel",
    )


def column(name, shown, focus, gap, place, *items):
    """Pressable things under each other. FOCUS moves the thumb to the first."""
    names.use(names.numbers, focus)
    return node(
        "Item",
        place,
        node(
            "BehaviorSet",
            node(
                "Behaviors",
                node(
                    "Item",
                    node("Name", text="navigable"),
                    node("NavData", node("Flags", text="NAV_FLAGS_WRAPPING_Y")),
                    type="uiScreenNavigationBehavior",
                ),
                node("Item", node("Name", text="setFocus"), type="uiSetFocusOnNavigableBehavior"),
            ),
        ),
        links(
            shown_if(shown),
            link("BehaviorSet.Behaviors.navigable.Enabled", names.use(names.switches, shown)),
            link("BehaviorSet.Behaviors.setFocus.FocusIndex", focus),
        ),
        node("SpecializedLayoutParams", number("padding", gap), type="rage__StackPanelParams"),
        node("Name", text=name),
        node("Children", *items),
        type="rage__fwuiStackPanel",
    )


def choices():
    """The cars to choose from. The cards are pressed themselves and measured as on the app's own page."""

    def choice(index, title, words, slot, texture, icon):
        width = INNER - 16
        return pressable(
            index, f"BTN_RydeMe_Choice_{index}", "choices", CHOICE_HEIGHT,
            rect(8, 8, width, CHOICE_HEIGHT - 16, CARD, 16),
            masked(
                8, 8, width, CHOICE_HEIGHT - 16, 24,
                picture(0, 0, width, texture, height=width // 2),
                picture(32, 412, 64, icon),
                text(112, 412, width - 144, title, size=48, bold=True),
                styled(0, 504, width, 2, LINE),
                text(32, 522, width - 64, words, size=40, color=SOFT),
                text(32, 580, width - 64, slot=slot, size=40, bold=True, color=PINK),
            ),
        )

    return column(
        "STACK_RydeMe_Choices", "choices", "choice_focus", 8, layout(MARGIN, BAR_HEIGHT + 16, INNER, 2 * CHOICE_HEIGHT + 8),
        choice(0, "Standard Ryde", "Any car with a free seat.", "standard_line", "TAXIAPP_VEHICLE_PREVIEW_STANDARD", "BLIP_TAXI"),
        choice(1, "Premium Ryde", "70% higher fares and better tips.", "premium_line", "TAXIAPP_VEHICLE_PREVIEW_PREMIUM", "BLIP_TAXI_PREMIUM"),
    )


def drawer():
    """The buttons, on a sheet that comes up from the bottom as far as they need."""

    def button(index):
        pink = f"button_{index}_pink"
        return pressable(
            index, f"BTN_RydeMe_{index}", f"button_{index}_shown", BUTTON_HEIGHT,
            rect(8, 8, INNER - 16, BUTTON_HEIGHT - 16, NIGHT, 16, color_if=(pink, PINK, NIGHT)),
            text(40, 26, INNER - 80, slot=f"button_{index}", size=48, bold=True, color_if=(pink, NIGHT, INK)),
        )

    def across(vertical, *sizes):
        return node(
            "LayoutParams",
            *sizes,
            node("widthContentMode", text="CONTENT_MODE_AUTO"),
            node("heightContentMode", text="CONTENT_MODE_AUTO"),
            node("horizontalAlignment", text="HALIGN_STRETCH"),
            node("verticalAlignment", text=vertical),
        )

    behind = rect(0, 0, WIDTH, HEIGHT, CARD, 40, place=across("VALIGN_STRETCH", number("bottomMargin", -40)))  # its lower corners are off the page
    place = across("VALIGN_TOP", number("leftMargin", MARGIN), number("topMargin", DRAWER_HEAD), number("rightMargin", MARGIN), number("bottomMargin", DRAWER_FOOT))
    return node(
        "Item",
        across("VALIGN_BOTTOM"),
        links(shown_if("drawer")),
        node("Name", text="PAN_RydeMe_Drawer"),
        node(
            "Children",
            behind,
            rect((WIDTH - 296) // 2, 24, 296, 8, SOFT, 4),
            column("STACK_RydeMe_Buttons", "drawer", "focus", BUTTON_GAP, place, *(button(i) for i in range(BUTTONS))),
        ),
        type="rage__fwuiPanel",
    )


def screen():
    """The one screen of the app. Back is a flow link: the script event EXIT would close the whole phone."""
    stretch = node(
        "LayoutParams",
        node("widthContentMode", text="CONTENT_MODE_AUTO"),
        node("heightContentMode", text="CONTENT_MODE_AUTO"),
        node("horizontalAlignment", text="HALIGN_STRETCH"),
        node("verticalAlignment", text="VALIGN_STRETCH"),
    )

    def back(name, switch, operation):
        names.use(names.switches, switch)
        return node(
            "Item",
            node("Name", text=name),
            operation,
            node("HintText", text="IB_BACK"),
            node("HintVisible", value="bool:false"),
            node("Message", text="rage__fwuiInputMessageBack"),
            type="uiScreenHotkeyBehavior",
        )

    inside = node("ScriptEventOp", node("EventChannel", text="CELLPHONE"), node("HashParameter", text="LARPRYDEME_BACK"))
    outside = node("FlowOp", node("Link", text="exit_app"))
    return node(
        "UIScreen",
        stretch,
        node(
            "BehaviorSet",
            node("Behaviors", back("back_inside", "back_inside", inside), back("back_outside", "back_outside", outside)),
        ),
        links(
            link("BehaviorSet.Behaviors.back_inside.Enabled", "back_inside"),
            link("BehaviorSet.Behaviors.back_outside.Enabled", "back_outside"),
        ),
        node("Name", text="SCRN_App_RydeMe"),
        node("Children", live_map(), *(page(i, make.__name__, *make()) for i, make in enumerate(PAGES)), choices(), drawer()),
        node("InputContextType", text="PHONE"),
        node("Screen", node("ID", text="phone_app_rydeme_main")),
    )

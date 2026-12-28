"""The Hotbox app's pages, in the order of `hotbox::Page` in src/rules/steps.h, with the splash last."""

from art import *

BUTTONS = 4
MAP_TOP = 500  # of the white sheet over the map
DAYS = 7  # that the record keeps
BUTTON_HEIGHT, BUTTON_GAP, BUTTON_FLOOR = 112, 20, 60


BUTTONS_ON = {
    "home": 4, "choose_mode": 2, "looking": 4, "paused": 3, "offer": 2, "confirm_decline": 2, "to_store": 2, "at_store": 3,
    "to_customer": 2, "at_customer": 3, "confirm_unassign": 2, "paid": 2, "ended": 2, "earnings": 3, "ratings": 1, "history": 1,
    "help_page": 4, "messages": 4, "pin_code": 4, "add_on": 2, "splash": 1,
}


def button_area(count):
    """Where the buttons begin when a page shows COUNT of them."""
    return HEIGHT - BUTTON_FLOOR - count * BUTTON_HEIGHT - (count - 1) * BUTTON_GAP


def week_chip():
    return [
        rect(MARGIN, 40, 320, 120, LINE, 60),
        rect(MARGIN + 2, 40, 316, 116, WHITE, 58),
        text(MARGIN, 50, 320, slot="week", size=44, bold=True, align="CENTER"),
        text(MARGIN, 102, 320, "This week", size=32, color=SOFT, align="CENTER"),
    ]


def busy_pill(x, y, slot="busy"):
    return [
        rect(x, y, 260, 76, RED, 38, color_if=("very_busy", DARK_RED, RED)),
        text(x, y + 10, 260, slot=slot, size=40, color=LIGHT_INK, bold=True, align="CENTER"),
    ]


def map_page(*words):
    return [*week_chip(), *busy_pill(WIDTH - MARGIN - 260, 60), *sheet(MAP_TOP), *words]


def home():
    top, half = MAP_TOP, INNER // 2
    return map_page(
        text(MARGIN, top + 24, INNER, slot="zone", size=40, color=SOFT),
        text(MARGIN, top + 74, INNER, slot="headline", size=56, bold=True, lines=2),
        card(top + 250, 190),
        text(MARGIN + 28, top + 268, half - 40, "Avg. offer wait", size=36, color=SOFT),
        text(MARGIN + 28, top + 318, half - 40, slot="wait", size=44, bold=True),
        text(MARGIN + half, top + 268, half - 20, slot="hotspot_words", size=36, color=SOFT),
        text(MARGIN + half, top + 318, half - 20, slot="hotspot_name", size=44, bold=True),
        text(MARGIN + half, top + 378, half - 20, slot="hotspot_away", size=36, color=SOFT),
    )


def choose_mode():
    def option(y, title, words, slot):
        return [
            card(y, 320),
            text(MARGIN + 32, y + 28, INNER - 64, title, size=52, bold=True),
            text(MARGIN + 32, y + 104, INNER - 64, words, size=40, color=SOFT, lines=2),
            text(MARGIN + 32, y + 236, INNER - 64, slot=slot, size=44, bold=True, color=GREEN),
        ]

    return [
        *paper("Choose how to earn"),
        *option(300, "Earn by Offer", "See what each offer pays, and choose the ones you want.", "by_offer"),
        *option(660, "Earn by Time", "An hourly rate while you deliver, plus all tips. One decline an hour.", "by_time"),
    ]


def looking():
    top = MAP_TOP
    return map_page(
        text(MARGIN, top + 24, INNER, slot="looking", size=56, bold=True),
        text(MARGIN, top + 100, INNER, slot="looking_hint", size=40, color=SOFT, lines=2),
        text(MARGIN, top + 214, INNER, slot="hotspot_line", size=40, bold=True),
        divider(top + 284),
        *stat(MARGIN, top + 304, 261, "shift_earned", "This shift"),
        *stat(MARGIN + 261, top + 304, 261, "shift_deliveries", "Deliveries"),
        *stat(MARGIN + 522, top + 304, 261, "shift_acceptance", "Accepted"),
    )


def paused():
    return [
        *paper("Paused"),
        text(MARGIN, 200, INNER, "You won't get offers until you resume.", size=44, color=SOFT, lines=2),
        card(380, 180),
        *stat(MARGIN, 410, 261, "shift_earned", "This shift"),
        *stat(MARGIN + 261, 410, 261, "shift_deliveries", "Deliveries"),
        *stat(MARGIN + 522, 410, 261, "shift_acceptance", "Accepted"),
        text(MARGIN, 610, INNER, slot="reminder", size=44, color=SOFT, lines=2),
    ]


def offer():
    top = MAP_TOP
    return [
        *sheet(top),
        meter(MARGIN, top + 34, INNER, 12, RED, "countdown"),
        rect(MARGIN + 404, top - 44, 380, 72, INK, 36, when="has_badge"),
        text(MARGIN + 404, top - 34, 380, slot="offer_badge", size=40, bold=True, color=LIGHT_INK, align="CENTER", when="has_badge"),
        text(MARGIN, top + 62, INNER, slot="offer_pay", size=104, bold=True),
        text(MARGIN, top + 196, INNER, slot="offer_pay_note", size=40, color=SOFT),
        text(MARGIN, top + 254, INNER, slot="offer_trip", size=44, bold=True),
        divider(top + 330),
        text(MARGIN + 60, top + 354, INNER - 60, slot="offer_store", size=48, bold=True),
        text(MARGIN + 60, top + 418, INNER - 60, slot="offer_items", size=40, color=SOFT),
        rect(MARGIN + 4, top + 370, 28, 28, INK, 14),
        rect(MARGIN + 15, top + 398, 6, 104, LINE),
        rect(MARGIN + 4, top + 502, 28, 28, RED),
        text(MARGIN + 60, top + 486, INNER - 60, slot="offer_dropoff_title", size=48, bold=True),
        text(MARGIN + 60, top + 550, INNER - 60, slot="offer_dropoff", size=40, color=SOFT),
        text(MARGIN, top + 634, INNER, slot="add_on_words", size=40, color=SOFT),
    ]


def add_on():
    return offer()


def confirm(title, words, slot):
    return [
        *paper(title),
        text(MARGIN, 210, INNER, slot=words, size=44, color=SOFT, lines=4),
        card(560, 200),
        text(MARGIN, 584, INNER, slot=slot, size=72, bold=True, align="CENTER"),
        text(MARGIN, 682, INNER, "after this", size=36, color=SOFT, align="CENTER"),
    ]


def confirm_decline():
    return confirm(
        "Decline this offer?",
        "decline_words",
        "acceptance_after",
    )


def trip(slot_name, slot_place):
    top = 420
    return [
        *sheet(top),
        *two_colors("late", RED, SOFT, MARGIN, top + 36, 480, slot="deadline", size=40, bold=True),
        text(MARGIN + 480, top + 36, INNER - 480, slot="away", size=40, color=SOFT, align="RIGHT"),
        text(MARGIN, top + 100, INNER, slot=slot_name, size=64, bold=True),
        text(MARGIN, top + 186, INNER, slot=slot_place, size=44, color=SOFT),
        divider(top + 262),
    ]


def to_store():
    top = 420
    return [
        *trip("store_name", "store_place"),
        text(MARGIN, top + 286, INNER, "Order for", size=40, color=SOFT),
        text(MARGIN, top + 336, INNER, slot="names", size=52, bold=True),
        text(MARGIN, top + 406, INNER, slot="item_count", size=44, color=SOFT),
        card(top + 500, 190),
        text(MARGIN + 28, top + 520, INNER - 56, slot="store_tip", size=40, color=SOFT, lines=3),
    ]


def at_store():
    rows = []
    for i in range(4):
        y = 470 + i * 92
        rows += [
            rect(MARGIN + 28, y + 6, 44, 44, WHITE, 10, edge=(INK, 3), when=f"dish_{i}"),
            rect(MARGIN + 38, y + 16, 24, 24, GREEN, 6, when=f"dish_{i}_packed"),
            text(MARGIN + 100, y, INNER - 130, slot=f"dish_{i}", size=44, when=f"dish_{i}"),
        ]
    return [
        *paper("Pick up order"),
        text(MARGIN, 180, INNER, slot="store_name", size=44, color=SOFT),
        text(MARGIN, 262, INNER, "Tell them the name", size=40, color=SOFT),
        text(MARGIN, 312, INNER, slot="names", size=64, bold=True),
        card(440, 400),
        *rows,
        rect(MARGIN, 880, INNER, 120, PAPER, 20),
        rect(MARGIN + 32, 926, 28, 28, GREEN, 14, color_if=("ready", GREEN, "COLOR_GRAY_LIGHT")),
        text(MARGIN + 88, 908, INNER - 116, slot="kitchen", size=44, bold=True),
        *two_colors("late", RED, SOFT, MARGIN, 1030, INNER, slot="deadline", size=40, bold=True),
    ]


def to_customer():
    top = 420
    return [
        *trip("customer", "door_place"),
        text(MARGIN, top + 286, INNER, slot="handoff", size=44, bold=True),
        rect(MARGIN, top + 356, INNER, 190, PAPER, 20),
        text(MARGIN + 28, top + 376, INNER - 56, slot="note", size=44, lines=3),
        text(MARGIN, top + 580, INNER, "Food condition", size=40, color=SOFT),
        meter(MARGIN, top + 642, INNER, 16, GREEN, "condition", color_if=("shaken", RED, GREEN)),
    ]


def at_customer():
    return [
        *paper("Drop off"),
        text(MARGIN, 180, INNER, slot="door_place", size=44, color=SOFT),
        text(MARGIN, 262, INNER, slot="customer", size=72, bold=True),
        text(MARGIN, 366, INNER, slot="handoff", size=48, bold=True),
        rect(MARGIN, 440, INNER, 190, PAPER, 20),
        text(MARGIN + 28, 460, INNER - 56, slot="note", size=44, lines=3),
        rect(MARGIN, 660, INNER, 400, PAPER, 20),
        picture(342, 690, 180, "APP_ICON_CAMERA", when="needs_photo"),
        text(MARGIN + 28, 896, INNER - 56, slot="photo_hint", size=44, color=SOFT, align="CENTER", lines=2, when="needs_photo"),
        text(MARGIN + 28, 700, INNER - 56, slot="meeting_title", size=52, bold=True, align="CENTER", when="needs_customer"),
        text(MARGIN + 28, 790, INNER - 56, slot="meeting_words", size=44, color=SOFT, align="CENTER", lines=3, when="needs_customer"),
        meter(MARGIN + 60, 1000, INNER - 120, 16, RED, "wait", when="waits_for_customer"),
    ]


def confirm_unassign():
    return confirm(
        "Leave this order?",
        "unassign_words",
        "completion_after",
    )


def paid():
    return [
        rect(0, 0, WIDTH, 560, RED),
        rect(0, 560, WIDTH, HEIGHT - 560, WHITE),
        text(MARGIN, 110, INNER, "Delivery complete!", size=60, bold=True, color=LIGHT_INK, align="CENTER"),
        text(MARGIN, 210, INNER, slot="paid_total", size=156, bold=True, color=LIGHT_INK, align="CENTER"),
        text(MARGIN, 430, INNER, slot="paid_time", size=44, color=LIGHT_INK, align="CENTER"),
        *money_row(600, None, "paid_base", words_slot="paid_base_words"),
        *money_row(672, None, "paid_peak", words_slot="paid_peak_words"),
        *money_row(744, "Customer tip", "paid_tip"),
        divider(824),
        text(MARGIN, 854, INNER, slot="stars", size=64, bold=True, align="CENTER"),
        text(MARGIN, 944, INNER, slot="review", size=44, color=SOFT, align="CENTER", lines=2),
        text(MARGIN, 1090, INNER, slot="shift_line", size=40, color=SOFT, align="CENTER"),
    ]


def ended():
    return [
        *paper("Shift summary"),
        text(MARGIN, 220, INNER, slot="shift_earned", size=156, bold=True, align="CENTER"),
        text(MARGIN, 420, INNER, "earned this shift", size=44, color=SOFT, align="CENTER"),
        card(530, 330),
        *money_row(550, "Time online", "shift_time"),
        *money_row(626, "Active time", "shift_active"),
        *money_row(702, "Deliveries", "shift_deliveries"),
        *money_row(778, "Accepted", "shift_acceptance"),
        rect(MARGIN, 890, INNER, 200, PAPER, 20),
        text(MARGIN + 28, 914, INNER - 56, slot="deposit", size=44, lines=3),
        text(MARGIN, 1120, INNER, slot="reminder", size=40, color=SOFT, lines=2),
    ]


def earnings():
    return [
        *paper("Earnings"),
        text(MARGIN, 220, INNER, slot="week", size=130, bold=True),
        text(MARGIN, 390, INNER, "This week", size=44, color=SOFT),
        card(490, 330),
        *money_row(520, "Balance", "balance", bold=True),
        *money_row(620, "All time", "all_time"),
        *money_row(720, "Lifetime deliveries", "lifetime"),
        rect(MARGIN, 846, INNER, 244, PAPER, 20),
        text(MARGIN + 28, 862, INNER - 56, "Fast Pay", size=48, bold=True),
        text(MARGIN + 28, 926, INNER - 56, slot="fast_pay", size=40, color=SOFT, lines=3),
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
        rect(MARGIN, 200, INNER, 150, RED, 20, color_if=("at_risk", DARK_RED, RED)),
        text(MARGIN + 28, 214, INNER - 56, slot="tier", size=56, bold=True, color=LIGHT_INK),
        text(MARGIN + 28, 288, INNER - 56, slot="tier_hint", size=36, color=LIGHT_INK),
        *rate(400, "Customer rating", "rating", "Last 100 ratings, minimum 4.2"),
        divider(520),
        *rate(550, "Acceptance rate", "acceptance", "Last 100 offers, no minimum"),
        divider(670),
        *rate(700, "Completion rate", "completion", "Last 100 orders, minimum 90%"),
        divider(820),
        *rate(850, "On-time rate", "on_time", "Last 100 deliveries"),
        divider(970),
        *rate(1000, "Deliveries", "lifetime", "Lifetime"),
    ]


def history():
    rows = []
    for i in range(DAYS):
        y, when = 210 + i * 130, f"day_{i}_shown"
        rows += [
            text(MARGIN, y, 200, slot=f"day_{i}", size=44, bold=True, when=when),
            text(MARGIN + 210, y + 4, 360, slot=f"day_{i}_work", size=36, color=SOFT, when=when),
            text(MARGIN + 570, y, INNER - 570, slot=f"day_{i}_pay", size=44, bold=True, align="RIGHT", when=when),
            meter(MARGIN, y + 66, INNER, 16, RED, f"day_{i}_bar", when=when),
        ]
    return [
        *paper("Last days"),
        *rows,
        text(MARGIN, 1150, INNER, slot="last_tip", size=44, color=SOFT, lines=2),
    ]


def help_page():
    return [
        *paper("Help"),
        text(MARGIN, 180, INNER, slot="help_order", size=44, color=SOFT),
        text(MARGIN, 250, INNER, slot="handoff", size=48, bold=True),
        rect(MARGIN, 330, INNER, 190, PAPER, 20),
        text(MARGIN + 28, 350, INNER - 56, slot="note", size=44, lines=3),
        card(550, 240),
        text(MARGIN + 28, 570, INNER - 56, slot="leave_title", size=44, bold=True),
        text(MARGIN + 28, 630, INNER - 56, slot="leave_words", size=40, color=SOFT, lines=3),
        text(MARGIN, 830, INNER, slot="after_this", size=40, color=SOFT, lines=2),
    ]


def messages():
    bubbles = []
    for i in range(4):
        y, mine, theirs = 190 + i * 190, f"chat_{i}_mine", f"chat_{i}_theirs"
        bubbles += [
            rect(MARGIN + 160, y, INNER - 160, 170, BLUE, 36, when=mine),
            text(MARGIN + 190, y + 20, INNER - 220, slot=f"chat_{i}", size=44, color=LIGHT_INK, lines=2, when=mine),
            rect(MARGIN, y, INNER - 160, 170, PAPER, 36, when=theirs),
            text(MARGIN + 30, y + 20, INNER - 220, slot=f"chat_{i}", size=44, lines=2, when=theirs),
        ]
    return [
        rect(0, 0, WIDTH, HEIGHT, WHITE),
        text(MARGIN, 84, INNER, slot="customer", size=68, bold=True),
        *bubbles,
        text(MARGIN, 210, INNER, "Nothing yet. A short message goes a long way.", size=44, color=SOFT, lines=2, when="chat_empty"),
    ]


def pin_code():
    return [
        *paper("Enter their PIN"),
        text(MARGIN, 210, INNER, slot="pin_words", size=48, lines=3),
        rect(MARGIN, 470, INNER, 200, PAPER, 20),
        text(MARGIN + 28, 494, INNER - 56, "Support asks for a PIN when an order went missing before.", size=44, color=SOFT, lines=3),
    ]


def splash():
    return [
        rect(0, 0, WIDTH, HEIGHT, RED),
        picture(252, 480, 360, "APP_ICON_REMINDER"),
        text(MARGIN, 880, INNER, "Hotbox", size=128, bold=True, color=LIGHT_INK, align="CENTER"),
        text(MARGIN, 1050, INNER, "Driver", size=52, color=LIGHT_INK, align="CENTER"),
    ]


PAGES = [
    home, choose_mode, looking, paused, offer, confirm_decline, to_store, at_store, to_customer, at_customer,
    confirm_unassign, paid, ended, earnings, ratings, history,
    help_page, messages, pin_code, add_on, splash,
]


def button(index):
    red, shown = f"button_{index}_red", f"button_{index}_shown"
    enabled = [
        link(f"BehaviorSet.Behaviors.{behavior}.Enabled", names._use(names.switches, shown))
        for behavior in ("focusable", "focus", "selectable")
    ]
    parameter = f"LARPHOTBOX_BUTTON_{index}"
    event = [node("EventChannel", text="CELLPHONE"), node("HashParameter", text=parameter)]
    focused = node(
        "Item",
        node("MemberPath", node("PathType", text="PATH_LOCAL"), node("Path", text="Visible")),
        node("BindingSetup", node("PathType", text="PATH_LOCAL"), node("Path", text="^.^.BehaviorSet.Behaviors.focusable.Focused")),
    )
    ring = rect(0, 0, INNER, BUTTON_HEIGHT, WHITE, 56, alpha=0, edge=(INK, 8))
    ring.insert(1, node("BindingSet", node("LinkRequests", focused)))
    return node(
        "Item",
        layout(0, 0, INNER, BUTTON_HEIGHT),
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
        node("Name", text=f"BTN_Hotbox_{index}"),
        node(
            "Children",
            rect(8, 8, INNER - 16, BUTTON_HEIGHT - 16, RED, 48, color_if=(red, RED, LINE), when=f"button_{index}_filled"),
            text(8, 26, INNER - 16, slot=f"button_{index}", size=48, bold=True, align="CENTER", color_if=(red, LIGHT_INK, INK)),
            ring,
        ),
        type="rage__fwuiPanel",
    )


def buttons():
    names._use(names.numbers, "focus")
    column = node(
        "LayoutParams",
        number("leftMargin", MARGIN),
        number("bottomMargin", BUTTON_FLOOR),
        number("width", INNER),
        node("widthContentMode", text="CONTENT_MODE_RAW"),
        node("heightContentMode", text="CONTENT_MODE_AUTO"),
        node("horizontalAlignment", text="HALIGN_LEFT"),
        node("verticalAlignment", text="VALIGN_BOTTOM"),
    )
    return node(
        "Item",
        column,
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
            link("BehaviorSet.Behaviors.setFocus.FocusIndex", "focus"),
        ),
        node("SpecializedLayoutParams", number("padding", BUTTON_GAP), type="rage__StackPanelParams"),
        node("Name", text="STACK_Hotbox_Buttons"),
        node("Children", *(button(i) for i in range(BUTTONS))),
        type="rage__fwuiStackPanel",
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
        names._use(names.switches, switch)
        return node(
            "Item",
            node("Name", text=name),
            operation,
            node("HintText", text="IB_BACK"),
            node("HintVisible", value="bool:false"),
            node("Message", text="rage__fwuiInputMessageBack"),
            type="uiScreenHotkeyBehavior",
        )

    inside = node("ScriptEventOp", node("EventChannel", text="CELLPHONE"), node("HashParameter", text="LARPHOTBOX_BACK"))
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
        node("Name", text="SCRN_App_Hotbox"),
        node("Children", live_map(), *(page(i, make.__name__, *make()) for i, make in enumerate(PAGES)), buttons()),
        node("InputContextType", text="PHONE"),
        node("Screen", node("ID", text="phone_app_hotbox_main")),
    )

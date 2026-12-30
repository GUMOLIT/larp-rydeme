"""The app's flow: one screen, and the way out.

The flow and the screen take the place of two cards of the game's own RydeMe app that nothing in the game refers to.
"""

from kit import node

SCREEN = "phone/app_taxi/controls/list_item_ride_fare_card"
HOST = "MV_Phone.PAN_PhoneContainer.VB_PhoneScaler.PAN_PhoneContent.PAN_PhoneHost"
TEXTURES = (
    "APP_ICON_TAXI", "APP_NAVIGATION_BAR_BACK", "TAXIAPP_BG_SPLASH", "TAXIAPP_VEHICLE_PREVIEW_STANDARD", "TAXIAPP_VEHICLE_PREVIEW_PREMIUM",
)


def target(*path):
    return node("TargetPath", node("pathElements", *(node("Item", text=step) for step in path)))


def flow():
    show = node(
        "Item",
        node("ID", text="app_rydeme_main"),
        node(
            "State",
            node("ParentPath", text=HOST),
            node("TransitionModule", node("TryToHideOnSuspended", value="bool:false")),
            node("SceneName", text=SCREEN),
            type="StateUIObjectStreamedSceneHost",
        ),
        node("LinkMap", node("Item", target("exit_app"), node("LinkInfo", text="LINK_TO_EXTERNAL"), key="exit_app")),
    )
    resources = [
        node("Item", node("Name", text=SCREEN), type="UIObjectSceneStreamingDependencyResource"),
        *(node("Item", node("TiledTextureId", text=name), type="rage__fwuiTiledTextureDependencyResource") for name in TEXTURES),
    ]
    return node(
        "rage__fwuiFlowBlock",
        node("ID", text="app_rydeme"),
        node("EntryPoints", node("Item", target("app_rydeme_main"), node("ID", text="default"))),
        node("ExitPoints", node("Item", node("ID", text="exit_app"))),
        node(
            "FlowRoot",
            node("ID", text="code_generated_resource_loader"),
            node("State", node("Resources", *resources), type="rage__StateResourceLoader"),
            node("LinkMap", node("Item", target("app_rydeme_main"), key="next")),
            node("Children", show),
        ),
    )

"""The app's flow: one screen, and the way out.

The flow takes the place of the sandbox app's, which the game ships and never opens. The screen takes the place of a button
of that app, because the TV mod already uses the sandbox app's own screens.
"""

from kit import node

SCREEN = "phone/app_sandbox/controls/list_item_labeled_button"
HOST = "MV_Phone.PAN_PhoneContainer.VB_PhoneScaler.PAN_PhoneContent.PAN_PhoneHost"


def target(*path):
    return node("TargetPath", node("pathElements", *(node("Item", text=step) for step in path)))


def flow():
    show = node(
        "Item",
        node("ID", text="app_hotbox_main"),
        node(
            "State",
            node("ParentPath", text=HOST),
            node("TransitionModule", node("TryToHideOnSuspended", value="bool:false")),
            node("SceneName", text=SCREEN),
            type="StateUIObjectStreamedSceneHost",
        ),
        node("LinkMap", node("Item", target("exit_app"), node("LinkInfo", text="LINK_TO_EXTERNAL"), key="exit_app"),
             node("Item", target("to_app_camera"), node("LinkInfo", text="LINK_TO_EXTERNAL"), key="to_app_camera")),
    )
    resource = node("Item", node("Name", text=SCREEN), type="UIObjectSceneStreamingDependencyResource")
    return node(
        "rage__fwuiFlowBlock",
        node("ID", text="app_sandbox"),
        node("EntryPoints", node("Item", target("app_hotbox_main"), node("ID", text="default"))),
        node("ExitPoints", *(node("Item", node("ID", text=way)) for way in ("exit_app", "to_app_camera"))),
        node(
            "FlowRoot",
            node("ID", text="code_generated_resource_loader"),
            node("State", node("Resources", resource), type="rage__StateResourceLoader"),
            node("LinkMap", node("Item", target("app_hotbox_main"), key="next")),
            node("Children", show),
        ),
    )

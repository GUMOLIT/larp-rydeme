// The line a mission would show for the step the driver is at. Empty without an order.
#pragma once
#include <string>

#include "rules/driver.h"

namespace hotbox {

inline std::string objectiveAtCustomer(const Driver& driver, const World& world) {
    const std::string customer = driver.offer().who().name;
    if (!world.onFoot) return "Get out and bring " + customer + " the order";
    if (world.bag == Bag::InTrunk) return "Get the order out of the trunk";
    if (inPerson(driver.offer().note().handoff)) {
        if (world.bag == Bag::Unknown || world.bag == Bag::Given) return "Complete the delivery on your phone";
        return world.bag == Bag::OnGround || world.bag == Bag::AtDoor ? "Pick up the order" : "Hand the order to " + customer;
    }
    if (driver.photoTaken()) return "Complete the delivery on your phone";
    if (world.bag == Bag::InHand) return "Put the order down at the front door";
    if (world.bag == Bag::OnGround) return "Pick up the order and bring it to the front door";
    return "Take a photo of the order with the Hotbox app";
}

inline std::string objective(const Driver& driver, const World& world) {
    if (!driver.hasOrder()) return "";
    const std::string store = driver.offer().shop().name, customer = driver.offer().who().name;
    switch (driver.stage()) {
        case Page::ToStore: return "Go to " + store + " and pick up the order";
        case Page::AtStore:
            if (!driver.orderReady()) return "Wait for the kitchen at " + store;
            if (!world.onFoot) return "Get out and pick up the order";
            return world.bag == Bag::Unknown ? "Confirm the pickup on your phone" : "Pick up the order";
        case Page::ToCustomer:
            if (world.bag == Bag::OnGround) return "Pick up the order";
            return driver.offer().onCorner() ? "Meet " + customer + " on the corner" : "Take the order to " + customer;
        default: return objectiveAtCustomer(driver, world);
    }
}

}  // namespace hotbox

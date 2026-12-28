// The line a mission would show for the step the driver is at. Empty without an order.
#pragma once
#include <string>

#include "rules/driver.h"

namespace hotbox {

inline std::string objectiveAtCustomer(const Driver& driver, const World& world) {
    const std::string customer = driver.offer().who().name, place = spotWords(driver.offer().note().spot);
    if (!world.onFoot) return "Get out and bring " + customer + " the order";
    if (world.bag == Bag::InTrunk) return "Get the order out of the trunk";
    if (driver.isHandedOver()) {
        if (world.bag == Bag::Unknown || world.bag == Bag::Given) return "Complete the delivery on your phone";
        return world.bag == Bag::OnGround || world.bag == Bag::AtDoor ? "Pick up the order" : "Hand the order to " + customer;
    }
    if (driver.photoTaken()) return "Complete the delivery on your phone";
    if (world.bag == Bag::InHand) return "Put the order down " + place;
    if (world.bag == Bag::OnGround) return "Pick up the order and leave it " + place;
    return "Take a photo of the order with the Hotbox app";
}

inline std::string tripTo(const Offer& order) {
    const std::string customer = order.who().name;
    switch (order.note().spot) {
        case Spot::BackDoor: return "Take the order around the back of " + customer + "'s house";
        case Spot::Mailbox: return "Take the order to " + customer + "'s mailbox";
        case Spot::Corner: return "Meet " + customer + " on the corner";
        default: return "Take the order to " + customer;
    }
}

inline std::string objective(const Driver& driver, const World& world) {
    if (!driver.hasOrder()) return "";
    const std::string store = driver.offer().shop().name, customer = driver.offer().who().name;
    switch (driver.stage()) {
        case Page::ToStore: return "Go to " + store + " and pick up the order";
        case Page::AtStore:
            if (driver.mustAsk() && world.onFoot) return "Ask the staff for " + customer + "'s order";
            if (!driver.orderReady()) return "Wait for the kitchen at " + store;
            if (!world.onFoot) return driver.offer().shop().hasWindow() ? "Stop at the drive-through window" : "Get out and pick up the order";
            return world.bag == Bag::Unknown ? "Confirm the pickup on your phone" : driver.offer().askStaff ? "Take the order from the staff" : "Pick up the order at the counter";
        case Page::ToCustomer:
            if (world.bag == Bag::OnGround) return "Pick up the order";
            return tripTo(driver.offer());
        default: return objectiveAtCustomer(driver, world);
    }
}

}  // namespace hotbox

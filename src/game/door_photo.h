// Waits for a photo of the bag, taken with the phone's own camera.
#pragma once
#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

#include "sdk/inc/main.h"
#include "sdk/inc/natives.h"

class DoorPhoto {
public:
    enum class Result { None, Good, NoBag };

    void begin() { photos_ = count(), waits_ = true, isTaking_ = hasBag_ = false; }
    void end() { waits_ = false; }

    // A photo counts once it is saved, a while after the shutter.
    Result step(const Vector3& bag) {
        if (!waits_) return Result::None;
        const bool wasTaking = std::exchange(isTaking_, isShutterOpen());
        if (isTaking_ && !wasTaking) hasBag_ = shows(bag);
        const int before = std::exchange(photos_, count());
        if (photos_ <= before) return Result::None;
        return hasBag_ ? Result::Good : Result::NoBag;
    }

private:
    static bool isShutterOpen() {
        constexpr int kPending = 1;
        return GRAPHICS::GET_STATUS_OF_TAKE_HIGH_QUALITY_PHOTO() == kPending;
    }
    static int count() { return GRAPHICS::_GET_CURRENT_NUMBER_OF_LOCAL_PHOTOS(); }
    // From close by the camera can't look down far enough for the whole bag, so its upper half will do.
    static bool shows(const Vector3& bag) {
        constexpr float kHeights[] = {0.05f, 0.2f, 0.33f};
        return std::any_of(std::begin(kHeights), std::end(kHeights), [&](float height) { return isInFrame({bag.x, bag.y, bag.z + height}); });
    }
    static bool isInFrame(const Vector3& part) {
        constexpr float kLeft = 0.22f, kRight = 0.78f;
        float x = 0, y = 0;
        return worldToScreen(&part, &x, &y) && x > kLeft && x < kRight && y > 0 && y < 1 && isInSight(part);
    }
    static bool isInSight(const Vector3& bag) {
        constexpr float kBagSize = 0.6f;
        const Vector3 eye = CAM::GET_FINAL_RENDERED_CAM_COORD();
        VhRayHit hit = {};
        if (raycast(&eye, &bag, VH_RAY_ALL, PLAYER::PLAYER_PED_ID(), 0, &hit) <= 0) return true;
        return std::hypot(hit.pos.x - bag.x, hit.pos.y - bag.y, hit.pos.z - bag.z) < kBagSize;
    }

    int photos_ = 0;
    bool waits_ = false, isTaking_ = false, hasBag_ = false;
};

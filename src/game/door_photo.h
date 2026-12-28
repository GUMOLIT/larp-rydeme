// Waits for a photo of the bag, taken with the phone's own camera.
#pragma once
#include <cmath>

#include "sdk/inc/main.h"
#include "sdk/inc/natives.h"

class DoorPhoto {
public:
    enum class Result { None, Good, NoBag };

    void begin() { photos_ = count(), seenAt_ = -kSaving, waits_ = true; }
    void end() { waits_ = false; }

    Result step(const Vector3& bag, double now) {
        if (!waits_) return Result::None;
        if (isInFrame(bag)) seenAt_ = now;
        const int before = photos_;
        photos_ = count();
        if (photos_ <= before) return Result::None;
        return now - seenAt_ < kSaving ? Result::Good : Result::NoBag;
    }

private:
    static constexpr double kSaving = 2.5;  // a photo counts a moment after the shutter

    static int count() { return GRAPHICS::_GET_CURRENT_NUMBER_OF_LOCAL_PHOTOS(); }
    static bool isInFrame(const Vector3& bag) {
        constexpr float kLeft = 0.22f, kRight = 0.78f;
        float x = 0, y = 0;
        return worldToScreen(&bag, &x, &y) && x > kLeft && x < kRight && y > 0 && y < 1 && isInSight(bag);
    }
    static bool isInSight(const Vector3& bag) {
        constexpr float kBagSize = 0.6f;
        const Vector3 eye = CAM::GET_FINAL_RENDERED_CAM_COORD();
        VhRayHit hit = {};
        if (raycast(&eye, &bag, VH_RAY_ALL, PLAYER::PLAYER_PED_ID(), 0, &hit) <= 0) return true;
        return std::hypot(hit.pos.x - bag.x, hit.pos.y - bag.y, hit.pos.z - bag.z) < kBagSize;
    }

    int photos_ = 0;
    double seenAt_ = 0;
    bool waits_ = false;
};

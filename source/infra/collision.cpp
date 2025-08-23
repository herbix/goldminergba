#include "collision.h"

void CollisionZone::set_size_rectangle(s16 w, s16 h) {
    shape = RECTANGLE;
    r = l + w;
    b = t + h;
}

void CollisionZone::set_size_circle(s16 diameter) {
    shape = CIRCLE;
    r = l + diameter;
    b = t + diameter;
}

void CollisionZone::set_position(s16 x, s16 y) {
    s16 w = r - l;
    s16 h = b - t;
    l = x;
    t = y;
    r = l + w;
    b = t + h;
}

bool CollisionZone::intersects(const CollisionZone &other) const {
    if(shape == RECTANGLE && other.shape == RECTANGLE) {
        return rect_rect_intersect(*this, other);
    } else if(shape == CIRCLE && other.shape == CIRCLE) {
        return circle_circle_intersect(*this, other);
    } else if(shape == RECTANGLE && other.shape == CIRCLE) {
        return rect_circle_intersect(*this, other);
    } else if(shape == CIRCLE && other.shape == RECTANGLE) {
        return rect_circle_intersect(other, *this);
    }
    return false;
}

bool CollisionZone::rect_rect_intersect(const CollisionZone &a, const CollisionZone &b) {
    return !(a.l >= b.r || a.r <= b.l || a.t >= b.b || a.b <= b.t);
}

bool CollisionZone::circle_circle_intersect(const CollisionZone &a, const CollisionZone &b) {
    s32 a2x = a.l + a.r;
    s32 a2y = a.t + a.b;
    s32 b2x = b.l + b.r;
    s32 b2y = b.t + b.b;
    s32 a2r = a.r - a.l;
    s32 b2r = b.r - b.l;
    s32 _2dx = a2x - b2x;
    s32 _2dy = a2y - b2y;
    s32 _4dist_sq = _2dx * _2dx + _2dy * _2dy;
    s32 _2radius_sum = a2r + b2r;
    return _4dist_sq <= _2radius_sum * _2radius_sum;
}

bool CollisionZone::rect_circle_intersect(const CollisionZone &rect, const CollisionZone &circle) {
    s32 _2cx = circle.l + circle.r;
    s32 _2cy = circle.t + circle.b;
    s32 _2radius = circle.r - circle.l;

    s32 _2nearestX = _2cx;
    s32 _2nearestY = _2cy;

    if(_2cx < 2 * rect.l) _2nearestX = 2 * rect.l;
    else if(_2cx > 2 * rect.r) _2nearestX = 2 * rect.r;

    if(_2cy < 2 * rect.t) _2nearestY = 2 * rect.t;
    else if(_2cy > 2 * rect.b) _2nearestY = 2 * rect.b;

    s32 _2dx = _2cx - _2nearestX;
    s32 _2dy = _2cy - _2nearestY;

    return _2dx * _2dx + _2dy * _2dy <= _2radius * _2radius;
}

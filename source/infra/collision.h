#ifndef _INFRA_COLLISION_H_
#define _INFRA_COLLISION_H_

#include <tonc_types.h>

class CollisionZone {
    public:
        enum Shape {
            RECTANGLE = 0,
            CIRCLE = 1,
        };
        void set_size_rectangle(s16 w, s16 h);
        void set_size_circle(s16 diameter);
        void set_position(s16 x, s16 y);
        void set_center_position(s16 x, s16 y) { set_position(x - get_width() / 2, y - get_height() / 2); }
        bool intersects(const CollisionZone &other) const;
        s16 get_left() const { return l; }
        s16 get_top() const { return t; }
        s16 get_right() const { return r; }
        s16 get_bottom() const { return b; }
        s16 get_width() const { return r - l; }
        s16 get_height() const { return b - t; }
        s16 get_center_x() const { return (l + r) / 2; }
        s16 get_center_y() const { return (t + b) / 2; }
    private:
        static bool rect_rect_intersect(const CollisionZone &a, const CollisionZone &b);
        static bool circle_circle_intersect(const CollisionZone &a, const CollisionZone &b);
        static bool rect_circle_intersect(const CollisionZone &rect, const CollisionZone &circle);
        Shape shape;
        s16 l, t, r, b;
};

#endif
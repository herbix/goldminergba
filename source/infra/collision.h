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
        bool intersects(const CollisionZone &other) const;
    private:
        static bool rect_rect_intersect(const CollisionZone &a, const CollisionZone &b);
        static bool circle_circle_intersect(const CollisionZone &a, const CollisionZone &b);
        static bool rect_circle_intersect(const CollisionZone &rect, const CollisionZone &circle);
        Shape shape;
        s16 l, t, r, b;
};

#endif
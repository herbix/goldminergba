#ifndef _INFRA_OBJECT_H_
#define _INFRA_OBJECT_H_

#include <vector>

class Scene;

class Object {
    public:
        Object(Scene &scene) : parent(nullptr), scene(scene) {}
        virtual void draw() = 0;
        virtual void update() = 0;
        virtual ~Object() = default;
        Object *parent;
        Scene &scene;
};

class Container : public Object {
    public:
        Container(Scene &scene) : Object(scene) {}
        void add(Object *object);
        void remove(Object *object);
        void draw() override;
        void update() override;
        ~Container() override;
    private:
        std::vector<Object*> objects;
        std::vector<Object*> to_remove;
        std::vector<Object*> to_add;
        bool iterating = false;
};

class Scene final : public Container {
    public:
        Scene() : Container(*this) {}
};

#endif
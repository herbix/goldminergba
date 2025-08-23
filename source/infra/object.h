#ifndef _INFRA_OBJECT_H_
#define _INFRA_OBJECT_H_

#include <vector>

class Scene;

class Object {
    public:
        Object(const Scene &scene) : parent(nullptr), scene(scene) {}
        virtual void draw() = 0;
        virtual void update() = 0;
        virtual void enter() {};
        virtual void exit() {};
        virtual ~Object() = default;
        Object *parent;
        const Scene &scene;
    private:
        Object(const Object&) = delete;
        Object& operator=(const Object&) = delete;
};

class Container : public Object {
    public:
        Container(const Scene &scene) : Object(scene) {}
        void add(Object *object);
        void remove(Object *object);
        template<typename T> void remove_delete(T *&object) {
            if (object != nullptr) {
                remove(object);
                delete object;
                object = nullptr;
            }
        }
        void draw() override;
        void update() override;
        void enter() override;
        void exit() override;
        ~Container() override;
    protected:
        std::vector<Object*> objects;
    private:
        std::vector<Object*> to_remove;
        std::vector<Object*> to_add;
        bool iterating = false;
};

class Scene : public Container {
    public:
        Scene() : Container(*this) {}
        static void main_loop(Scene &first_scene);
        static void set_next_scene(Scene &next_scene);
        static void exit_main_loop();
    private:
        static Scene *current_scene;
        static Scene *next_scene;
        static bool run_loop;
        friend class Container;
};

#endif
#ifndef _INFRA_OBJECT_H_
#define _INFRA_OBJECT_H_

#include <vector>
#include <tonc_types.h>

class Scene;
class Container;

class Object {
    public:
        Object(const Scene &scene) : parent(nullptr), scene(scene) {}
        virtual void draw() = 0;
        virtual void update() = 0;
        virtual void enter() {};
        virtual void exit() {};
        virtual ~Object() = default;
        Container *parent;
        const Scene &scene;
    private:
        Object(const Object&) = delete;
        Object& operator=(const Object&) = delete;
        bool mark_remove = false;
        bool mark_delete = false;

        friend class Container;
};

class Container : public Object {
    public:
        Container(const Scene &scene) : Object(scene) {}
        bool add(Object *object);
        bool remove(Object *object);
        bool remove_delete(Object *object);
        void add_defered(Object *object);
        void remove_defered(Object *object);
        void remove_delete_defered(Object *object);
        template<typename T> bool remove_delete_setnull(T *&object) {
            if (object != nullptr && remove_delete(object)) {
                object = nullptr;
                return true;
            }
            return false;
        }
        template<typename T> void remove_delete_defered_setnull(T *&object) {
            if (object != nullptr) {
                remove_delete_defered(object);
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
        std::vector<Object*> to_add;
        bool iterating = false;
};

class Scene : public Container {
    public:
        Scene() : Container(*this) {}
        static u32 random_counter;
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
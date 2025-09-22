#ifndef _INFRA_OBJECT_H_
#define _INFRA_OBJECT_H_

#include <vector>
#include <tonc_types.h>

class Scene;
class Container;

class Object {
    public:
        Object() : mark_remove(false), mark_delete(false), in_screen(false), iterating(false) {}
        virtual void draw() = 0;
        virtual void update() = 0;
        virtual void enter() { in_screen = true; };
        virtual void exit() { in_screen = false; };
        virtual ~Object() = default;
    private:
        Object(const Object&) = delete;
        Object& operator=(const Object&) = delete;
    protected:
        bool mark_remove: 1;
        bool mark_delete: 1;
        bool in_screen: 1;

        // for container
        bool iterating: 1;

        friend class Container;
};

class Container : public Object {
    public:
        enum ContainerResult {
            ADDED,
            REMOVED,
            DELETED,
            WILL_ADD,
            WILL_REMOVE,
            WILL_DELETE,
            NULLPTR,
        };
        Container() : Object() {}
        ContainerResult add(Object *object);
        ContainerResult remove(Object *object);
        ContainerResult remove_delete(Object *object);
        template<typename T> ContainerResult remove_delete_setnull(T *&object) {
            ContainerResult result = remove_delete(object);
            object = nullptr;
            return result;
        }
        void draw() override;
        void update() override;
        void enter() override;
        void exit() override;
        ~Container() override {};
    protected:
        std::vector<Object*> objects;
    private:
        void process_defered();
        std::vector<Object*> to_add;
};

class Scene : public Container {
    public:
        Scene() : Container() {}
        static u32 random_counter;
        static void main_loop(Scene &first_scene);
        static void set_next_scene(Scene &next_scene);
        static void exit_main_loop();
        static Scene& get_current_scene() { return *current_scene; }
    private:
        static Scene *current_scene;
        static Scene *next_scene;
        static bool run_loop;
        friend class Container;
};

#endif
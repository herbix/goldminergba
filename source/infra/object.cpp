#include "object.h"
#include <algorithm>
#include <tonc.h>

Container::ContainerResult Container::add(Object *object) {
    if (object == nullptr) {
        return NULLPTR;
    }
    if (!iterating) {
        objects.push_back(object);
        if (in_screen) {
            object->enter();
        }
        return ADDED;
    } else {
        to_add.push_back(object);
        return WILL_ADD;
    }
}

Container::ContainerResult Container::remove(Object *object) {
    if (object == nullptr) {
        return NULLPTR;
    }
    if (!iterating) {
        if (in_screen) {
            object->exit();
        }
        objects.erase(std::remove(objects.begin(), objects.end(), object), objects.end());
        return REMOVED;
    } else {
        object->mark_remove = true;
        return WILL_REMOVE;
    }
}

Container::ContainerResult Container::remove_delete(Object *object) {
    Container::ContainerResult result = remove(object);
    if (result == REMOVED) {
        delete object;
        return DELETED;
    } else if (result == WILL_REMOVE) {
        object->mark_delete = true;
        return WILL_DELETE;
    } else {
        return result;
    }
}

void Container::draw() {
    iterating = true;
    for (Object* object : objects) {
        object->draw();
    }
    iterating = false;

    // No need to process_defered() because update() will be called after draw()
}

void Container::update() {
    iterating = true;
    for (Object* object : objects) {
        object->update();
    }
    iterating = false;

    process_defered();
}

void Container::enter() {
    Object::enter();

    iterating = true;
    for (Object* object : objects) {
        object->enter();
    }
    iterating = false;

    process_defered();
}

void Container::exit() {
    iterating = true;
    for (Object* object : objects) {
        object->exit();
    }
    iterating = false;

    process_defered();

    Object::exit();
}

void Container::process_defered() {
    for (auto it = objects.begin(); it != objects.end(); ) {
        Object *object = *it;
        if (!object->mark_remove) {
            ++it;
            continue;
        }

        if (in_screen) {
            object->exit();
        }
        it = objects.erase(it);
        if (object->mark_delete) {
            delete object;
        } else {
            object->mark_remove = false;
        }
    }

    for (Object* object : to_add) {
        objects.push_back(object);
        if (in_screen) {
            object->enter();
        }
    }
    to_add.clear();
}

Scene* Scene::current_scene = nullptr;
Scene* Scene::next_scene = nullptr;
bool Scene::run_loop = true;
u32 Scene::random_counter = 0;

void Scene::main_loop(Scene &first_scene) {
    current_scene = &first_scene;
    run_loop = true;
    current_scene->enter();

    while (run_loop) {
        random_counter++;
        VBlankIntrWait();

        current_scene->draw();
        current_scene->update();

        if (next_scene != nullptr) {
            current_scene->exit();
            current_scene = next_scene;
            next_scene = nullptr;
            current_scene->enter();
        }
    }

    current_scene->exit();
    current_scene = nullptr;
}

void Scene::set_next_scene(Scene &next_scene) {
    Scene::next_scene = &next_scene;
}

void Scene::exit_main_loop() {
    run_loop = false;
    next_scene = nullptr;
}

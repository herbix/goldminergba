#include "object.h"
#include <algorithm>
#include <tonc.h>

bool Container::add(Object *object) {
    if (object != nullptr && &object->scene == &scene && !iterating) {
        object->parent = this;
        objects.push_back(object);
        if (Scene::current_scene == &scene) {
            object->enter();
        }
        return true;
    }
    return false;
}

bool Container::remove(Object *object) {
    if (object != nullptr && &object->scene == &scene && !iterating) {
        object->parent = nullptr;
        if (Scene::current_scene == &scene) {
            object->exit();
        }
        objects.erase(std::remove(objects.begin(), objects.end(), object), objects.end());
        return true;
    }
    return false;
}

bool Container::remove_delete(Object *object) {
    if (remove(object)) {
        delete object;
        return true;
    }
    return false;
}

void Container::add_defered(Object *object) {
    if (object != nullptr && &object->scene == &scene) {
        to_add.push_back(object);
    }
}

void Container::remove_defered(Object *object) {
    if (object != nullptr && &object->scene == &scene) {
        object->mark_remove = true;
    }
}

void Container::remove_delete_defered(Object *object) {
    if (object != nullptr && &object->scene == &scene) {
        object->mark_remove = true;
        object->mark_delete = true;
    }    
}

void Container::draw() {
    iterating = true;
    for (Object* object : objects) {
        object->draw();
    }
    iterating = false;
}

void Container::update() {
    iterating = true;
    for (Object* object : objects) {
        object->update();
    }
    iterating = false;

    for (auto it = objects.begin(); it != objects.end(); ) {
        Object *object = *it;
        if (!object->mark_remove) {
            ++it;
            continue;
        }

        if (Scene::current_scene == &scene) {
            object->exit();
        }
        it = objects.erase(it);
        if (object->mark_delete) {
            delete object;
        } else {
            object->parent = nullptr;
            object->mark_remove = false;
        }
    }

    for (Object* object : to_add) {
        object->parent = this;
        objects.push_back(object);
        if (Scene::current_scene == &scene) {
            object->enter();
        }
    }
    to_add.clear();
}

void Container::enter() {
    iterating = true;
    for (Object* object : objects) {
        object->enter();
    }
    iterating = false;
}

void Container::exit() {
    iterating = true;
    for (Object* object : objects) {
        object->exit();
    }
    iterating = false;

    for (auto it = objects.begin(); it != objects.end(); ) {
        Object *object = *it;
        if (!object->mark_remove) {
            ++it;
            continue;
        }

        it = objects.erase(it);
        if (object->mark_delete) {
            delete object;
        } else {
            object->parent = nullptr;
            object->mark_remove = false;
        }
    }
}

Container::~Container() {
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

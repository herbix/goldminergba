#include "object.h"
#include <algorithm>
#include <tonc.h>

void Container::add(Object *object) {
    if (object != nullptr && &object->scene == &scene) {
        object->parent = this;
        if (iterating) {
            to_add.push_back(object);
        } else {
            objects.push_back(object);
            if (Scene::current_scene == &scene) {
                object->enter();
            }
        }
    }
}

void Container::remove(Object *object) {
    if (object != nullptr && &object->scene == &scene) {
        object->parent = nullptr;
        if (iterating) {
            to_remove.push_back(object);
        } else {
            if (Scene::current_scene == &scene) {
                object->exit();
            }
            objects.erase(std::remove(objects.begin(), objects.end(), object), objects.end());
        }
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

    for (Object* object : to_remove) {
        if (Scene::current_scene == &scene) {
            object->exit();
        }
        objects.erase(std::remove(objects.begin(), objects.end(), object), objects.end());
    }
    to_remove.clear();
    for (Object* object : to_add) {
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
}

Container::~Container() {
    for (Object* object : objects) {
        delete object;
    }
    objects.clear();
    to_remove.clear();
    for (Object* object : to_add) {
        delete object;
    }
    to_add.clear();
}

Scene* Scene::current_scene = nullptr;
Scene* Scene::next_scene = nullptr;
bool Scene::run_loop = true;

void Scene::main_loop(Scene &first_scene) {
    current_scene = &first_scene;
    run_loop = true;
    current_scene->enter();

    while (run_loop) {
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

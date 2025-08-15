#include "object.h"
#include <algorithm>

void Container::add(Object *object) {
    if (object != nullptr && &object->scene == &scene) {
        object->parent = this;
        if (iterating) {
            to_add.push_back(object);
        } else {
            objects.push_back(object);
        }
    }
}

void Container::remove(Object *object) {
    if (object != nullptr && &object->scene == &scene) {
        object->parent = nullptr;
        if (iterating) {
            to_remove.push_back(object);
        } else {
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
        objects.erase(std::remove(objects.begin(), objects.end(), object), objects.end());
    }
    to_remove.clear();
    for (Object* object : to_add) {
        objects.push_back(object);
    }
    to_add.clear();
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

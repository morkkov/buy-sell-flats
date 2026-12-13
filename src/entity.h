#pragma once
#include <string>

namespace agency {

class Entity {
public:
    explicit Entity(int id = 0) : id_(id) {
        if (id_ >= nextId_) {
            nextId_ = id_ + 1;
        }
    }
    virtual ~Entity() = default;

    int id() const { return id_; }
    virtual std::string typeName() const = 0;

    static int nextId() { return nextId_; }
    static int takeNextId() { return nextId_++; }
    static void ensureNextIdAfter(int id) {
        if (id >= nextId_) {
            nextId_ = id + 1;
        }
    }

protected:
    int id_;
    static int nextId_;
};

} // namespace agency

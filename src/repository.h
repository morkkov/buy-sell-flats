#pragma once
#include "entity.h"
#include "exceptions.h"
#include <algorithm>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace agency {

template <typename T>
int indexOf(const std::vector<T>& items, int id) {
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (items[i].id() == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

template <typename T>
class FileRepository {
public:
    std::vector<T>& items() { return items_; }
    const std::vector<T>& items() const { return items_; }

    void rebuildIndex() {
        index_.clear();
        for (std::size_t i = 0; i < items_.size(); ++i) {
            index_[items_[i].id()] = i;
        }
    }

    T* findById(int id) {
        auto it = index_.find(id);
        if (it == index_.end()) {
            return nullptr;
        }
        return &items_[it->second];
    }

    void add(const T& item) {
        items_.push_back(item);
        index_[item.id()] = items_.size() - 1;
    }

    void removeById(int id) {
        auto it = index_.find(id);
        if (it == index_.end()) {
            throw StatusException("Запись не найдена");
        }
        items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(it->second));
        rebuildIndex();
    }

    void load(const std::string& path) {
        std::ifstream in(path);
        if (!in) {
            return;
        }
        items_.clear();
        T item;
        while (in >> item) {
            if (in.fail()) {
                throw FileException("Ошибка чтения файла " + path);
            }
            items_.push_back(item);
            Entity::ensureNextIdAfter(item.id());
        }
        rebuildIndex();
    }

    void save(const std::string& path) const {
        std::ofstream out(path);
        if (!out) {
            throw FileException("Не удалось сохранить файл " + path);
        }
        for (const auto& item : items_) {
            out << item << '\n';
        }
        if (!out) {
            throw FileException("Сбой потока при записи файла " + path);
        }
    }

private:
    std::vector<T> items_;
    std::map<int, std::size_t> index_;
};

} // namespace agency

#pragma once

#include "ShopMemento.h"
#include <string>

class ShopFacade;

class ShopSaver {
public:
    ShopSaver() = default;
    ~ShopSaver() = default;

    ShopSaver(const ShopSaver&) = delete;
    ShopSaver& operator=(const ShopSaver&) = delete;
    ShopSaver(ShopSaver&&) = delete;
    ShopSaver& operator=(ShopSaver&&) = delete;

    void save(const ShopFacade& system, const std::string& filename) const;
    void saveMemento(const ShopMemento& memento, const std::string& filename) const;

    static std::string serializeToJson(const ShopMemento& memento);
};
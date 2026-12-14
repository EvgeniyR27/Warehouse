#pragma once

#include "ShopMemento.h"
#include <string>

class ShopLoader {
public:
    ShopLoader() = default;
    ~ShopLoader() = default;

    ShopLoader(const ShopLoader&) = delete;
    ShopLoader& operator=(const ShopLoader&) = delete;
    ShopLoader(ShopLoader&&) = delete;
    ShopLoader& operator=(ShopLoader&&) = delete;

    ShopMemento load(const std::string& filename) const;
    static ShopMemento deserializeFromJson(const std::string& jsonText, int version, const std::string& checksum);
};
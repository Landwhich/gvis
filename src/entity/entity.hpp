#pragma once

#include <string>
#include <type_traits>
// #include <iostream>

#include "mesh_component.hpp"
#include "texture_component.hpp"
#include "transform_component.hpp"

using EntityID = uint32_t;

class Registry;

class Entity {
  public:
    explicit Entity(const std::string name, Registry* reg, const EntityID id)
       : name{std::move(name)} 
       , reg{reg} 
       , id{id} 
    {}
    Entity(Entity&) = default;
    Entity(Entity&&) = default;

    Entity& operator=(const Entity&) = delete;
    Entity& operator=(Entity&&) = delete;
    template<typename T, typename... Args>
    Entity& attach(Args&&... args);

    template<typename T>
    T* get() const;

    const inline EntityID ID() {return this->id;} 

  private:
    std::string name;
    Registry* reg = nullptr;
    EntityID id = 0 ;
};
class Registry {
  public:
    Entity create(const std::string name) {
        const EntityID id = nextID++;
        const size_t requiredSize = static_cast<size_t>(id) + 1;

        if (requiredSize > meshes.size()) {
            meshes.resize(requiredSize);
            transforms.resize(requiredSize);
            textures.resize(requiredSize);
        }

        return Entity{name, this, id};
    }

    
    template<typename T, typename... Args>
    void add(EntityID id, Args&&... args){
        if constexpr (std::is_same<T, Transform>::value)
            transforms.at(id) = std::move(std::make_unique<Transform>(args...)); 
        else if constexpr (std::is_same<T, MeshComponent>::value)
            meshes.at(id) = std::move(std::make_unique<MeshComponent>(args...)); 
        else if constexpr (std::is_same<T, TextureComponent>::value)
            textures.at(id) = std::move(std::make_unique<TextureComponent>(args...)); 
        else 
            static_assert(false && "component type not supported");
    }

    template<typename T>
    T* get(EntityID id){
        if constexpr (std::is_same<T, Transform>::value)
            return transforms[id].get();          
        else if constexpr (std::is_same<T, MeshComponent>::value)
            return meshes[id].get();          
        else if constexpr (std::is_same<T, TextureComponent>::value)
            return textures[id].get();          
        else 
            static_assert(false && "component type not supported");
    }

    void updateTransforms();

  private:
    EntityID nextID{0};
    std::vector<std::unique_ptr<Transform>> transforms;
    std::vector<std::unique_ptr<MeshComponent>> meshes;
    std::vector<std::unique_ptr<TextureComponent>> textures;
};


void inline Registry::updateTransforms(){
    for (int i{0}; i < nextID; ++i){
        if (auto t = this->get<Transform>(i))
            t->update();
    }
}

template<typename T, typename... Args>
Entity& Entity::attach(Args&&... args){
    reg->add<T>(this->id, args...);
    return *this;
}

template<typename T>
T* Entity::get() const{
    return reg->get<T>(this->id);
}



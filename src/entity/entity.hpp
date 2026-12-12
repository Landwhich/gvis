#pragma once

#include <string>
#include <type_traits>
#include <iostream>

#include "mesh_component.hpp"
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
    T& get() const;

    const inline EntityID ID() {return this->id;} 

  private:
    std::string name;
    Registry* reg =  nullptr;
    EntityID id = 0 ;
};

class Registry {
  public:
    Entity create(const std::string name) {
        return Entity{name, this, ++nextID}; 
    }
    
    template<typename T, typename... Args>
    void add(EntityID id, Args&&... args){
        if constexpr (std::is_same<T, Transform>::value)
            transforms.emplace(id, std::move(std::make_unique<Transform>(args...))); 
        else if constexpr (std::is_same<T, MeshComponent>::value)
            meshes.emplace(id, std::move(std::make_unique<MeshComponent>(args...))); 
    }

    template<typename T>
    T& get(EntityID id){
        if constexpr (std::is_same<T, Transform>::value)
            return *transforms[id];          
        else if constexpr (std::is_same<T, MeshComponent>::value)
            return *meshes[id];          
    }
    
    void updateTransforms();

  private:
    EntityID nextID{0};
    std::unordered_map<EntityID, std::unique_ptr<Transform>> transforms;
    std::unordered_map<EntityID, std::unique_ptr<MeshComponent>> meshes;
};


void inline Registry::updateTransforms(){
    for (int i{}; i < nextID; ++i){
        this->get<Transform>(i+1).update();
    }
}

template<typename T, typename... Args>
Entity& Entity::attach(Args&&... args){
    reg->add<T>(this->id, args...);
    return *this;
}

template<typename T>
T& Entity::get() const{
    return reg->get<T>(this->id);
}



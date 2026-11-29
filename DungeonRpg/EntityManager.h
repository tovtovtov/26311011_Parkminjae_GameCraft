#pragma once

#include "Entity.h"

#include <vector>
#include <memory>
#include <utility>
#include <algorithm>
#include <type_traits>

class EntityManager
{
private:
    // 게임 객체 목록
    std::vector<std::unique_ptr<Entity>> m_entities;

public:
    EntityManager() = default;
    ~EntityManager() = default;

    // 복사 방지
    EntityManager(const EntityManager&) = delete;
    EntityManager& operator=(const EntityManager&) = delete;

    // 객체 등록
    Entity* AddEntity(std::unique_ptr<Entity> entity);

    // 객체 생성 및 등록
    template <typename T, typename... Args>
    T* CreateEntity(Args&&... args)
    {
        static_assert(
            std::is_base_of<Entity, T>::value,
            "T must inherit from Entity"
            );

        std::unique_ptr<T> entity(
            new T(std::forward<Args>(args)...)
        );

        T* result = entity.get();

        m_entities.push_back(std::move(entity));

        return result;
    }

    const std::vector<std::unique_ptr<Entity>>& GetEntities() const;

    // 전체 객체 업데이트
    void Update(float deltaTime);

    // 전체 객체 렌더링
    void Render() const;

    // 비활성 객체 제거
    void RemoveInactive();

    // 전체 객체 제거
    void Clear();

    // 등록된 객체 수 반환
    size_t GetEntityCount() const;
};
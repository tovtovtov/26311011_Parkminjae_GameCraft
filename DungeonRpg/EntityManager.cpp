#include "EntityManager.h"


// 객체 등록
Entity* EntityManager::AddEntity(
    std::unique_ptr<Entity> entity
)
{
    if (entity == nullptr)
        return nullptr;

    Entity* result = entity.get();

    m_entities.push_back(std::move(entity));

    return result;
}

const std::vector<std::unique_ptr<Entity>>&
EntityManager::GetEntities() const
{
    return m_entities;
}

// 전체 객체 업데이트
void EntityManager::Update(float deltaTime)
{
    for (const auto& entity : m_entities)
    {
        if (entity == nullptr)
            continue;

        if (!entity->IsActive())
            continue;

        entity->Update(deltaTime);
    }
}

// 전체 객체 렌더링
void EntityManager::Render() const
{
    for (const auto& entity : m_entities)
    {
        if (entity == nullptr)
            continue;

        if (!entity->IsActive())
            continue;

        entity->Render();
    }
}

// 비활성 객체 제거
void EntityManager::RemoveInactive()
{
    m_entities.erase(
        std::remove_if(
            m_entities.begin(),
            m_entities.end(),
            [](const std::unique_ptr<Entity>& entity)
            {
                return entity == nullptr ||
                    !entity->IsActive();
            }
        ),
        m_entities.end()
    );
}

// 전체 객체 제거
void EntityManager::Clear()
{
    m_entities.clear();
}

// 등록된 객체 수 반환
size_t EntityManager::GetEntityCount() const
{
    return m_entities.size();
}
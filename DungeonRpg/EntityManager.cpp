#include "EntityManager.h"


// 객체 등록
Entity* EntityManager::AddEntity(
    std::unique_ptr<Entity> entity
)
{
    if (entity == nullptr)
        return nullptr;

    Entity* result = entity.get();

    // Update 도중이면 대기 목록에 추가 (반복자 무효화 방지)
    if (m_isUpdating)
        m_pendingEntities.push_back(std::move(entity));
    else
        m_entities.push_back(std::move(entity));

    return result;
}

const std::vector<std::unique_ptr<Entity>>&
EntityManager::GetEntities() const
{
    return m_entities;
}

// 대기 객체를 실제 목록으로 이동
void EntityManager::FlushPending()
{
    if (m_pendingEntities.empty())
        return;

    for (auto& entity : m_pendingEntities)
    {
        m_entities.push_back(std::move(entity));
    }

    m_pendingEntities.clear();
}

// 전체 객체 업데이트
void EntityManager::Update(float deltaTime)
{
    m_isUpdating = true;

    for (const auto& entity : m_entities)
    {
        if (entity == nullptr)
            continue;

        if (!entity->IsActive())
            continue;

        entity->Update(deltaTime);
    }

    m_isUpdating = false;

    // Update 도중 생성된 객체 등록
    FlushPending();
}

// 깊이 순 렌더링 목록 (화면 아래쪽에 있는 객체가 뒤로 = 나중에 그려짐)
std::vector<Entity*> EntityManager::GetRenderList() const
{
    std::vector<Entity*> renderList;
    renderList.reserve(m_entities.size());

    for (const auto& entity : m_entities)
    {
        if (entity == nullptr)
            continue;

        if (!entity->IsActive())
            continue;

        renderList.push_back(entity.get());
    }

    std::stable_sort(
        renderList.begin(),
        renderList.end(),
        [](const Entity* a, const Entity* b)
        {
            return a->GetRenderDepth() < b->GetRenderDepth();
        }
    );

    return renderList;
}

// 전체 객체 렌더링
void EntityManager::Render() const
{
    for (Entity* entity : GetRenderList())
    {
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
    m_pendingEntities.clear();
    m_entities.clear();
}

// 등록된 객체 수 반환
size_t EntityManager::GetEntityCount() const
{
    return m_entities.size();
}

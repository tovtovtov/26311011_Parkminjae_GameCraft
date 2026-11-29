#pragma once

#include "Entity.h"

#include <vector>
#include <memory>
#include <utility>
#include <algorithm>
#include <type_traits>

// =================================
// 모든 Entity의 소유 / 갱신 / 렌더링 / 제거 관리
// unique_ptr로 소유하므로 목록에서 지우면 메모리도 자동 해제
// =================================

class EntityManager
{
private:
    // 게임 객체 목록
    std::vector<std::unique_ptr<Entity>> m_entities;

    // Update 도중 생성된 객체 (Update 종료 후 m_entities로 이동)
    std::vector<std::unique_ptr<Entity>> m_pendingEntities;

    // Update 진행 중 여부
    bool m_isUpdating = false;

private:
    // 대기 객체를 실제 목록으로 이동
    void FlushPending();

public:
    EntityManager() = default;
    ~EntityManager() = default;

    // 복사 방지
    EntityManager(const EntityManager&) = delete;
    EntityManager& operator=(const EntityManager&) = delete;

    // 객체 등록
    Entity* AddEntity(std::unique_ptr<Entity> entity);

    // 객체 생성 및 등록 (가변 인자 템플릿: 인자를 그대로 T의 생성자에 전달)
    // Update 도중 호출되면 다음 프레임부터 갱신 / 렌더링됨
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

        if (m_isUpdating)
            m_pendingEntities.push_back(std::move(entity));
        else
            m_entities.push_back(std::move(entity));

        return result;
    }

    // 전체 객체 목록 (읽기 전용, 공격 대상 수집 등에 사용)
    const std::vector<std::unique_ptr<Entity>>& GetEntities() const;

    // 전체 객체 업데이트
    void Update(float deltaTime);

    // 전체 객체 렌더링 (깊이 정렬)
    void Render() const;

    // 깊이 순으로 정렬된 렌더링 목록 (맵 타일과 섞어 그릴 때 사용)
    std::vector<Entity*> GetRenderList() const;

    // 비활성 객체 제거
    void RemoveInactive();

    // 전체 객체 제거
    void Clear();

    // 등록된 객체 수 반환
    size_t GetEntityCount() const;
};

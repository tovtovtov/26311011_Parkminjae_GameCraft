#include "SkillManager.h"

void SkillManager::AddSkill(
    std::unique_ptr<Skill> skill
)
{
    if (skill == nullptr)
        return;

    m_skills.push_back(std::move(skill));
}

bool SkillManager::UseSkill(
    size_t index,
    const Character& caster,
    const std::vector<Character*>& targets
)
{
    if (index >= m_skills.size())
        return false;

    if (!m_skills[index]->IsReady())
        return false;

    return m_skills[index]->Activate(
        caster,
        targets
    );
}

void SkillManager::Update(float deltaTime)
{
    for (auto& skill : m_skills)
    {
        skill->Update(deltaTime);
    }
}

bool SkillManager::IsSkillReady(size_t index) const
{
    if (index >= m_skills.size())
        return false;

    return m_skills[index]->IsReady();
}
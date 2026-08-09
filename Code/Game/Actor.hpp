#pragma once

//-----------------------------------------------------------------------------------------------
#include "Game/ActorHandle.hpp"
#include "Game/SpawnInfo.hpp"
#include "Game/Weapon.hpp"

#include "Engine/Math/Vec3.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Math/Mat44.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Core/Vertex.hpp"
#include <vector>
#include <string>
#include "Engine/Audio/AudioSystem.hpp"

//-----------------------------------------------------------------------------------------------
enum class Faction
{
    UNKNOWN = -1,
    FRIENDLY,
    ENEMY,
    NEUTRAL,
    COUNT
};

//-----------------------------------------------------------------------------------------------
enum class ActorType
{
    UNKNOWN = -1,
    PLAYER,
    ENEMY_RED,
    FRIENDLY_PROJECTILE,
    COUNT
};

//-----------------------------------------------------------------------------------------------
class Map;
class VertexBuffer;
class Texture;
class ActorDefinition;
class AIController;
class Controller;
class Clock;
class Camera;
class PlayerController;
class AnimationComponent;

//-----------------------------------------------------------------------------------------------
class Actor
{
public:
    Actor( ActorDefinition const* definition, ActorHandle const& actorHandle, SpawnInfo const& spawnInfo, Map* owner, Rgba8 const& color = Rgba8::WHITE );
    virtual ~Actor();

    void                    Update();
    SpriteDefinition const& GetAnimationByName( std::string const& name, Vec3 const& direction, float time ) const;

    void                    Render( Camera* camera ) const;
    Mat44                   GetModelToWorldTransform() const;
    Vec2                    GetPositionXY() const;
    void                    SetPositionXY( Vec2 const& centerXY );

    void                    OnPossessed( PlayerController* playerControler );
    void                    OnUnpossessed();
    void                    OnCollide( Actor* other );

    void                    Attack();
    void                    EquipWeapon( int weaponIndex );

    bool                    IsEnemy( Actor* targetActor );
    bool                    IsOwner( Actor* other );

    void                    TurnInDirection( Actor* targetActor );
    void                    UpdatePhysics();
    void                    MoveInDirection( Vec3 direction, float speed );
    void                    AddForce( Vec3 force );
    void                    AddImpulse( Vec3 impulse );
    bool                    TakeDamage( int damage, Actor* instigator = nullptr );

    void                    AddVertsForBillboard( std::vector< Vertex >& billboardVerts, AABB2 const& UVs ) const;

    void                    InitializeWeapons();
    void                    InitializeController();

public:
    ActorHandle            m_handle;
    ActorDefinition const* m_definition   = nullptr;
    Vec3                   m_position     = Vec3::ZERO;
    EulerAngles            m_orientation  = EulerAngles::ZERO;
    Vec3                   m_velocity     = Vec3::ZERO;
    Vec3                   m_acceleration = Vec3::ZERO;
    std::vector< Vertex >  m_vertexes;
    Actor*                 m_owner        = nullptr;
    bool                   m_isDead       = false;
    bool                   m_isDestroyed  = false;
    int                    m_health       = 0;
    Controller*            m_controller   = nullptr;
    AIController*          m_aiController = nullptr;
    Rgba8                  m_color        = Rgba8::WHITE;
    float                  m_lifeSpan     = 0.f;
    Texture const*         m_texture      = nullptr;
    std::vector< Weapon >  m_weapons;
    int                    m_equipedWeaponIndex = 0;
    float                  m_refireTime         = 0.f;
    bool                   m_visible            = false;

protected:
    Map* m_map = nullptr;

private:
    AnimationComponent* m_animationComponent = nullptr;
    SoundPlaybackID     m_hurtSoundID        = MISSING_SOUND_ID;
    SoundPlaybackID     m_attackSoundID      = MISSING_SOUND_ID;

#pragma region Gold
public:
    bool        IsOnBench();
    float       GetScaleForLevel() const;
    std::string m_team;
    int         m_level = 1;
#pragma endregion
};

//-----------------------------------------------------------------------------------------------
typedef std::vector< Actor* > ActorList;
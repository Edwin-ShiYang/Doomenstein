#include "Game/AIController.hpp"
#include "Game/Map.hpp"
#include "Game/ActorDefinition.hpp"

#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Math/MathUtils.hpp"

//-----------------------------------------------------------------------------------------------
AIController::AIController( Map* map, ActorHandle const& actorHandle )
    : Controller( map, actorHandle )
{
}

//-----------------------------------------------------------------------------------------------
AIController::~AIController()
{
}

//-----------------------------------------------------------------------------------------------
void AIController::Update()
{
    Actor* actor = GetActor();
    if ( !actor )
    {
        return;
    }
    if ( !m_targetActorHandle.IsValid() )
    {
        m_targetActorHandle = m_map->GetClosestVisibleEnemy( actor );
    }

    Actor* targetActor = m_map->GetActorByHandle( m_targetActorHandle );
    if ( !targetActor )
    {
        m_targetActorHandle = ActorHandle::INVALID;
        return;
    }

    float                   distance2D       = GetDistanceXY3D( targetActor->m_position, actor->m_position );
    Weapon                  equippedWeapon   = actor->m_weapons[ actor->m_equipedWeaponIndex ];
    WeaponDefinition const& weaponDefinition = equippedWeapon.GetDef();
    float                   speed            = actor->m_definition->m_runSpeed;

    if ( distance2D <= weaponDefinition.m_meleeRange )
    {
        speed = 0.0f;
        actor->Attack();
    }

    actor->TurnInDirection( targetActor );
    Vec2 forwardDir = Vec2::MakeFromPolarDegrees( actor->m_orientation.m_yawDegrees );
    actor->MoveInDirection( Vec3( forwardDir.x, forwardDir.y, 0.f ), speed );
}

//-----------------------------------------------------------------------------------------------
void AIController::DamagedBy( ActorHandle targetActorHandle )
{
    m_targetActorHandle = targetActorHandle;
}

//-----------------------------------------------------------------------------------------------
void AIController::RunAutoChessAI()
{
    Actor* self = GetActor();
    if ( !self )
    {
        return;
    }

    if ( self->IsOnBench() )
    {
        return;
    }

    if ( !m_map->m_isBattlePhase )
    {
        return;
    }

    if ( !m_targetActorHandle.IsValid() )
    {
        Actor* newTargetActor = FindClosestTarget( self );
        if ( !newTargetActor )
        {
            return;
        }

        m_targetActorHandle = newTargetActor->m_handle;
    }

    Actor* targetActor = m_map->GetActorByHandle( m_targetActorHandle );
    if ( !targetActor || targetActor->m_isDead )
    {
        m_targetActorHandle = ActorHandle::INVALID;
        return;
    }

    if ( targetActor->m_team == self->m_team ||
         targetActor->m_definition->m_faction == "NEUTRAL" ||
         targetActor->m_definition->m_faction == "Marine" )
    {
        m_targetActorHandle = ActorHandle::INVALID;
        return;
    }

    Vec2  selfPosXY   = Vec2( self->m_position.x, self->m_position.y );
    Vec2  targetPosXY = Vec2( targetActor->m_position.x, targetActor->m_position.y );

    float distance2D = GetDistance2D( targetPosXY, selfPosXY );

    float speed = self->m_definition->m_walkSpeed;

    if ( distance2D <= self->m_definition->m_attackRange )
    {
        speed = 0.f;
        self->Attack();
    }

    Vec2 moveDir = Vec2::ZERO;
    if ( distance2D > 0.f )
    {
        moveDir = ( targetPosXY - selfPosXY ).GetNormalized();
    }

    self->TurnInDirection( targetActor );
    self->MoveInDirection( Vec3( moveDir.x, moveDir.y, 0.f ), speed );
}

//-----------------------------------------------------------------------------------------------
Actor* AIController::FindClosestTarget( Actor* actor )
{
    Actor* closestTarget          = nullptr;
    float  closestDistanceSquared = FLT_MAX;
    Vec2   selfPositionXY         = Vec2( actor->m_position.x, actor->m_position.y );

    for ( int actorIndex = 0; actorIndex < static_cast< int >( m_map->m_actors.size() ); ++actorIndex )
    {
        Actor* target = m_map->m_actors[ actorIndex ];
        if ( !target )
        {
            continue;
        }

        if ( target->IsOnBench() )
        {
            continue;
        }

        if ( target == actor )
        {
            continue;
        }

        if ( target->m_definition->m_faction == "NEUTRAL" )
        {
            continue;
        }

        if ( target->m_team == actor->m_team )
        {
            continue;
        }

        if ( target->m_definition->m_faction == "Marine" )
        {
            continue;
        }

        Vec2  targetPositionXY = Vec2( target->m_position.x, target->m_position.y );
        float distanceSquared  = GetDistanceSquared2D( targetPositionXY, selfPositionXY );
        if ( distanceSquared < closestDistanceSquared )
        {
            closestTarget          = target;
            closestDistanceSquared = distanceSquared;
        }
    }

    return closestTarget;
}
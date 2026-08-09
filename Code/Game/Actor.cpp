#include "Game/Actor.hpp"
#include "Game/Map.hpp"
#include "Game/Game.hpp"
#include "Game/ActorDefinition.hpp"
#include "Game/AIController.hpp"
#include "Game/SpriteAnimationGroupDefinition.hpp"
#include "Game/App.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Core/Clock.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Renderer/SpriteAnimDefinition.hpp"
#include "AnimationComponent.hpp"

//-----------------------------------------------------------------------------------------------
Actor::Actor( ActorDefinition const* definition, ActorHandle const& actorHandle, SpawnInfo const& spawnInfo, Map* owner, Rgba8 const& color /*= Rgba8::WHITE */ )
    : m_definition( definition )
    , m_health( definition->m_health )
    , m_visible( definition->m_visible )
    , m_handle( actorHandle )
    , m_position( spawnInfo.m_position )
    , m_orientation( spawnInfo.m_orientation )
    , m_map( owner )
    , m_color( color )
    , m_animationComponent( new AnimationComponent( this, m_map->m_game->m_clock ) )
{
    if ( !m_definition->m_isChess )
    {
        m_texture = &definition->m_spriteSheet->GetTexture();
    }

    if ( definition->m_visible )
    {
        if ( m_definition->m_name == "PlasmaProjectile" )
        {
            m_animationComponent->m_currentState = AnimState::Walk;  // #todo
        }

        if ( m_definition->m_dieOnSpawn )
        {
            m_isDead   = true;
            m_lifeSpan = m_definition->m_corpseLifetime;
        }

        if ( m_definition->m_faction != "NEUTRAL" )
        {
            Vec3 start = Vec3( 0.0f, 0.0f, 0.0f );
            Vec3 end   = Vec3( 0.0f, 0.0f, 0.02f );
            AddVertsForCylinder3D( m_vertexes, start, end, definition->m_physicsRadius, Rgba8::WHITE, AABB2::ZERO_TO_ONE, 16 );
        }

        //Vec3 start = Vec3( 0.0f, 0.0f, 0.0f );
        //Vec3 end = Vec3( 0.0f, 0.0f, definition->m_physicsHeight );
        //AddVertsForCylinder3D( m_vertexes, start, end, definition->m_physicsRadius, Rgba8::WHITE, AABB2::ZERO_TO_ONE, 16 );
        //if ( definition->m_faction != "NEUTRAL" )
        //{
        //	Vec3 coneStart = Vec3( definition->m_physicsRadius, 0.0f, definition->m_eyeHeight - 0.03f );
        //	Vec3 coneEnd = Vec3( definition->m_physicsRadius + 0.1f, 0.0f, definition->m_eyeHeight - 0.03f );
        //	AddVertsForCone3D( m_vertexes, coneStart, coneEnd, 0.1f, Rgba8::WHITE, AABB2::ZERO_TO_ONE, 16 );
        //}
    }

    InitializeWeapons();
    InitializeController();
}

//-----------------------------------------------------------------------------------------------
Actor::~Actor()
{
    delete m_aiController;
    m_aiController = nullptr;

    delete m_animationComponent;
    m_animationComponent = nullptr;
}

//-----------------------------------------------------------------------------------------------
void Actor::Update()
{
    g_engine->m_audio->SetSoundPosition( m_hurtSoundID, m_position );
    g_engine->m_audio->SetSoundPosition( m_attackSoundID, m_position );

    float deltaSeconds = static_cast< float >( m_map->m_game->m_clock->GetDeltaSeconds() );
    if ( m_isDead )
    {
        m_lifeSpan -= deltaSeconds;
        if ( m_lifeSpan <= 0.f )
        {
            m_isDestroyed = true;
        }
    }
    else if ( m_definition->m_aiEnabled )
    {
        AIController* aiController = dynamic_cast< AIController* >( m_controller );
        if ( aiController )
        {
            aiController->Update();
        }
    }

    if ( m_refireTime > 0.f )
    {
        m_refireTime -= deltaSeconds;
    }

    UpdatePhysics();
    m_animationComponent->Update();
}

//-----------------------------------------------------------------------------------------------
SpriteDefinition const& Actor::GetAnimationByName( std::string const& name, Vec3 const& direction, float time ) const
{
    SpriteAnimationGroupDefinition* spriteAnimationGroupDefinition = m_definition->GetSpriteAnimationGroupDefinitionByName( name );
    SpriteAnimDefinition const&     spriteAnimDefinition           = spriteAnimationGroupDefinition->GetAnimationForDirection( direction );
    return spriteAnimDefinition.GetSpriteDefAtTime( time );
}

//-----------------------------------------------------------------------------------------------
void Actor::Render( Camera* camera ) const
{
    PlayerController* playerController = dynamic_cast< PlayerController* >( m_controller );
    if ( playerController && playerController->m_worldCamera == camera && playerController->m_cameraMode == CameraMode::Actor )
    {
        return;
    }

    Mat44 modelToWorldTransform = GetModelToWorldTransform();
    g_engine->m_render->SetRasterizerMode( RasterizerMode::WIREFRAME_CULL_BACK );
    if ( m_team == "player1" )
    {
        g_engine->m_render->SetModelConstants( modelToWorldTransform, Rgba8::BLUE );
    }
    else
    {
        g_engine->m_render->SetModelConstants( modelToWorldTransform, Rgba8::RED );
    }
    g_engine->m_render->DrawVertexArray( m_vertexes );
    g_engine->m_render->SetRasterizerMode( RasterizerMode::SOLID_CULL_BACK );

    Vec3                  cameraToActor             = m_position - camera->GetPosition();
    Vec2                  cameraToActorXYNormalized = Vec2( cameraToActor.x, cameraToActor.y ).GetNormalized();

    Mat44                 modelToWorldOrthonormalInverse = GetModelToWorldTransform().GetOrthonormalInverse();
    Vec3                  direction                      = modelToWorldOrthonormalInverse.TransformVectorQuantity3D( Vec3( cameraToActorXYNormalized.x, cameraToActorXYNormalized.y, 0.f ) );
    std::vector< Vertex > billboardVerts;

    if ( !m_definition->m_isChess && m_definition->m_renderRounded )
    {
        SpriteDefinition const& spriteDefinition = m_animationComponent->GetCurrentSpriteDef( direction );
        AABB2                   UVs              = spriteDefinition.GetUVs();
        AddVertsForBillboard( billboardVerts, UVs );
        g_engine->m_render->BindTexture( m_texture );
    }
    else
    {
        SpriteDefinition const& spriteDefinition = m_animationComponent->GetCurrentSpriteDef( direction );
        AABB2                   UVs              = spriteDefinition.GetUVs();
        AddVertsForBillboard( billboardVerts, UVs );
        g_engine->m_render->BindTexture( &spriteDefinition.GetTexture() );
    }

    Mat44 billboardTransform;

    billboardTransform = GetBillboard( m_definition->m_billboardType, camera->GetCameraToWorldTransform(), m_position );

    g_engine->m_render->BindShader( m_definition->m_shader );

    g_engine->m_render->SetModelConstants( billboardTransform, m_color );
    g_engine->m_render->DrawVertexArray( billboardVerts );

    g_engine->m_render->BindShader( g_engine->m_render->m_defaultShader );
    g_engine->m_render->BindTexture( nullptr );
}

//-----------------------------------------------------------------------------------------------
Mat44 Actor::GetModelToWorldTransform() const
{
    Mat44 modelToWorldTransform;

    float yawDegrees = m_orientation.m_yawDegrees;
    Mat44 rotation;
    rotation.AppendZRotation( yawDegrees );

    modelToWorldTransform.AppendTranslation3D( m_position );
    modelToWorldTransform.Append( rotation );

    return modelToWorldTransform;
}

//-----------------------------------------------------------------------------------------------
Vec2 Actor::GetPositionXY() const
{
    return Vec2( m_position.x, m_position.y );
}

//-----------------------------------------------------------------------------------------------
void Actor::SetPositionXY( Vec2 const& centerXY )
{
    m_position.x = centerXY.x;
    m_position.y = centerXY.y;
}

//-----------------------------------------------------------------------------------------------
void Actor::OnPossessed( PlayerController* playerControler )
{
    if ( m_definition->m_canBePossessed )
    {
        m_controller = playerControler;
    }
}

//-----------------------------------------------------------------------------------------------
void Actor::OnUnpossessed()
{
    if ( m_definition->m_aiEnabled )
    {
        m_controller = m_aiController;
    }
    else
    {
        m_controller = nullptr;
    }
}

//-----------------------------------------------------------------------------------------------
void Actor::OnCollide( Actor* other )
{
    bool       dieOnCollide    = m_definition->m_dieOnCollide;
    FloatRange damageOnCollide = m_definition->m_damageOnCollide;

    if ( dieOnCollide )
    {
        m_isDead   = true;
        m_velocity = Vec3::ZERO;
        m_lifeSpan = m_definition->m_corpseLifetime;
    }

    if ( !other )
    {
        return;
    }

    if ( damageOnCollide.m_min > 0.f )
    {
        float damage = g_rng.RollRandomFloatInRange( damageOnCollide.m_min, damageOnCollide.m_max );
        if ( other->TakeDamage( static_cast< int >( damage ) ) )
        {
            AIController* aiController = dynamic_cast< AIController* >( other->m_controller );
            if ( aiController )
            {
                aiController->DamagedBy( m_owner->m_handle );
            }
        }
    }

    if ( m_definition->m_isChess )
    {
        return;
    }

    float impulse = other->m_definition->m_impulseOnCollide;
    if ( impulse > 0.f )
    {
        Vec3 otherForward = other->m_orientation.GetForwardDir_IFwd_JLeft_KUp();
        Vec3 impulseForce = otherForward * impulse;

        AddImpulse( impulseForce );
    }
}

//-----------------------------------------------------------------------------------------------
void Actor::Attack()
{
    WeaponDefinition weaponDefinition = m_weapons[ m_equipedWeaponIndex ].GetDef();
    if ( m_refireTime <= 0.f )
    {
        m_animationComponent->SetState( AnimState::Attack );
        m_attackSoundID = m_map->m_game->Play3DSoundOnce(
            weaponDefinition.m_soundFilePath,
            m_position );

        Weapon& weapon = m_weapons[ m_equipedWeaponIndex ];
        weapon.Fire( this );

        if ( m_definition->m_isChess )
        {
            m_refireTime = m_definition->m_refireTime;
        }
        else
        {
            m_refireTime = weaponDefinition.m_refireTime;
        }
    }
}

//-----------------------------------------------------------------------------------------------
void Actor::EquipWeapon( int weaponIndex )
{
    m_equipedWeaponIndex = weaponIndex;
}

//-----------------------------------------------------------------------------------------------
bool Actor::IsEnemy( Actor* targetActor )
{
    return targetActor->m_definition->m_faction != m_definition->m_faction && targetActor->m_definition->m_faction != "NEUTRAL";
}

//-----------------------------------------------------------------------------------------------
bool Actor::IsOwner( Actor* other )
{
    return this == other->m_owner;
}

//-----------------------------------------------------------------------------------------------
void Actor::TurnInDirection( Actor* targetActor )
{
    float deltaSeconds = static_cast< float >( m_map->m_game->m_clock->GetDeltaSeconds() );

    Vec2  positionXY  = Vec2( m_position.x, m_position.y );
    Vec2  targetPosXY = Vec2( targetActor->m_position.x, targetActor->m_position.y );

    float turnSpeed       = m_definition->m_turnSpeed;
    float goalOrientation = ( targetPosXY - positionXY ).GetOrientationDegrees();

    m_orientation.m_yawDegrees = GetTurnedTowardDegrees( m_orientation.m_yawDegrees, goalOrientation, turnSpeed * deltaSeconds );
}

//-----------------------------------------------------------------------------------------------
void Actor::UpdatePhysics()
{
    if ( !m_definition->m_simulated )
    {
        return;
    }

    float deltaSeconds = static_cast< float >( m_map->m_game->m_clock->GetDeltaSeconds() );
    float drag         = m_definition->m_drag;

    AddForce( drag * -m_velocity );

    m_position += m_velocity * deltaSeconds;
    m_velocity += m_acceleration * deltaSeconds;
    m_acceleration = Vec3::ZERO;

    if ( !m_definition->m_flying )
    {
        m_position.z = 0.0f;
    }
}

//-----------------------------------------------------------------------------------------------
void Actor::MoveInDirection( Vec3 direction, float speed )
{
    float drag = m_definition->m_drag;
    AddForce( direction * speed * drag );
}

//-----------------------------------------------------------------------------------------------
void Actor::AddForce( Vec3 force )
{
    m_acceleration += force;
}

//-----------------------------------------------------------------------------------------------
void Actor::AddImpulse( Vec3 impulse )
{
    m_velocity += impulse;
}

//-----------------------------------------------------------------------------------------------
bool Actor::TakeDamage( int damage, Actor* instigator )
{
    if ( m_health > 0 )
    {
        if ( m_definition->m_faction != "NEUTRAL" )
        {
            m_animationComponent->SetState( AnimState::Hurt );
            m_hurtSoundID = m_map->m_game->Play3DSoundOnce(
                m_definition->GetSoundByName( "Hurt" ),
                m_position );
        }

        m_health -= damage;
        if ( m_health <= 0 )
        {
            m_isDead                           = true;
            m_lifeSpan                         = m_definition->m_corpseLifetime;
            PlayerController* playerController = dynamic_cast< PlayerController* >( m_controller );
            if ( playerController && instigator )
            {
                playerController->m_deathCount++;
                playerController->KilledBy( instigator->m_handle );
            }

            // Spawn a coin
            /*	if ( m_definition->m_faction != "NEUTRAL" )
			{
				SpawnInfo spawnInfo;
				spawnInfo.m_name = "Coin";
				spawnInfo.m_position = m_position;
				m_map->SpawnActor( spawnInfo );
			}*/
        }

        return true;
    }
    return false;
}

//-----------------------------------------------------------------------------------------------
void Actor::AddVertsForBillboard( std::vector< Vertex >& billboardVerts, AABB2 const& UVs ) const
{
    float halfX = m_definition->m_size.x * 0.5f;
    float halfU = ( UVs.m_maxs.x + UVs.m_mins.x ) * 0.5f;

    AABB2 leftQuadBounds  = AABB2( Vec2( 0.f, 0.f ), Vec2( halfX, m_definition->m_size.y ) );
    AABB2 rightQuadBounds = AABB2( Vec2( halfX, 0.f ), m_definition->m_size );

    AABB2 leftUVs  = AABB2( UVs.m_mins.x, UVs.m_mins.y, halfU, UVs.m_maxs.y );
    AABB2 rightUVs = AABB2( halfU, UVs.m_mins.y, UVs.m_maxs.x, UVs.m_maxs.y );

    AddVertsForQuad2D( billboardVerts, leftQuadBounds, Rgba8::WHITE, leftUVs );
    AddVertsForQuad2D( billboardVerts, rightQuadBounds, Rgba8::WHITE, rightUVs );
    AddVertsAtOriginXForward( billboardVerts, AABB2( leftQuadBounds.m_mins, rightQuadBounds.m_maxs ), m_definition->m_pivot );

    if ( !m_definition->m_renderLit )
    {
        return;
    }

    Vec3 u      = ( billboardVerts[ 1 ].m_position - billboardVerts[ 0 ].m_position ).GetNormalized();
    Vec3 v      = ( billboardVerts[ 5 ].m_position - billboardVerts[ 0 ].m_position ).GetNormalized();
    Vec3 normal = CrossProduct3D( u, v ).GetNormalized();

    billboardVerts[ 0 ].m_normal = -u;
    billboardVerts[ 1 ].m_normal = normal;
    billboardVerts[ 2 ].m_normal = normal;

    billboardVerts[ 3 ].m_normal = -u;
    billboardVerts[ 4 ].m_normal = normal;
    billboardVerts[ 5 ].m_normal = -u;

    billboardVerts[ 6 ].m_normal = normal;
    billboardVerts[ 7 ].m_normal = u;
    billboardVerts[ 8 ].m_normal = u;

    billboardVerts[ 9 ].m_normal  = normal;
    billboardVerts[ 10 ].m_normal = u;
    billboardVerts[ 11 ].m_normal = normal;
}

//-----------------------------------------------------------------------------------------------
void Actor::InitializeWeapons()
{
    for ( int weaponIndex = 0; weaponIndex < static_cast< int >( m_definition->m_weaponNames.size() ); ++weaponIndex )
    {
        std::string             weaponName       = m_definition->m_weaponNames[ weaponIndex ];
        WeaponDefinition const* weaponDefinition = WeaponDefinition::GetByName( weaponName );
        m_weapons.emplace_back( Weapon( weaponDefinition ) );
    }
}

//-----------------------------------------------------------------------------------------------
void Actor::InitializeController()
{
    if ( m_definition->m_aiEnabled )
    {
        m_aiController = new AIController( m_map, m_handle );
        m_controller   = m_aiController;
    }
}

//-----------------------------------------------------------------------------------------------
bool Actor::IsOnBench()
{
    return m_position.y < 1.f || m_position.y > 9.f;
}

//-----------------------------------------------------------------------------------------------
float Actor::GetScaleForLevel() const
{
    if ( m_level == 2 )
    {
        return 1.50f;
    }

    if ( m_level == 3 )
    {
        return 2.0f;
    }

    return 1.0f;
}
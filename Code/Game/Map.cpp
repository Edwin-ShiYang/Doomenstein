#include "Game/Map.hpp"
#include "Game/Actor.hpp"
#include "Game/SpawnInfo.hpp"
#include "Game/Game.hpp"
#include "Game/ActorDefinition.hpp"

#include "Game/MapDefinition.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Renderer/SpriteSheet.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Renderer/VertexBuffer.hpp"
#include "Engine/Renderer/IndexBuffer.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/FileUtils.hpp"
#include "Engine/Math/RaycastUtils.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Renderer/DebugRenderSystem.hpp"
#include "Engine/Core/Clock.hpp"
#include "ImageButton.hpp"
#include "CardDefinition.hpp"
#include "MapProp.hpp"
#include "App.hpp"
#include "GameCommon.hpp"

//-----------------------------------------------------------------------------------------------
Map::Map( Game* game, MapDefinition const* definition )
    : m_game( game )
    , m_definition( definition )
    , m_texture( definition->m_spriteSheetTexture )
    , m_shader( definition->m_shader )
    , m_dimensions( definition->m_image.GetDimensions() )

{
    m_terrainSpriteSheet = new SpriteSheet( *definition->m_spriteSheetTexture, definition->m_spriteSheetCellCount );
    CreateTiles();
    CreateGeometry();
    CreateBuffers();

    SpawnActors( "Demon" );
}

//-----------------------------------------------------------------------------------------------
Map::~Map()
{
    delete m_terrainSpriteSheet;
    m_terrainSpriteSheet = nullptr;

    delete m_indexBuffer;
    m_indexBuffer = nullptr;

    delete m_vertexBuffer;
    m_vertexBuffer = nullptr;

    m_definition = nullptr;

    DestroyedActors();

    DestroyProps();
}

//-----------------------------------------------------------------------------------------------
void Map::CreateTiles()
{
    Image mapImage = m_definition->m_image;
    GUARANTEE_OR_DIE( mapImage.GetRawData(), Stringf( "Map::CreateTiles - Image is null !" ) );
    IntVec2 dimensions = mapImage.GetDimensions();

    for ( int y = 0; y < dimensions.y; ++y )
    {
        for ( int x = 0; x < dimensions.x; ++x )
        {
            Rgba8                 color = mapImage.GetTexelColor( IntVec2( x, y ) );

            TileDefinition const* tileDef = TileDefinition::GetByImagePixelColor( color );
            GUARANTEE_OR_DIE( tileDef, Stringf( "Map::CreateTiles - tileDef is null !" ) );

            Tile tile     = Tile( tileDef, IntVec2( x, y ) );
            tile.m_bounds = AABB3( x, y, 0, x + 1, y + 1, 1 );
            m_tiles.push_back( tile );
        }
    }
}

//-----------------------------------------------------------------------------------------------
void Map::CreateGeometry()
{
    for ( int tileIndex = 0; tileIndex < static_cast< int >( m_tiles.size() ); ++tileIndex )
    {
        Tile                  tile    = m_tiles[ tileIndex ];
        TileDefinition const& tileDef = tile.GetDef();

        if ( tile.IsSolid() )
        {
            if ( tileDef.m_wallSpriteCoords != IntVec2::INVALID )
            {
                AABB2 wallUVs = m_terrainSpriteSheet->GetSpriteUVs( tileDef.m_wallSpriteCoords );
                AddGeometryForWall( tile.m_bounds, wallUVs );
            }
        }
        else
        {
            if ( tileDef.m_floorSpriteCoords != IntVec2::INVALID )
            {
                AABB2 floorUVs = m_terrainSpriteSheet->GetSpriteUVs( tileDef.m_floorSpriteCoords );
                AddGeometryForFloor( tile.m_bounds, floorUVs );
            }

            if ( tileDef.m_ceilingSpriteCoords != IntVec2::INVALID )
            {
                AABB2 ceilingUVs = m_terrainSpriteSheet->GetSpriteUVs( tileDef.m_ceilingSpriteCoords );
                AddGeometryForCeiling( tile.m_bounds, ceilingUVs );
            }
        }
    }
}

//-----------------------------------------------------------------------------------------------
void Map::CreateBuffers()
{
    // vertex bufferF
    unsigned int vertexBufferStride = sizeof( Vertex );
    unsigned int vertexBufferSize   = static_cast< unsigned int >( m_vertexes.size() ) * vertexBufferStride;
    m_vertexBuffer                  = g_engine->m_render->CreateVertexBuffer( vertexBufferSize, vertexBufferStride );

    // index buffer
    unsigned int indexBufferStride = sizeof( unsigned int );
    unsigned int infexBufferSize   = static_cast< unsigned int >( m_indexes.size() ) * indexBufferStride;
    m_indexBuffer                  = g_engine->m_render->CreateIndexBuffer( infexBufferSize, indexBufferStride );

    g_engine->m_render->CopyCPUToGPU( m_vertexes.data(), static_cast< unsigned int >( m_vertexes.size() ) * sizeof( Vertex ), m_vertexBuffer );
    g_engine->m_render->CopyCPUToGPU( m_indexes.data(), static_cast< unsigned int >( m_indexes.size() ) * sizeof( unsigned int ), m_indexBuffer );
}

//-----------------------------------------------------------------------------------------------
void Map::AddGeometryForWall( AABB3 const& bounds, AABB2 const& UVs )
{
    Vec3 BL, BR, TR, TL;

    // +x
    BL = Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z );
    BR = Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z );
    TR = Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_maxs.z );
    TL = Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z );
    AddVertsForQuad3D( m_vertexes, m_indexes, BL, BR, TR, TL, Rgba8::WHITE, UVs );

    // -x
    BL = Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z );
    BR = Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_mins.z );
    TR = Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z );
    TL = Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z );
    AddVertsForQuad3D( m_vertexes, m_indexes, BL, BR, TR, TL, Rgba8::WHITE, UVs );

    // +y
    BL = Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z );
    BR = Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z );
    TR = Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z );
    TL = Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_maxs.z );
    AddVertsForQuad3D( m_vertexes, m_indexes, BL, BR, TR, TL, Rgba8::WHITE, UVs );

    // -y
    BL = Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_mins.z );
    BR = Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z );
    TR = Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z );
    TL = Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z );
    AddVertsForQuad3D( m_vertexes, m_indexes, BL, BR, TR, TL, Rgba8::WHITE, UVs );
}

//-----------------------------------------------------------------------------------------------
void Map::AddGeometryForFloor( AABB3 const& bounds, AABB2 const& UVs )
{
    Vec3 BL = Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_mins.z );
    Vec3 BR = Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z );

    Vec3 TR = Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z );
    Vec3 TL = Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z );
    AddVertsForQuad3D( m_vertexes, m_indexes, BL, BR, TR, TL, Rgba8::WHITE, UVs );
}

//-----------------------------------------------------------------------------------------------
void Map::AddGeometryForCeiling( AABB3 const& bounds, AABB2 const& UVs )
{
    Vec3 BL = Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z );
    Vec3 BR = Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_maxs.z );

    Vec3 TR = Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z );
    Vec3 TL = Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z );
    AddVertsForQuad3D( m_vertexes, m_indexes, BL, BR, TR, TL, Rgba8::WHITE, UVs );
}

//-----------------------------------------------------------------------------------------------
bool Map::IsPositionInBounds( Vec3 const& position ) const
{
    if ( position.z < 0.f || position.z > 1.f )
    {
        return false;
    }

    int x = RoundDownToInt( position.x );
    int y = RoundDownToInt( position.y );

    return ( x >= 0 && x < m_dimensions.x && y >= 0 && y < m_dimensions.y );
}

//-----------------------------------------------------------------------------------------------
bool Map::AreCoordsInBounds( int x, int y ) const
{
    return ( x >= 0 && x < m_dimensions.x && y >= 0 && y < m_dimensions.y );
}

//-----------------------------------------------------------------------------------------------
Tile const* Map::GetTile( int x, int y ) const
{
    if ( AreCoordsInBounds( x, y ) )
    {
        int tileIndex = y * m_dimensions.x + x;
        return &m_tiles[ tileIndex ];
    }
    return nullptr;
}

//-----------------------------------------------------------------------------------------------
void Map::Update()
{
    UpdateActors();
    CollideActors();
    CollideActorsWithMap();
    DeleteDestroyedActors();
    RespawnPlayers();

    if ( m_game->GetJoinedPlayerCount() < 2 )
    {
        DebugPossessNext();
    }
}

//-----------------------------------------------------------------------------------------------
void Map::UpdateActors()
{
    for ( int actorIndex = 0; actorIndex < static_cast< int >( m_actors.size() ); ++actorIndex )
    {
        Actor* actor = m_actors[ actorIndex ];
        if ( actor )
        {
            actor->Update();
        }
    }
}

//-----------------------------------------------------------------------------------------------
void Map::SpawnActors( std::string const& name )
{
    std::vector< SpawnInfo > spawnInfos = GetSpawnInfosByName( name );
    for ( int spawnInfoIndex = 0; spawnInfoIndex < static_cast< int >( spawnInfos.size() ); ++spawnInfoIndex )
    {
        SpawnInfo spawnInfo = spawnInfos[ spawnInfoIndex ];
        SpawnActor( spawnInfo );
    }
}

//-----------------------------------------------------------------------------------------------
Actor* Map::SpawnActor( SpawnInfo const& spawnInfo )
{
    ActorHandle            actorHandle = CreateActorHandle();

    ActorDefinition const* actorDef = ActorDefinition::GetByName( spawnInfo.m_name );
    GUARANTEE_OR_DIE( actorDef, Stringf( "Map::SpawnActor - actorDef is null" ) );

    Actor* actor = new Actor( actorDef, actorHandle, spawnInfo, this );

    for ( int actorIndex = 0; actorIndex < static_cast< int >( m_actors.size() ); ++actorIndex )
    {
        if ( m_actors[ actorIndex ] == nullptr )
        {
            m_actors[ actorIndex ] = actor;
            return m_actors[ actorIndex ];
        }
    }

    m_actors.push_back( actor );
    return actor;
}

//-----------------------------------------------------------------------------------------------
void Map::SpawnPlayers()
{
    Vec3 usedPosition    = Vec3::ZERO;
    bool hasUsedPosition = false;

    for ( int playerIndex = 0; playerIndex < static_cast< int >( m_game->m_playerControllers.size() ); ++playerIndex )
    {
        PlayerController* playerController = m_game->m_playerControllers[ playerIndex ];
        if ( !playerController )
        {
            continue;
        }

        SpawnInfo spawnInfo = GetRandomSpawnInfo();
        while ( hasUsedPosition && spawnInfo.m_position == usedPosition )
        {
            spawnInfo = GetRandomSpawnInfo();
        }

        spawnInfo.m_name = "Marine";

        Actor* player                   = SpawnActor( spawnInfo );
        playerController->m_actorHandle = player->m_handle;
        playerController->m_map         = this;
        player->OnPossessed( playerController );

        usedPosition    = spawnInfo.m_position;
        hasUsedPosition = true;
    }
}

//-----------------------------------------------------------------------------------------------
SpawnInfo Map::GetRandomSpawnInfo()
{
    std::vector< SpawnInfo > spawnInfos      = GetSpawnInfosByName( "SpawnPoint" );
    int                      randIndex       = g_rng.RollRandomIntInRange( 0, static_cast< int >( spawnInfos.size() ) - 1 );
    SpawnInfo const&         randomSpawnInfo = spawnInfos[ randIndex ];

    return randomSpawnInfo;
}

//-----------------------------------------------------------------------------------------------
Actor* Map::GetActorByHandle( ActorHandle const handle ) const
{
    if ( handle == ActorHandle::INVALID )
    {
        return nullptr;
    }

    unsigned int actorIndex = handle.GetIndex();
    if ( actorIndex > static_cast< int >( m_actors.size() - 1 ) )
    {
        return nullptr;
    }

    Actor* const actor = m_actors[ actorIndex ];
    if ( !actor )
    {
        return nullptr;
    }

    return actor->m_handle == handle ? actor : nullptr;
}

//-----------------------------------------------------------------------------------------------
void Map::CollideActors()
{
    for ( int actorIndex = 0; actorIndex < static_cast< int >( m_actors.size() ); ++actorIndex )
    {
        for ( int otherActorIndex = actorIndex + 1; otherActorIndex < static_cast< int >( m_actors.size() ); ++otherActorIndex )
        {
            Actor* actorA = m_actors[ actorIndex ];
            Actor* actorB = m_actors[ otherActorIndex ];

            if ( !actorA || !actorB )
            {
                continue;
            }

            if ( actorA->m_isDead || actorB->m_isDead )
            {
                continue;
            }

            if ( actorA->IsOwner( actorB ) || actorB->IsOwner( actorA ) )
            {
                continue;
            }

            if ( actorA != actorB && CollideActors( actorA, actorB ) )
            {
                actorA->OnCollide( actorB );
                actorB->OnCollide( actorA );
            }
        }
    }
}

//-----------------------------------------------------------------------------------------------
bool Map::CollideActors( Actor* actorA, Actor* actorB )
{
    GUARANTEE_OR_DIE( actorA && actorB, Stringf( "Map::CollideActors - Actor or ActorB is null" ) );
    bool didPushOut = false;

    bool doesPushOutofEachOther = actorA->m_definition->m_collidesWithActors && actorB->m_definition->m_collidesWithActors;
    if ( doesPushOutofEachOther )
    {
        Vec2       actorAPositionXY = actorA->GetPositionXY();
        Vec2       actorBPositionXY = actorB->GetPositionXY();

        float      actorAPhysicsRadius = actorA->m_definition->m_physicsRadius;
        float      actorBPhysicsRadius = actorB->m_definition->m_physicsRadius;

        float      actorAPhysicsHeight = actorA->m_definition->m_physicsHeight;
        float      actorBPhysicsHeight = actorB->m_definition->m_physicsHeight;

        FloatRange actorAMinMaxZ = FloatRange( actorA->m_position.z, actorA->m_position.z + actorAPhysicsHeight );
        FloatRange actorBMinMaxZ = FloatRange( actorB->m_position.z, actorB->m_position.z + actorBPhysicsHeight );

        if ( PushZCylinderOutofEachOther3D( actorAPositionXY, actorAPhysicsRadius, actorAMinMaxZ, actorBPositionXY, actorBPhysicsRadius, actorBMinMaxZ ) )
        {
            actorA->SetPositionXY( actorAPositionXY );
            actorB->SetPositionXY( actorBPositionXY );
            didPushOut = true;
        }
    }
    else
    {
        Actor*     mobileActor = !actorA->m_definition->m_collidesWithActors ? actorA : actorB;
        Actor*     staticActor = actorA->m_definition->m_collidesWithActors ? actorA : actorB;

        Vec2       mobileActorPositionXY = mobileActor->GetPositionXY();
        Vec2       staticActorPositionXY = staticActor->GetPositionXY();

        float      mobileActorPhysicsRadius = mobileActor->m_definition->m_physicsRadius;
        float      staticActorPhysicsRadius = staticActor->m_definition->m_physicsRadius;

        float      mobileActorHeight = mobileActor->m_definition->m_physicsHeight;
        float      staticActorHeight = staticActor->m_definition->m_physicsHeight;

        FloatRange mobileActorMinMaxZ = FloatRange( mobileActor->m_position.z, mobileActor->m_position.z + mobileActorHeight );
        FloatRange staticActorMinMaxZ = FloatRange( staticActor->m_position.z, staticActor->m_position.z + staticActorHeight );

        if ( PushZCylinderOutofFixedZCylinder3D( mobileActorPositionXY, mobileActorPhysicsRadius, mobileActorMinMaxZ, staticActorPositionXY, staticActorPhysicsRadius, staticActorMinMaxZ ) )
        {
            mobileActor->SetPositionXY( mobileActorPositionXY );
            staticActor->SetPositionXY( staticActorPositionXY );
            didPushOut = true;
        }
    }
    return didPushOut;
}

//-----------------------------------------------------------------------------------------------
void Map::CollideActorsWithMap()
{
    for ( int actorIndex = 0; actorIndex < static_cast< int >( m_actors.size() ); ++actorIndex )
    {
        Actor* actor = m_actors[ actorIndex ];
        if ( actor )
        {
            CollideActorWithMap( actor );
        }
    }
}

//-----------------------------------------------------------------------------------------------
void Map::CollideActorWithMap( Actor* actor )
{
    if ( !actor || actor->m_isDead || !actor->m_definition->m_collidesWithWorld )
    {
        return;
    }

    if ( PushActorOutOfWall( actor ) || PushActorOutOfFloorAndCeiling( actor ) )
    {
        actor->OnCollide( nullptr );
    }
}

//-----------------------------------------------------------------------------------------------
bool Map::PushActorOutOfWall( Actor* actor )
{
    bool          isPushedByWall = false;

    IntVec2       actorTileCoords = IntVec2( RoundDownToInt( actor->m_position.x ), RoundDownToInt( actor->m_position.y ) );

    IntVec2 const STEP_EAST  = IntVec2( 1, 0 );
    IntVec2 const STEP_WEST  = IntVec2( -1, 0 );
    IntVec2 const STEP_NORTH = IntVec2( 0, 1 );
    IntVec2 const STEP_SOUTH = IntVec2( 0, -1 );
    IntVec2 const STEP_NE    = IntVec2( 1, 1 );
    IntVec2 const STEP_NW    = IntVec2( -1, 1 );
    IntVec2 const STEP_SW    = IntVec2( -1, -1 );
    IntVec2 const STEP_SE    = IntVec2( 1, -1 );

    if ( PushActorOutOfTileIfSolid( actor, actorTileCoords + STEP_EAST ) )
    {
        isPushedByWall = true;
    };
    if ( PushActorOutOfTileIfSolid( actor, actorTileCoords + STEP_WEST ) )
    {
        isPushedByWall = true;
    };
    if ( PushActorOutOfTileIfSolid( actor, actorTileCoords + STEP_NORTH ) )
    {
        isPushedByWall = true;
    };
    if ( PushActorOutOfTileIfSolid( actor, actorTileCoords + STEP_SOUTH ) )
    {
        isPushedByWall = true;
    };

    if ( PushActorOutOfTileIfSolid( actor, actorTileCoords + STEP_NE ) )
    {
        isPushedByWall = true;
    };
    if ( PushActorOutOfTileIfSolid( actor, actorTileCoords + STEP_NW ) )
    {
        isPushedByWall = true;
    };
    if ( PushActorOutOfTileIfSolid( actor, actorTileCoords + STEP_SE ) )
    {
        isPushedByWall = true;
    };
    if ( PushActorOutOfTileIfSolid( actor, actorTileCoords + STEP_SW ) )
    {
        isPushedByWall = true;
    };

    return isPushedByWall;
}

//-----------------------------------------------------------------------------------------------
bool Map::PushActorOutOfTileIfSolid( Actor* actor, IntVec2 const& tileCoords )
{
    bool isPushedByTile = false;
    if ( !AreCoordsInBounds( tileCoords.x, tileCoords.y ) )
    {
        return false;
    }

    Tile const* tile = GetTile( tileCoords.x, tileCoords.y );
    if ( !tile->IsSolid() )
    {
        return false;
    }

    AABB2 tileBounds2D       = AABB2( tile->m_bounds.m_mins.x, tile->m_bounds.m_mins.y, tile->m_bounds.m_maxs.x, tile->m_bounds.m_maxs.y );
    Vec2  nearestPointOnTile = tileBounds2D.GetNearestPoint( actor->GetPositionXY() );

    Vec2  actorPositionXY = actor->GetPositionXY();
    isPushedByTile        = PushDiscOutOfFixedPoint2D( actorPositionXY, actor->m_definition->m_physicsRadius, nearestPointOnTile );
    actor->SetPositionXY( actorPositionXY );

    return isPushedByTile;
}

//-----------------------------------------------------------------------------------------------
bool Map::PushActorOutOfFloorAndCeiling( Actor* actor )
{
    bool isPushedByFloorAndCeiling = false;

    // pushed by floor
    if ( actor->m_position.z <= 0.f )
    {
        actor->m_position.z       = 0.0f;
        isPushedByFloorAndCeiling = true;
    }

    // pushed by ceiling
    if ( actor->m_position.z + actor->m_definition->m_physicsHeight >= 1.f )
    {
        float overlapZ            = actor->m_position.z + actor->m_definition->m_physicsHeight - 1.f;
        actor->m_position.z       = actor->m_position.z - overlapZ;
        isPushedByFloorAndCeiling = true;
    }

    return isPushedByFloorAndCeiling;
}

//-----------------------------------------------------------------------------------------------
void Map::DebugPossessNext()
{
    if ( g_engine->m_input->WasKeyJustPressed( 'N' ) && m_game->GetJoinedPlayerCount() < 2 )
    {
        PlayerController* playerController = m_game->m_playerControllers[ 0 ];

        if ( !playerController )
        {
            return;
        }

        unsigned int index = playerController->m_actorHandle.GetIndex();
        while ( true )
        {
            index++;
            if ( index > static_cast< int >( m_actors.size() - 1 ) ) index = 0;
            Actor* actor = m_actors[ index ];
            if ( actor && actor->m_definition->m_canBePossessed )
            {
                playerController->Possess( actor->m_handle );
                break;
            }
        }
    }
}

//-----------------------------------------------------------------------------------------------
void Map::RenderActors( Camera* camera ) const
{
    for ( int actorIndex = 0; actorIndex < static_cast< int >( m_actors.size() ); ++actorIndex )
    {
        Actor* actor = m_actors[ actorIndex ];
        if ( !actor )
        {
            continue;
        }

        /*	if ( !actor->m_visible && playerController->m_cameraMode == CameraMode::Actor )
			{
				continue;
			}*/

        actor->Render( camera );
    }
}

//-----------------------------------------------------------------------------------------------
void Map::DeleteDestroyedActors()
{
    for ( int actorIndex = 0; actorIndex < static_cast< int >( m_actors.size() ); ++actorIndex )
    {
        Actor* actor = m_actors[ actorIndex ];
        if ( !actor || !actor->m_isDestroyed )
        {
            continue;
        }

        for ( int playerIndex = 0; playerIndex < static_cast< int >( m_game->m_playerControllers.size() ); ++playerIndex )
        {
            PlayerController* playerController = m_game->m_playerControllers[ playerIndex ];
            if ( playerController && actor->m_handle == playerController->m_actorHandle )
            {
                playerController->m_actorHandle = ActorHandle::INVALID;
                actor->OnUnpossessed();
            }
        }

        delete actor;
        m_actors[ actorIndex ] = nullptr;
    }
}

//-----------------------------------------------------------------------------------------------
void Map::DestroyedActors()
{
    for ( int actorIndex = 0; actorIndex < static_cast< int >( m_actors.size() ); ++actorIndex )
    {
        Actor* actor = m_actors[ actorIndex ];
        if ( actor )
        {
            delete m_actors[ actorIndex ];
        }
    }
    m_actors.clear();
}

//-----------------------------------------------------------------------------------------------
void Map::RespawnPlayers()
{
    for ( int playerIndex = 0; playerIndex < static_cast< int >( m_game->m_playerControllers.size() ); ++playerIndex )
    {
        PlayerController* playerController = m_game->m_playerControllers[ playerIndex ];
        if ( !playerController || playerController->m_actorHandle != ActorHandle::INVALID )
        {
            continue;
        }

        SpawnInfo spawnInfo;
        bool      foundSpawn = false;

        for ( int attempt = 0; attempt < 100; ++attempt )
        {
            spawnInfo = GetRandomSpawnInfo();

            bool tooClose = false;

            for ( int otherPlayerIndex = 0; otherPlayerIndex < static_cast< int >( m_game->m_playerControllers.size() ); ++otherPlayerIndex )
            {
                PlayerController* otherPlayer = m_game->m_playerControllers[ otherPlayerIndex ];
                if ( !otherPlayer || otherPlayer == playerController )
                {
                    continue;
                }

                Actor* otherActor = otherPlayer->GetActor();
                if ( !otherActor || otherActor->m_isDead )
                {
                    continue;
                }

                float minDistance = 1.0f;
                if ( GetDistance2D( Vec2( spawnInfo.m_position.x, spawnInfo.m_position.y ), otherActor->GetPositionXY() ) < minDistance )
                {
                    tooClose = true;
                    break;
                }
            }

            if ( !tooClose )
            {
                foundSpawn = true;
                break;
            }
        }

        if ( !foundSpawn )
        {
            spawnInfo = GetRandomSpawnInfo();
        }

        spawnInfo.m_name = "Marine";

        Actor* player                   = SpawnActor( spawnInfo );
        playerController->m_actorHandle = player->m_handle;
        playerController->m_map         = this;
        player->OnPossessed( playerController );
    }
}

//-----------------------------------------------------------------------------------------------
RaycastResult Map::RaycastAll( Vec3 const& start, Vec3 const& direction, float distance, Actor* owner /*= nullptr */ ) const
{
    std::vector< RaycastResult > raycastResults;
    RaycastResult                raycastWorldXYResult    = RaycastWorldXY( start, direction, distance );
    RaycastResult                raycastWorldZResult     = RaycastWorldZ( start, direction, distance );
    RaycastResult                raycastWorldActorResult = RaycastWorldActors( start, direction, distance, owner );

    if ( raycastWorldXYResult.m_didImpact )
    {
        raycastResults.push_back( raycastWorldXYResult );
    }

    if ( raycastWorldZResult.m_didImpact )
    {
        raycastResults.push_back( raycastWorldZResult );
    }

    if ( raycastWorldActorResult.m_didImpact )
    {
        raycastResults.push_back( raycastWorldActorResult );
    }

    RaycastResult closestResult;
    closestResult.m_impactDistance = FLT_MAX;
    for ( int resultIndex = 0; resultIndex < static_cast< int >( raycastResults.size() ); ++resultIndex )
    {
        if ( raycastResults[ resultIndex ].m_impactDistance < closestResult.m_impactDistance )
        {
            closestResult = raycastResults[ resultIndex ];
        }
    }

    return closestResult;
}

//-----------------------------------------------------------------------------------------------
RaycastResult Map::RaycastWorldXY( Vec3 const& start, Vec3 const& direction, float distance ) const
{
    RaycastResult result;
    int           tileX       = static_cast< int >( floor( start.x ) );
    int           tileY       = static_cast< int >( floor( start.y ) );
    Tile const*   currentTile = GetTile( tileX, tileY );

    //  Check if the start position is in a solid tile
    if ( currentTile && currentTile->IsSolid() && start.z < 1.0f && start.z > 0.f )
    {
        result.m_impactPosition = start;
        result.m_didImpact      = true;
        result.m_impactNormal   = -direction;

        return result;
    }

    float directionX = fabsf( direction.x );
    float directionY = fabsf( direction.y );

    int   stepX = direction.x > 0 ? 1 : -1;
    int   stepY = direction.y > 0 ? 1 : -1;

    float tDeltaX = ( directionX == 0.f ) ? FLT_MAX : ( 1.0f / directionX );
    float tDeltaY = ( directionY == 0.f ) ? FLT_MAX : ( 1.0f / directionY );

    float nextBoundaryX = direction.x > 0.f ? static_cast< float >( floor( start.x ) ) + 1.f : static_cast< float >( floor( start.x ) );
    float nextBoundaryY = direction.y > 0.f ? static_cast< float >( floor( start.y ) ) + 1.f : static_cast< float >( floor( start.y ) );

    float tMaxX = ( directionX == 0.f ) ? FLT_MAX : ( ( nextBoundaryX - start.x ) / direction.x );
    float tMaxY = ( directionY == 0.f ) ? FLT_MAX : ( ( nextBoundaryY - start.y ) / direction.y );

    float t               = Math::Min( tMaxX, tMaxY );
    bool  isImpactOnWallX = false;

    while ( t < distance )
    {
        if ( tMaxX < tMaxY )
        {
            t               = tMaxX;
            tMaxX           = tMaxX + tDeltaX;
            tileX           = tileX + stepX;
            isImpactOnWallX = true;
        }
        else
        {
            t               = tMaxY;
            tMaxY           = tMaxY + tDeltaY;
            tileY           = tileY + stepY;
            isImpactOnWallX = false;
        }

        if ( AreCoordsInBounds( tileX, tileY ) )
        {
            Tile const* tile = GetTile( tileX, tileY );

            if ( tile && tile->IsSolid() )
            {
                Vec3 impactPos = start + ( direction * t );

                if ( impactPos.z >= 0.f && impactPos.z <= 1.f )
                {
                    result.m_impactDistance = t;
                    result.m_impactPosition = impactPos;
                    result.m_didImpact      = true;

                    if ( isImpactOnWallX )
                    {
                        result.m_impactNormal = Vec3( -static_cast< float >( stepX ), 0.f, 0.f );
                    }
                    else
                    {
                        result.m_impactNormal = Vec3( 0.f, -static_cast< float >( stepY ), 0.f );
                    }

                    return result;
                }
            }
        }
    }
    return result;
}

//-----------------------------------------------------------------------------------------------
RaycastResult Map::RaycastWorldZ( Vec3 const& start, Vec3 const& direction, float distance ) const
{
    RaycastResult result;
    float         t = 0.f;
    if ( direction.z > 0.f )
    {
        t                     = ( 1.0f - start.z ) / direction.z;
        result.m_impactNormal = Vec3::WORLD_DOWN;
    }
    else if ( direction.z < 0.f )
    {
        t                     = ( -start.z ) / direction.z;
        result.m_impactNormal = Vec3::WORLD_UP;
    }

    if ( t >= 0.001f && t <= distance )
    {
        Vec3 impactPosition = start + ( direction * t );
        impactPosition.z    = GetClamped( impactPosition.z, 0.f, 1.f );

        if ( !IsPositionInBounds( impactPosition ) )
        {
            return result;
        }

        result.m_impactPosition = impactPosition;
        result.m_didImpact      = true;
        result.m_impactDistance = t;
    }

    return result;
}

//-----------------------------------------------------------------------------------------------
RaycastResult Map::RaycastWorldFloor( Vec3 const& start, Vec3 const& direction, float distance ) const
{
    RaycastResult result;
    float         t = 0.f;

    if ( direction.z < 0.f )
    {
        t                     = ( -start.z ) / direction.z;
        result.m_impactNormal = Vec3::WORLD_UP;
    }

    if ( t >= 0.001f && t <= distance )
    {
        Vec3 impactPosition = start + ( direction * t );
        impactPosition.z    = 0.f;

        if ( !IsPositionInBounds( impactPosition ) )
        {
            return result;
        }

        result.m_impactPosition = impactPosition;
        result.m_didImpact      = true;
        result.m_impactDistance = t;
    }

    return result;
}

//-----------------------------------------------------------------------------------------------
RaycastResult Map::RaycastWorldActors( Vec3 const& start, Vec3 const& direction, float distance, Actor* owner /*= nullptr */ ) const
{
    RaycastResult closestResult;
    closestResult.m_impactDistance = FLT_MAX;

    for ( int actorIndex = 0; actorIndex < static_cast< int >( m_actors.size() ); ++actorIndex )
    {
        Actor* actor = m_actors[ actorIndex ];
        if ( actor && actor != owner )
        {
            RaycastResult3D result = RaycastVsCylinderZ3D( start, direction, distance, actor->GetPositionXY(), FloatRange( actor->m_position.z, actor->m_position.z + actor->m_definition->m_physicsHeight ), actor->m_definition->m_physicsRadius );
            if ( result.m_didImpact )
            {
                if ( result.m_impactDistance < closestResult.m_impactDistance )
                {
                    closestResult               = result;
                    closestResult.m_actorHandle = actor->m_handle;
                }
            }
        }
    }

    return closestResult;
}

RaycastResult Map::RaycastWorldXYAndActors( Vec3 const& start, Vec3 const& direction, float distance, Actor* owner /*= nullptr */ ) const
{
    RaycastResult result;
    RaycastResult raycastWorldActorsResult = RaycastWorldActors( start, direction, distance, owner );
    RaycastResult raycastWorldXYResult     = RaycastWorldXY( start, direction, distance );

    if ( !raycastWorldXYResult.m_didImpact && !raycastWorldActorsResult.m_didImpact )
    {
        return result;
    }

    if ( raycastWorldXYResult.m_didImpact && raycastWorldActorsResult.m_didImpact )
    {
        return raycastWorldActorsResult.m_impactDistance < raycastWorldXYResult.m_impactDistance ? raycastWorldActorsResult : raycastWorldXYResult;
    }

    if ( raycastWorldXYResult.m_didImpact )
    {
        return raycastWorldXYResult;
    }

    if ( raycastWorldActorsResult.m_didImpact )
    {
        return raycastWorldActorsResult;
    }

    return result;
}

//-----------------------------------------------------------------------------------------------
std::vector< SpawnInfo > Map::GetSpawnInfosByName( std::string const& name )
{
    std::vector< SpawnInfo > spawnInfos;
    for ( int spawnInfoIndex = 0; spawnInfoIndex < static_cast< int >( m_definition->m_spawnInfos.size() ); ++spawnInfoIndex )
    {
        SpawnInfo spawnInfo = m_definition->m_spawnInfos[ spawnInfoIndex ];
        if ( spawnInfo.m_name == name )
        {
            spawnInfos.push_back( spawnInfo );
        }
    }
    return spawnInfos;
}

//-----------------------------------------------------------------------------------------------
ActorHandle Map::GetClosestVisibleEnemy( Actor* referenceActor )
{
    RaycastResult closestVisibleEnemyResult;
    closestVisibleEnemyResult.m_impactDistance = FLT_MAX;

    Vec2                  referencePosXY            = Vec2( referenceActor->m_position.x, referenceActor->m_position.y );
    float                 referenceActorYawDegrees  = referenceActor->m_orientation.m_yawDegrees;
    float                 referenceActorSightRadius = referenceActor->m_definition->m_sightRadius;
    float                 referenceActorSightAngle  = referenceActor->m_definition->m_sightAngle;

    std::vector< Actor* > visibleEnemies;
    for ( int actorIndex = 0; actorIndex < static_cast< int >( m_actors.size() ); ++actorIndex )
    {
        Actor* targetActor = m_actors[ actorIndex ];
        if ( !targetActor || !targetActor->m_definition->m_visible || !referenceActor->IsEnemy( targetActor ) )
        {
            continue;
        }

        Vec2 targetActorPosXY = Vec2( targetActor->m_position.x, targetActor->m_position.y );
        if ( IsPointInsideOrientedSector2D( targetActorPosXY, referencePosXY, referenceActorYawDegrees, referenceActorSightAngle, referenceActorSightRadius ) )
        {
            visibleEnemies.push_back( targetActor );
        }
    }

    for ( int visibleEnemyIndex = 0; visibleEnemyIndex < static_cast< int >( visibleEnemies.size() ); ++visibleEnemyIndex )
    {
        Actor* enemy = visibleEnemies[ visibleEnemyIndex ];
        if ( enemy )
        {
            Vec3            direction = ( enemy->m_position - referenceActor->m_position ).GetNormalized();
            Vec3            rayStart  = Vec3( referenceActor->m_position.x, referenceActor->m_position.y, referenceActor->m_position.z + 0.03f );
            Vec3            rayEnd    = rayStart + direction * referenceActorSightRadius;

            RaycastResult3D actorResult = RaycastVsCylinderZ3D( rayStart, direction, referenceActorSightRadius, enemy->GetPositionXY(), FloatRange( enemy->m_position.z, enemy->m_position.z + enemy->m_definition->m_physicsHeight ), enemy->m_definition->m_physicsRadius );
            RaycastResult3D wallResult  = RaycastWorldXY( rayStart, direction, referenceActorSightRadius );

            if ( !actorResult.m_didImpact )
            {
                continue;
            }

            if ( actorResult.m_didImpact && wallResult.m_didImpact && wallResult.m_impactDistance < actorResult.m_impactDistance )
            {
                continue;
            }

            if ( actorResult.m_impactDistance < closestVisibleEnemyResult.m_impactDistance )
            {
                closestVisibleEnemyResult               = actorResult;
                closestVisibleEnemyResult.m_actorHandle = enemy->m_handle;
            }
        }
    }

    return closestVisibleEnemyResult.m_actorHandle;
}

//-----------------------------------------------------------------------------------------------
ActorHandle Map::CreateActorHandle()
{
    int actorIndex = 0;
    while ( actorIndex < static_cast< int >( m_actors.size() ) )
    {
        if ( !m_actors[ actorIndex ] )
        {
            break;
        }
        actorIndex++;
    }
    GUARANTEE_OR_DIE( actorIndex < ActorHandle::MAX_ACTOR_INDEX, "Index exceeded MAX_ACTOR_INDEX!" );

    unsigned int UID = m_currentUID;
    if ( m_currentUID >= ActorHandle::MAX_ACTOR_UID )
    {
        m_currentUID = 0;
    }
    else
    {
        m_currentUID++;
    }

    return ActorHandle( UID, actorIndex );
}

//-----------------------------------------------------------------------------------------------
void Map::Render( Camera* camera ) const
{
    g_engine->m_render->SetModelConstants();
    m_game->SetLightConstants();
    g_engine->m_render->BindShader( m_shader );

    Texture& terrainTexture = m_terrainSpriteSheet->GetTexture();
    g_engine->m_render->BindTexture( &terrainTexture );
    g_engine->m_render->DrawIndexedVertexBuffer( m_vertexBuffer, m_indexBuffer, static_cast< unsigned int >( m_indexes.size() ) );

    g_engine->m_render->BindShader( g_engine->m_render->m_defaultShader );
    g_engine->m_render->BindTexture( nullptr );

    RenderActors( camera );
}

#pragma region gold
//-----------------------------------------------------------------------------------------------
void Map::RenderShop() const
{
    for ( int buttonIndex = 0; buttonIndex < static_cast< int >( m_imageButtons.size() ); ++buttonIndex )
    {
        m_imageButtons[ buttonIndex ].Render();
    }
}

//-----------------------------------------------------------------------------------------------
void Map::InitializeAutoChess()
{
    SpawnMapProps();

    InitializeCardPool();

    float startX     = 520.f;
    float slotWidth  = 200.f;
    float slotHeight = 200.f;
    for ( int buttonIndex = 0; buttonIndex < 5; ++buttonIndex )
    {
        float       minX = startX + slotWidth * static_cast< float >( buttonIndex );
        float       maxX = minX + slotWidth;

        AABB2       slotBound = AABB2( minX + 5.f, 35.f, maxX, slotHeight );

        int         cost = RollShopCardCost( 3 );
        Card        card = DrawRandomCardByCost( cost );

        ImageButton slot = ImageButton(
            card,
            slotBound,
            10.f,
            Vec2( 0.6f, 0.5f ) );
        m_imageButtons.push_back( slot );
    }
}

//-----------------------------------------------------------------------------------------------
void Map::SpawnMapProps()
{
    MapProp* chessboard   = new MapProp( this, Vec3( 4.f, 5.f, -0.23f ), EulerAngles( 0.f, 0.f, 90.f ), 0.4f );
    chessboard->m_texture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Objs/BoardTexture.png" );
    LoadMeshFromObj( chessboard->m_vertexes, "Data/Objs/checkers-board-black-white.obj" );
    m_props.push_back( chessboard );

    MapProp* tree   = new MapProp( this, Vec3( 0.5f, 11.5f, 0.f ), EulerAngles( 0.f, 0.f, 90.f ), 1.f );
    tree->m_texture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Objs/Voxel Virgin Island - Free Sample-5-PalmTree_Medium-8.png" );
    LoadMeshFromObj( tree->m_vertexes, "Data/Objs/Voxel Virgin Island - Free Sample-5-PalmTree_Medium-8.obj" );
    m_props.push_back( tree );

    MapProp* sand   = new MapProp( this, Vec3( 1.f, 11.4f, 0.f ), EulerAngles( 0.f, 0.f, 90.f ), 1.f );
    sand->m_texture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Objs/Voxel Virgin Island - Free Sample-7-SandTile-1.png" );
    LoadMeshFromObj( sand->m_vertexes, "Data/Objs/Voxel Virgin Island - Free Sample-7-SandTile-1.obj" );
    m_props.push_back( sand );

    MapProp* sand1   = new MapProp( this, Vec3( 1.f, 12.4f, 0.f ), EulerAngles( 0.f, 0.f, 90.f ), 1.f );
    sand1->m_texture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Objs/Voxel Virgin Island - Free Sample-7-SandTile-1.png" );
    LoadMeshFromObj( sand1->m_vertexes, "Data/Objs/Voxel Virgin Island - Free Sample-7-SandTile-1.obj" );
    m_props.push_back( sand1 );

    MapProp* sand2   = new MapProp( this, Vec3( 1.f, 13.4f, 0.f ), EulerAngles( 0.f, 0.f, 90.f ), 1.f );
    sand2->m_texture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Objs/Voxel Virgin Island - Free Sample-7-SandTile-1.png" );
    LoadMeshFromObj( sand2->m_vertexes, "Data/Objs/Voxel Virgin Island - Free Sample-7-SandTile-1.obj" );
    m_props.push_back( sand2 );

    MapProp* character   = new MapProp( this, Vec3( .4f, 11.4f, 0.f ), EulerAngles( 0.f, 0.f, 90.f ), 1 );
    character->m_texture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Objs/Voxel Virgin Island - Free Sample-10-Character.png" );
    LoadMeshFromObj( character->m_vertexes, "Data/Objs/Voxel Virgin Island - Free Sample-10-Character.obj" );
    m_props.push_back( character );
}

//-----------------------------------------------------------------------------------------------
void Map::RenderProps() const
{
    for ( int propIndex = 0; propIndex < static_cast< int >( m_props.size() ); ++propIndex )
    {
        MapProp* prop = m_props[ propIndex ];
        if ( prop )
        {
            prop->Render();
        }
    }
}

//-----------------------------------------------------------------------------------------------
void Map::UpdateAutoChess()
{
    float deltaSeconds = static_cast< float >( m_game->m_clock->GetDeltaSeconds() );
    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_SPACE ) )
    {
        if ( m_game->m_playerControllers[ 0 ]->m_health <= 0 || m_game->m_playerControllers[ 1 ]->m_health <= 0 )
        {
            m_game->m_nextState = GameState::ATTRACT;
        }

        m_isResultPhase = false;
        for ( int actorIndex = 0; actorIndex < static_cast< int >( m_actors.size() ); ++actorIndex )
        {
            Actor* actor = m_actors[ actorIndex ];
            if ( !actor )
            {
                continue;
            }

            if ( actor->IsOnBench() )
            {
                continue;
            }

            if ( actor->m_definition->m_faction == "Marine" )
            {
                continue;
            }
            actor->m_isDestroyed = true;
        }

        for ( int playerIndex = 0; playerIndex < static_cast< int >( m_game->m_playerControllers.size() ); ++playerIndex )
        {
            PlayerController* player = m_game->m_playerControllers[ playerIndex ];
            if ( !player )
            {
                continue;
            }

            for ( int spawnIndex = 0; spawnIndex < static_cast< int >( player->m_spawnInfos.size() ); ++spawnIndex )
            {
                SpawnInfo spawnInfo = player->m_spawnInfos[ spawnIndex ];

                float     yaw           = player->m_team == "player1" ? -90.f : 90.f;
                spawnInfo.m_orientation = EulerAngles( yaw, 0.f, 0.f );
                spawnInfo.m_name        = spawnInfo.m_actorDefinition->m_name;

                Actor* acrtor  = SpawnActor( spawnInfo );
                acrtor->m_team = player->m_team == "player1" ? "player1" : "player2";
            }
            player->m_spawnInfos.clear();
        }
    }

    if ( m_game->AreAllPlayersReady() )
    {
        m_battleStartCountdownSeconds += deltaSeconds;

        if ( m_battleStartCountdownSeconds >= 3.0f )
        {
            m_battleStartCountdownSeconds = 0.f;
            m_isBattlePhase               = true;
            m_game->ResetPlayerReadyStates();
        }
    }

    if ( m_isBattlePhase )
    {
        CheckForBattleEnd();
    }

    if ( m_game->m_currentPlayerController->m_cameraMode == CameraMode::Actor )
    {
        g_engine->m_input->SetCursorMode( CursorMode::POINTER );
    }
    else
    {
        g_engine->m_input->SetCursorMode( CursorMode::FPS );
    }

    Vec2 uv       = g_engine->m_window->GetNormalizedMouseUV();
    Vec2 mousePos = AABB2( Vec2( 0.f, 0.f ), Vec2( 1600.f, 800.f ) ).GetPointAtUV( uv );

    m_game->m_currentPlayerController->OnReadyClick( mousePos );
    m_game->m_currentPlayerController->OnReRollClick( mousePos );

    HandlePurchase( mousePos );

    Camera*       worldCamera = m_game->m_currentPlayerController->m_worldCamera;

    float         ndcX = uv.x * 2.f - 1.f;
    float         ndcY = uv.y * 2.f - 1.f;

    float         tanHalfFov = tanf( ConvertDegreesToRadians( 60.f * 0.5f ) );

    Mat44         camToWorld = worldCamera->GetCameraToWorldTransform();

    Vec3          forward = camToWorld.GetIBasis3D();
    Vec3          left    = camToWorld.GetJBasis3D();
    Vec3          up      = camToWorld.GetKBasis3D();

    Vec3          rayDir   = ( forward + left * ( -ndcX * tanHalfFov * ( 1600.f / 800.f ) ) + up * ( ndcY * tanHalfFov ) ).GetNormalized();
    Vec3          rayStart = camToWorld.GetTranslation3D();

    Actor*        owner       = m_game->m_currentPlayerController->GetActor();
    RaycastResult result      = RaycastWorldActors( rayStart, rayDir, 1000.f, owner );
    RaycastResult floorResult = RaycastWorldFloor( rayStart, rayDir, 1000.f );

    if ( m_grabbedChess && floorResult.m_didImpact )
    {
        m_grabbedChess->m_position = floorResult.m_impactPosition;
    }

    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_LEFT_MOUSE ) )
    {
        if ( !m_grabbedChess )
        {
            if ( result.m_didImpact )
            {
                Actor* actor = GetActorByHandle( result.m_actorHandle );
                if ( actor )
                {
                    m_grabbedChess = actor;
                }
            }
        }
        else if ( floorResult.m_didImpact )
        {
            m_grabbedChess->m_position.x = floorf( floorResult.m_impactPosition.x ) + 0.5f;
            m_grabbedChess->m_position.y = floorf( floorResult.m_impactPosition.y ) + 0.5f;
            m_grabbedChess->m_position.z = 0.f;
            m_grabbedChess               = nullptr;
        }
    }

    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_RIGHT_MOUSE ) )
    {
        if ( result.m_didImpact )
        {
            Actor* actor = GetActorByHandle( result.m_actorHandle );
            if ( actor->m_team == m_game->m_currentPlayerController->m_team )
            {
                actor->m_isDestroyed          = true;
                CardDefinition const* cardDef = CardDefinition::GetByName( actor->m_definition->m_name );
                m_game->m_currentPlayerController->m_money += cardDef->m_cost * actor->m_level;
                m_game->Play2DSoundOnce( "Data/Audio/Sell.mp3", 1.f );
            }
        }
    }

    UpdateShop();

    if ( m_isBattlePhase )
    {
        PushChessOutOfBoard();
    }
}

//-----------------------------------------------------------------------------------------------
void Map::RenderAutoChess() const
{
    RenderProps();

    g_engine->m_render->BeginCamera( *m_game->m_screenCamera );
    if ( m_battleStartCountdownSeconds > 0.f )
    {
        AABB2                 bound = AABB2( 650.f, 420.f, 1050.f, 520.f );
        std::vector< Vertex > startVerts;
        Texture*              backgroundTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/UI/bone_breakers.png" );
        g_engine->m_render->BindTexture( backgroundTexture );
        AddVertsForAABB2D( startVerts, bound, Rgba8::WHITE );
        g_engine->m_render->DrawVertexArray( startVerts );
        g_engine->m_render->BindTexture( nullptr );

        std::vector< Vertex > textVerts;
        BitmapFont*           font = g_engine->m_render->m_loadedFontsByName[ "SquirrelFixedFont" ];
        g_engine->m_render->BindTexture( &font->GetTexture() );
        font->AddVertsForTextInBox2D( textVerts, "Start Battle!", bound, 20.f, Rgba8( 245, 205, 95, 255 ), 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
        g_engine->m_render->DrawVertexArray( textVerts );
        g_engine->m_render->BindTexture( nullptr );
    }

    if ( m_isResultPhase )
    {
        AABB2                 bound = AABB2( 580.f, 400.f, 1080.f, 700.f );
        std::vector< Vertex > windowVerts;
        Texture*              windowTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/UI/result_window.png" );
        g_engine->m_render->BindTexture( windowTexture );
        AddVertsForAABB2D( windowVerts, bound, Rgba8::WHITE );
        g_engine->m_render->DrawVertexArray( windowVerts );
        g_engine->m_render->BindTexture( nullptr );

        std::vector< Vertex > textVerts;
        BitmapFont*           font = g_engine->m_render->m_loadedFontsByName[ "SquirrelFixedFont" ];
        g_engine->m_render->BindTexture( &font->GetTexture() );
        font->AddVertsForTextInBox2D( textVerts, "Round Over", AABB2( 750.f, 595.f, 910.f, 640.f ), 15.f, Rgba8( 245, 205, 95, 255 ), 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
        font->AddVertsForTextInBox2D( textVerts, "Player1 Win", AABB2( 730.f, 520.f, 929.f, 610.f ), 20.f, Rgba8( 245, 205, 95, 255 ), 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
        font->AddVertsForTextInBox2D( textVerts, "Press SPACE to continue", AABB2( 730.f, 520.f, 929.f, 540.f ), 20.f, Rgba8( 245, 205, 95, 255 ), 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
        g_engine->m_render->DrawVertexArray( textVerts );
        g_engine->m_render->BindTexture( nullptr );
    }

    RenderShop();
    g_engine->m_render->EndCamera( *m_game->m_screenCamera );
}

//-----------------------------------------------------------------------------------------------
void Map::UpdateShop()
{
}

//-----------------------------------------------------------------------------------------------
void Map::PushChessOutOfBoard()
{
    for ( int actorIndex = 0; actorIndex < static_cast< int >( m_actors.size() ); ++actorIndex )
    {
        Actor* actor = m_actors[ actorIndex ];
        if ( !actor )
        {
            continue;
        }

        if ( actor->IsOnBench() )
        {
            actor->m_position.x = floorf( actor->m_position.x ) + 0.5f;
            actor->m_position.y = floorf( actor->m_position.y ) + 0.5f;
            continue;
        }

        if ( actor->m_definition->m_faction == "Marine" )
        {
            continue;
        }

        actor->m_position.x = GetClamped( actor->m_position.x, 0.5f, 7.5f );
        actor->m_position.y = GetClamped( actor->m_position.y, 1.5f, 8.5f );
    }
}

//-----------------------------------------------------------------------------------------------
void Map::CheckForBattleEnd()
{
    bool player0HasLivingUnits = m_game->m_playerControllers[ 0 ]->HasLivingAutoChessUnits();
    bool player1HasLivingUnits = m_game->m_playerControllers[ 1 ]->HasLivingAutoChessUnits();

    if ( player0HasLivingUnits && player1HasLivingUnits )
    {
        return;
    }

    m_isBattlePhase = false;
    m_isResultPhase = true;
    m_round++;

    if ( !player0HasLivingUnits && !player1HasLivingUnits )
    {
        m_roundWinner = "draw";
    }
    else if ( !player0HasLivingUnits )
    {
        m_roundWinner = "player2";
        m_game->m_playerControllers[ 0 ]->m_health -= 10;
    }
    else
    {
        m_roundWinner = "player1";
        m_game->m_playerControllers[ 1 ]->m_health -= 10;
    }

    m_game->m_playerControllers[ 0 ]->m_money += 5;
    m_game->m_playerControllers[ 1 ]->m_money += 5;

    if ( m_game->m_playerControllers[ 0 ]->m_level < 8 )
    {
        m_game->m_playerControllers[ 0 ]->m_level++;
    }

    if ( m_game->m_playerControllers[ 1 ]->m_level < 8 )
    {
        m_game->m_playerControllers[ 1 ]->m_level++;
    }
}

//-----------------------------------------------------------------------------------------------
void Map::InitializeCardPool()
{
    CardDefinition::InitializeDefinitions();

    AddCardsToPool( "SkeletonSword", 6 );
    AddCardsToPool( "Wolf", 6 );
    AddCardsToPool( "FallenShaman", 6 );

    AddCardsToPool( "DarkMage", 5 );
    AddCardsToPool( "Salamander", 5 );
    AddCardsToPool( "Ghost", 5 );
    AddCardsToPool( "Blunderbore", 5 );

    AddCardsToPool( "Barbarian", 4 );
    AddCardsToPool( "HellBovine", 4 );
    AddCardsToPool( "Baron", 4 );

    AddCardsToPool( "Abominable", 3 );
    AddCardsToPool( "HellKnight", 3 );
    AddCardsToPool( "SpiderDemon", 3 );

    AddCardsToPool( "Diablo", 2 );
    AddCardsToPool( "Noc", 2 );
}

void Map::AddCardsToPool( std::string cardName, int count )
{
    CardDefinition const* cardDef = CardDefinition::GetByName( cardName );
    for ( int i = 0; i < count; ++i )
    {
        Card card = Card( cardDef );
        m_cardsInPool.push_back( card );
    }
}

//-----------------------------------------------------------------------------------------------
int Map::RollShopCardCost( int level )
{
    int roll = g_rng.RollRandomIntInRange( 1, 100 );
    switch ( level )
    {
        case 3:
            {
                if ( roll <= 60 ) return 1;
                if ( roll <= 90 ) return 2;
                return 3;
            }

        case 4:
            {
                if ( roll <= 45 ) return 1;
                if ( roll <= 80 ) return 2;
                if ( roll <= 95 ) return 3;
                return 4;
            }

        case 5:
            {
                if ( roll <= 30 ) return 1;
                if ( roll <= 65 ) return 2;
                if ( roll <= 90 ) return 3;
                if ( roll <= 98 ) return 4;
                return 5;
            }

        case 6:
            {
                if ( roll <= 20 ) return 1;
                if ( roll <= 50 ) return 2;
                if ( roll <= 80 ) return 3;
                if ( roll <= 95 ) return 4;
                return 5;
            }

        case 7:
            {
                if ( roll <= 15 ) return 1;
                if ( roll <= 35 ) return 2;
                if ( roll <= 65 ) return 3;
                if ( roll <= 90 ) return 4;
                return 5;
            }

        case 8:
        default:
            {
                if ( roll <= 10 ) return 1;
                if ( roll <= 25 ) return 2;
                if ( roll <= 50 ) return 3;
                if ( roll <= 80 ) return 4;
                return 5;
            }
    }
}

//-----------------------------------------------------------------------------------------------
Card Map::DrawRandomCardByCost( int cost )
{
    std::vector< int > matchingIndices;
    for ( int cardIndex = 0; cardIndex < (int)m_cardsInPool.size(); ++cardIndex )
    {
        Card const& card = m_cardsInPool[ cardIndex ];

        if ( card.m_definition == nullptr )
        {
            continue;
        }

        if ( card.m_definition->m_cost == cost )
        {
            matchingIndices.push_back( cardIndex );
        }
    }

    if ( matchingIndices.empty() )
    {
        return Card();
    }

    int  randomMatchingIndex = g_rng.RollRandomIntInRange( 0, (int)matchingIndices.size() - 1 );
    int  cardPoolIndex       = matchingIndices[ randomMatchingIndex ];

    Card selectedCard = m_cardsInPool[ cardPoolIndex ];

    // m_cardsInPool.erase( m_cardsInPool.begin() + cardPoolIndex );

    return selectedCard;
}

//-----------------------------------------------------------------------------------------------
Vec3 Map::FindBenchPosition()
{
    PlayerController*   buyer = m_game->m_currentPlayerController;
    std::vector< Vec3 > benchPositions;
    if ( buyer->m_team == "player1" )
    {
        benchPositions = {
            Vec3( 0.5f, 0.5f, 0.f ),
            Vec3( 1.5f, 0.5f, 0.f ),
            Vec3( 2.5f, 0.5f, 0.f ),
            Vec3( 3.5f, 0.5f, 0.f ),
            Vec3( 4.5f, 0.5f, 0.f ),
            Vec3( 5.5f, 0.5f, 0.f ),
            Vec3( 6.5f, 0.5f, 0.f ),
            Vec3( 7.5f, 0.5f, 0.f ),
        };
    }
    else
    {
        benchPositions = {
            Vec3( 7.5f, 9.5f, 0.f ),
            Vec3( 6.5f, 9.5f, 0.f ),
            Vec3( 5.5f, 9.5f, 0.f ),
            Vec3( 4.5f, 9.5f, 0.f ),
            Vec3( 3.5f, 9.5f, 0.f ),
            Vec3( 2.5f, 9.5f, 0.f ),
            Vec3( 1.5f, 9.5f, 0.f ),
            Vec3( 0.5f, 9.5f, 0.f ),
        };
    }

    for ( int benchIndex = 0; benchIndex < 8; ++benchIndex )
    {
        bool isOccupied = false;
        for ( int actorIndex = 0; actorIndex < static_cast< int >( m_actors.size() ); ++actorIndex )
        {
            Actor* actor = m_actors[ actorIndex ];
            if ( !actor )
            {
                continue;
            }

            if ( actor->m_position == benchPositions[ benchIndex ] )
            {
                isOccupied = true;
                break;
            }
        }
        if ( !isOccupied )
        {
            return benchPositions[ benchIndex ];
        }
    }
    return Vec3::ZERO;
}

//-----------------------------------------------------------------------------------------------
void Map::HandlePurchase( Vec2 mousePos )
{
    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_LEFT_MOUSE ) )
    {
        PlayerController* buyer = m_game->m_currentPlayerController;
        for ( int buttonIndex = 0; buttonIndex < static_cast< int >( m_imageButtons.size() ); ++buttonIndex )
        {
            if ( IsPointInsideAABB2D( mousePos, m_imageButtons[ buttonIndex ].m_bounds ) )
            {
                CardDefinition const* cardDef = m_imageButtons[ buttonIndex ].m_card.m_definition;

                SpawnInfo             spawnInfo;
                spawnInfo.m_name     = cardDef->m_name;
                spawnInfo.m_position = FindBenchPosition();

                if ( spawnInfo.m_position == Vec3::ZERO )
                {
                    return;
                }

                if ( buyer->m_money <= 0 )
                {
                    return;
                }

                buyer->m_money -= cardDef->m_cost;

                float yaw               = buyer->m_team == "player1" ? -90.f : 90.f;
                spawnInfo.m_orientation = EulerAngles( yaw, 0.f, 0.f );

                Actor* acrtor  = SpawnActor( spawnInfo );
                acrtor->m_team = buyer->m_team == "player1" ? "player1" : "player2";

                m_game->Play2DSoundOnce( "Data/Audio/Buy.mp3", 1.f );
                return;
            }
        }
    }
}

//-----------------------------------------------------------------------------------------------
void Map::DestroyProps()
{
    for ( int propIndex = 0; propIndex < static_cast< int >( m_props.size() ); ++propIndex )
    {
        if ( m_props[ propIndex ] )
        {
            delete m_props[ propIndex ];
            m_props[ propIndex ] = nullptr;
        }
    }
    m_props.clear();
}
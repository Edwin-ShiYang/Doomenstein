#pragma once

//-----------------------------------------------------------------------------------------------
#include "Game/Tile.hpp"
#include "Game/PlayerController.hpp"
#include "Game/Actor.hpp"
#include "Game/ActorHandle.hpp"
#include "Game/SpawnInfo.hpp"
#include "Game/Card.hpp"
#include "Game.hpp"
#include "Game/ImageButton.hpp"

#include "Engine/Math/IntVec2.hpp"

#include <vector>

//-----------------------------------------------------------------------------------------------
class Game;
class MapDefinition;
class Texture;
class Shader;
class VertexBuffer;
class IndexBuffer;
class SpriteSheet;
class MapProp;
struct Vec3;
struct AABB3;
struct AABB2;
struct RaycastResult3D;

//-----------------------------------------------------------------------------------------------
class Map
{
public:
    Map( Game* game, MapDefinition const* definition );
    ~Map();

    void                     CreateTiles();
    void                     CreateGeometry();
    ActorHandle              CreateActorHandle();
    void                     CreateBuffers();

    void                     AddGeometryForWall( AABB3 const& bounds, AABB2 const& UVs );
    void                     AddGeometryForFloor( AABB3 const& bounds, AABB2 const& UVs );
    void                     AddGeometryForCeiling( AABB3 const& bounds, AABB2 const& UVs );

    bool                     IsPositionInBounds( Vec3 const& position ) const;
    bool                     AreCoordsInBounds( int x, int y ) const;

    void                     Update();
    void                     UpdateActors();

    void                     SpawnActors( std::string const& name );
    Actor*                   SpawnActor( SpawnInfo const& spawnInfo );
    void                     SpawnPlayers();
    void                     RespawnPlayers();

    Tile const*              GetTile( int x, int y ) const;
    SpawnInfo                GetRandomSpawnInfo();
    Actor*                   GetActorByHandle( ActorHandle const handle ) const;
    std::vector< SpawnInfo > GetSpawnInfosByName( std::string const& name );
    ActorHandle              GetClosestVisibleEnemy( Actor* referenceActor );

    void                     CollideActors();
    bool                     CollideActors( Actor* actorA, Actor* actorB );
    void                     CollideActorsWithMap();
    void                     CollideActorWithMap( Actor* actor );

    bool                     PushActorOutOfWall( Actor* actor );
    bool                     PushActorOutOfTileIfSolid( Actor* actor, IntVec2 const& tileCoords );
    bool                     PushActorOutOfFloorAndCeiling( Actor* actor );

    void                     DebugPossessNext();

    void                     Render( Camera* camera ) const;

    void                     RenderActors( Camera* camera ) const;

    void                     DeleteDestroyedActors();
    void                     DestroyedActors();

    RaycastResult            RaycastAll( Vec3 const& start, Vec3 const& direction, float distance, Actor* owner = nullptr ) const;
    RaycastResult            RaycastWorldXY( Vec3 const& start, Vec3 const& direction, float distance ) const;
    RaycastResult            RaycastWorldZ( Vec3 const& start, Vec3 const& direction, float distance ) const;
    RaycastResult            RaycastWorldActors( Vec3 const& start, Vec3 const& direction, float distance, Actor* owner = nullptr ) const;
    RaycastResult            RaycastWorldXYAndActors( Vec3 const& start, Vec3 const& direction, float distance, Actor* owner = nullptr ) const;
    RaycastResult            RaycastWorldFloor( Vec3 const& start, Vec3 const& direction, float distance ) const;

public:
    ActorList m_actors;
    Game*     m_game = nullptr;

#pragma region Light
    Vec3  m_sunDirection     = Vec3( 2.f, 2.f, -1.f );
    float m_sunIntensity     = 0.85f;
    float m_ambientIntensity = 0.35f;
#pragma endregion

protected:
    MapDefinition const*        m_definition = nullptr;
    std::vector< Tile >         m_tiles;
    IntVec2                     m_dimensions;

    std::vector< Vertex >       m_vertexes;
    std::vector< unsigned int > m_indexes;

    Texture const*              m_texture = nullptr;
    Shader*                     m_shader  = nullptr;

    VertexBuffer*               m_vertexBuffer = nullptr;
    IndexBuffer*                m_indexBuffer  = nullptr;

    unsigned int                m_currentUID = 0;

private:
    SpriteSheet* m_terrainSpriteSheet = nullptr;

#pragma region Gold
public:
    void                       InitializeAutoChess();
    void                       PushChessOutOfBoard();
    void                       CheckForBattleEnd();
    void                       InitializeCardPool();
    void                       AddCardsToPool( std::string cardName, int count );
    int                        RollShopCardCost( int level );
    Card                       DrawRandomCardByCost( int cost );

    void                       RenderProps() const;

    void                       UpdateAutoChess();
    void                       RenderAutoChess() const;

    void                       UpdateShop();
    void                       RenderShop() const;

    void                       SpawnMapProps();

    void                       DestroyProps();

    Vec3                       FindBenchPosition();

    void                       HandlePurchase( Vec2 mousePos );

    std::vector< Card >        m_cardsInPool;
    std::vector< ImageButton > m_imageButtons;
    std::vector< MapProp* >    m_props;
    Actor*                     m_grabbedChess                = nullptr;
    bool                       m_isBattlePhase               = false;
    bool                       m_isResultPhase               = false;
    float                      m_battleStartCountdownSeconds = 0.f;
    std::string                m_roundWinner                 = "NONE";
    int                        m_round                       = 0;

#pragma endregion
};
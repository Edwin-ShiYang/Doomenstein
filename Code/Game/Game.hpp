#pragma once

//-----------------------------------------------------------------------------------------------
#include "Engine/Core/XmlUtils.hpp"
#include "Engine/Math/RaycastUtils.hpp"
#include "Engine/Audio/AudioSystem.hpp"

#include "Game/SpawnInfo.hpp"
#include "Game/ActorHandle.hpp"
#include "Game/PlayerController.hpp"
#include <string>
#include <vector>

//-----------------------------------------------------------------------------------------------
class RandomNumberGenerator;
extern RandomNumberGenerator g_rng;

//-----------------------------------------------------------------------------------------------
class Camera;
class Clock;
class Entity;
class Map;
class Actor;
class PlayerController;
struct Vertex;

//-----------------------------------------------------------------------------------------------
struct RaycastResult : public RaycastResult3D
{
    ActorHandle m_actorHandle = ActorHandle::ActorHandle::INVALID;
    void        operator=( RaycastResult3D const& raycastResult )
    {
        m_didImpact        = raycastResult.m_didImpact;
        m_impactPosition   = raycastResult.m_impactPosition;
        m_impactDistance   = raycastResult.m_impactDistance;
        m_impactNormal     = raycastResult.m_impactNormal;
        m_rayStartPosition = raycastResult.m_rayStartPosition;
        m_rayDirection     = raycastResult.m_rayDirection;
        m_rayLength        = raycastResult.m_rayLength;
    }
};

//-----------------------------------------------------------------------------------------------
enum class GameState
{
    None,
    ATTRACT,
    LOBBY,
    PLAYING,
    COUNT
};

//-----------------------------------------------------------------------------------------------
class Game
{
public:
    Game();
    ~Game();

    void            Startup();
    void            Shutdown();

    void            BeginFrame();
    void            EndFrame();

    void            EnterState( GameState state );
    void            ExitState( GameState state );

    void            Update();
    void            UpdatePlayerControllers();

    void            UpdateFromKeyboard();
    void            UpdateDebugHUD();
    void            UpdateAttractMode();
    void            UpdateLobby();
    void            UpdateCameras();

    void            Render() const;
    void            RenderLobby() const;
    void            RenderAttractMode() const;

    void            CreateMaps();
    void            DestoryMaps();
    void            DestroyPlayerControllers();

    void            ResetGame();
    void            CreatePlayerController( InputDeviceType inputDeviceType, int controllerIndex );
    bool            IsControllerAssigned( int controllerIndex ) const;
    int             GetJoinedPlayerCount() const;

    void            PlayMusic( std::string file );
    void            Play2DSoundOnce( std::string file, float volume = 0.1f );
    SoundPlaybackID Play3DSoundOnce( std::string file, Vec3 const& position );

    void            PlayClickSound();

    void            UpdateNumListener();
    void            UpdateListeners();

    void            UnpossessedAll();
    void            SetLightConstants() const;

public:
    Clock*                           m_clock = nullptr;

    std::vector< PlayerController* > m_playerControllers;

    GameState                        m_currentState = GameState::ATTRACT;
    GameState                        m_nextState    = GameState::ATTRACT;

    Map*                             m_map      = nullptr;
    unsigned int                     m_mapIndex = 0;

    Camera*                          m_screenCamera    = nullptr;
    bool                             m_showDebugRender = true;

    SoundID                          m_currentMusicSoundID    = MISSING_SOUND_ID;
    SoundPlaybackID                  m_currentMusicPlaybackID = MISSING_SOUND_ID;
    ConstantBuffer*                  m_lightCBO               = nullptr;

private:
    std::vector< Map* > m_maps;

#pragma region Gold
public:
    bool              AreAllPlayersReady() const;
    void              ResetPlayerReadyStates();
    void              CreatePlayerControllersForAutoChess();
    PlayerController* m_currentPlayerController = nullptr;
#pragma endregion
};
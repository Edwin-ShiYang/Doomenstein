#include "Game/Game.hpp"
#include "Game/GameCommon.hpp"
#include "Game/App.hpp"
#include "Game/PlayerController.hpp"
#include "Game/Map.hpp"
#include "Game/MapDefinition.hpp"
#include "Game/TileDefinition.hpp"
#include "Game/ActorDefinition.hpp"
#include "Game/WeaponDefinition.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Clock.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Renderer/ConstantBuffer.hpp"
#include "Engine/Renderer/DebugRenderSystem.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"

#include <vector>
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "TextBlock.hpp"
#include "Engine/Renderer/RenderConstants.hpp"

//-----------------------------------------------------------------------------------------------
RandomNumberGenerator g_rng;

//-----------------------------------------------------------------------------------------------
Game::Game()
    : m_screenCamera( new Camera() )
    , m_clock( new Clock( Clock::GetSystemClock() ) )
{
    std::string actorDefinitionsPath           = g_gameConfigBlackboard.GetValue( "actorDefinitionsPath", "Data/Definitions/ActorDefinitions.xml" );
    std::string projectileActorDefinitionsPath = g_gameConfigBlackboard.GetValue( "projectileActorDefinitionsPath", "Data/Definitions/ProjectileActorDefinitionsPath.xml" );

    TileDefinition::InitializeDefinitions();
    MapDefinition::InitializeDefinitions();
    ActorDefinition::InitializeDefinitions( projectileActorDefinitionsPath );
    WeaponDefinition::InitializeDefinitions();
    ActorDefinition::InitializeDefinitions( actorDefinitionsPath );

    m_lightCBO = g_engine->m_render->CreateConstantBuffer( sizeof( LightConstants ) );
}

//-----------------------------------------------------------------------------------------------
Game::~Game()
{
    DestroyPlayerControllers();
    TileDefinition::ClearDefinitions();
    MapDefinition::ClearDefinitions();
    ActorDefinition::ClearDefinitions();
    WeaponDefinition::ClearDefinitions();

    delete m_lightCBO;
    m_lightCBO = nullptr;
}

//-----------------------------------------------------------------------------------------------
void Game::Startup()
{
    std::string mainMenuMusic = g_gameConfigBlackboard.GetValue( "mainMenuMusic", "Data/Audio/Music/MainMenu_InTheDark.mp2" );
    g_engine->m_audio->CreateOrGetSound( mainMenuMusic );

    std::string gameMusic = g_gameConfigBlackboard.GetValue( "gameMusic", "Data/Audio/Music/E1M1_AtDoomsGate.mp2" );
    g_engine->m_audio->CreateOrGetSound( gameMusic );

    std::string buttonClickSound = g_gameConfigBlackboard.GetValue( "buttonClickSound", "Data/Audio/Click.mp3" );
    g_engine->m_audio->CreateOrGetSound( buttonClickSound );

    g_engine->m_audio->CreateOrGetSound( "Data/Audio/Buy.mp3" );

    CreateMaps();
}

//-----------------------------------------------------------------------------------------------
void Game::Shutdown()
{
    delete m_screenCamera;
    m_screenCamera = nullptr;

    delete m_clock;
    m_clock = nullptr;

    DestoryMaps();
}

//-----------------------------------------------------------------------------------------------
void Game::BeginFrame()
{
}

//-----------------------------------------------------------------------------------------------
void Game::EndFrame()
{
}

//-----------------------------------------------------------------------------------------------
void Game::EnterState( GameState state )
{
    switch ( state )
    {
        case GameState::ATTRACT:
            {
                DestroyPlayerControllers();
                break;
            }

        case GameState::PLAYING:
            m_map->SpawnPlayers();
            break;

        case GameState::LOBBY:
            break;

        default:
            break;
    }
}

//-----------------------------------------------------------------------------------------------
void Game::ExitState( GameState state )
{
    switch ( state )
    {
        case GameState::ATTRACT:
            {
                break;
            }

        case GameState::PLAYING:
            {
                ResetGame();
                break;
            }

        case GameState::LOBBY:
            break;

        default:
            break;
    }
}

//-----------------------------------------------------------------------------------------------
void Game::Update()
{
    if ( m_currentState != m_nextState )
    {
        ExitState( m_currentState );
        EnterState( m_nextState );

        m_currentState = m_nextState;
    }

    if ( m_currentState == GameState::ATTRACT )
    {
        g_engine->m_input->SetCursorMode( CursorMode::POINTER );
        //std::string mainMenuMusic = g_gameConfigBlackboard.GetValue( "mainMenuMusic", "Data/Audio/Music/MainMenu_InTheDark.mp2" );
        //PlayMusic( mainMenuMusic );
        UpdateAttractMode();
    }

    if ( m_currentState == GameState::LOBBY )
    {
        UpdateLobby();
    }

    if ( m_currentState == GameState::PLAYING )
    {
        g_engine->m_input->SetCursorMode( CursorMode::FPS );
        //std::string gameMusic = g_gameConfigBlackboard.GetValue( "gameMusic", "Data/Audio/Music/E1M1_AtDoomsGate.mp2" );
        //PlayMusic( gameMusic );

        UpdateNumListener();
        UpdateListeners();

        UpdateFromKeyboard();

        UpdatePlayerControllers();

        m_map->Update();

        UpdateDebugHUD();
    }
    UpdateCameras();
}

//-----------------------------------------------------------------------------------------------
void Game::UpdatePlayerControllers()
{
    for ( int playerIndex = 0; playerIndex < static_cast< int >( m_playerControllers.size() ); ++playerIndex )
    {
        PlayerController* playerController = m_playerControllers[ playerIndex ];
        if ( playerController )
        {
            playerController->Update();
        }
    }
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateFromKeyboard()
{
    if ( g_engine->m_input->WasKeyJustPressed( 'O' ) )
    {
        m_clock->StepSingleFrame();
    }

    if ( g_engine->m_input->WasKeyJustPressed( 'P' ) )
    {
        m_clock->TogglePause();
    }

    if ( g_engine->m_input->IsKeyDown( 'T' ) )
    {
        m_clock->SetTimeScale( 0.1 );
    }

    if ( g_engine->m_input->WasKeyJustReleased( 'T' ) )
    {
        m_clock->SetTimeScale( 1.0 );
    }

    if ( g_engine->m_input->WasKeyJustPressed( 'F' ) && GetJoinedPlayerCount() < 2 )
    {
        PlayerController* playerController = m_playerControllers[ 0 ];
        playerController->ToggleCameraMode();
        if ( playerController->m_cameraMode == CameraMode::FreeFly )
        {
            Actor* possessedActor           = playerController->GetActor();
            playerController->m_position    = possessedActor->m_position + Vec3( 0.f, 0.f, possessedActor->m_definition->m_eyeHeight );
            playerController->m_orientation = possessedActor->m_orientation;
        }
    }

    //if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_F11 ) )
    //{
    //	UnpossessedAll();
    //	m_mapIndex++;
    //	if ( m_mapIndex >= static_cast< int >( m_maps.size() ) )
    //	{
    //		m_mapIndex = 0;
    //	}
    //	m_map = m_maps [ m_mapIndex ];
    //	m_map->SpawnPlayers();

    //	g_engine->m_audio->StopSound( m_currentMusicPlaybackID );
    //}

    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_SLASH ) )
    {
        m_showDebugRender = !m_showDebugRender;
    }
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateDebugHUD()
{
    AABB2       bounds = g_gameConfigBlackboard.GetValue( "screenSize", AABB2( 0.f, 0.f, 1600.f, 800.f ) );

    std::string totalSeconds = Stringf( "Time: %.2f", m_clock->GetTotalSeconds() );
    DebugAddScreenText( totalSeconds, bounds, 15.f, Vec2( 0.76f, 0.99f ), 0.f, Rgba8::CATPPUCCIN_SKY );

    std::string fps = Stringf( "FPS: %3.f", m_clock->GetFrameRate() );
    DebugAddScreenText( fps, bounds, 15.f, Vec2( 0.99f, 0.99f ), 0.f, Rgba8::CATPPUCCIN_SKY );

    std::string timeScale = Stringf( "Scale: %0.1f", m_clock->GetTimeScale() );
    DebugAddScreenText( timeScale, bounds, 15.f, Vec2( 0.89f, 0.99f ), 0.f, Rgba8::CATPPUCCIN_SKY );
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateAttractMode()
{
    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_SPACE ) )
    {
        CreatePlayerController( InputDeviceType::Keyboard, -1 );
        m_nextState = GameState::LOBBY;
        PlayClickSound();
        return;
    }

    for ( int controllerIndex = 0; controllerIndex < 2; ++controllerIndex )
    {
        XboxController const& controller = g_engine->m_input->GetController( controllerIndex );
        if ( controller.WasButtonJustPressed( XboxButtonID::START ) )
        {
            CreatePlayerController( InputDeviceType::Gamepad, controllerIndex );
            m_nextState = GameState::LOBBY;
            PlayClickSound();
            return;
        }

        if ( controller.WasButtonJustPressed( XboxButtonID::BACK ) )
        {
            g_app->SetIsQuitting();
            return;
        }
    }

    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_ESC ) )
    {
        g_app->SetIsQuitting();
        return;
    }
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateLobby()
{
    for ( int playerIndex = 0; playerIndex < static_cast< int >( m_playerControllers.size() ); ++playerIndex )
    {
        PlayerController* playerController = m_playerControllers[ playerIndex ];
        if ( playerController )
        {
            playerController->UpdateLobby();
            if ( m_nextState != GameState::LOBBY )
            {
                return;
            }
        }
    }

    for ( int playerIndex = 0; playerIndex < static_cast< int >( m_playerControllers.size() ); ++playerIndex )
    {
        PlayerController* playerController = m_playerControllers[ playerIndex ];

        if ( playerController && playerController->m_isLeaving )
        {
            delete playerController;
            m_playerControllers[ playerIndex ] = nullptr;
        }
    }

    if ( GetJoinedPlayerCount() >= 2 )
    {
        return;
    }

    if ( !IsControllerAssigned( -1 ) && g_engine->m_input->WasKeyJustPressed( KEYCODE_SPACE ) )
    {
        CreatePlayerController( InputDeviceType::Keyboard, -1 );
        PlayClickSound();
        return;
    }

    for ( int controllerIndex = 0; controllerIndex < 2; ++controllerIndex )
    {
        XboxController const& controller = g_engine->m_input->GetController( controllerIndex );
        if ( !IsControllerAssigned( controllerIndex ) && controller.WasButtonJustPressed( XboxButtonID::START ) )
        {
            CreatePlayerController( InputDeviceType::Gamepad, controllerIndex );
            PlayClickSound();
            return;
        }
    }
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateCameras()
{
    AABB2 screenSize = g_gameConfigBlackboard.GetValue( "screenSize", AABB2( 0.f, 0.f, 1600.f, 800.f ) );
    m_screenCamera->SetOrthographicView( screenSize.m_mins, screenSize.m_maxs );

    if ( m_currentState == GameState::ATTRACT )
    {
        return;
    }

    float currentAspect = g_engine->m_config.m_windowConfig.m_clientAspect;
    if ( GetJoinedPlayerCount() >= 2 )
    {
        currentAspect *= 2.0f;
    }

    for ( int playerIndex = 0; playerIndex < static_cast< int >( m_playerControllers.size() ); ++playerIndex )
    {
        PlayerController* playerController = m_playerControllers[ playerIndex ];
        if ( !playerController )
        {
            continue;
        }

        Actor* possessedActor = playerController->GetActor();

        if ( possessedActor )
        {
            float actorCameraFOV = possessedActor->m_definition->m_cameraFOV;
            playerController->m_worldCamera->SetPerspectiveView( currentAspect, actorCameraFOV, 0.1f, 100.0f );
        }
    }
}

//-----------------------------------------------------------------------------------------------
void Game::Render() const
{
    g_engine->m_render->ClearScreen( Rgba8( 0, 0, 0 ) );

    if ( m_currentState == GameState::ATTRACT )
    {
        RenderAttractMode();
        return;
    }

    if ( m_currentState == GameState::LOBBY )
    {
        RenderLobby();
        return;
    }

    for ( int playerIndex = 0; playerIndex < static_cast< int >( m_playerControllers.size() ); ++playerIndex )
    {
        PlayerController* playerController = m_playerControllers[ playerIndex ];

        if ( !playerController )
        {
            continue;
        }

        playerController->Render();

        g_engine->m_render->BeginCamera( *playerController->m_worldCamera, playerController->GetViewport() );
        if ( m_map )
        {
            m_map->Render( playerController->m_worldCamera );
            DebugRenderWorld( *playerController->m_worldCamera, playerController->GetViewport() );
        }
        g_engine->m_render->EndCamera( *playerController->m_worldCamera );

        playerController->RenderHUD();
    }

    if ( m_showDebugRender )
    {
        DebugRenderSetVisible();
    }
    else
    {
        DebugRenderSetHidden();
    }

    DebugRenderScreen( *m_screenCamera );
}

//-----------------------------------------------------------------------------------------------
void Game::RenderLobby() const
{
    for ( int playerIndex = 0; playerIndex < static_cast< int >( m_playerControllers.size() ); ++playerIndex )
    {
        PlayerController* playerController = m_playerControllers[ playerIndex ];
        if ( playerController )
        {
            playerController->RenderHUD();
        }
    }
}

//-----------------------------------------------------------------------------------------------
void Game::RenderAttractMode() const
{
    g_engine->m_render->BeginCamera( *m_screenCamera );

    AABB2     bounds = g_gameConfigBlackboard.GetValue( "screenSize", AABB2( 0.f, 0.f, 1600.f, 800.f ) );

    TextBlock text = TextBlock( "Press SPACE to join with mouse and keyboard\nPress START to join with controller\nPress ESCAPE or BACK to exit", bounds, 30.f, Vec2( 0.5f, 0.5f ), Rgba8::CATPPUCCIN_SKY );
    text.Render();

    g_engine->m_render->EndCamera( *m_screenCamera );
}

//-----------------------------------------------------------------------------------------------
void Game::CreateMaps()
{
    for ( int mapDefIndex = 0; mapDefIndex < static_cast< int >( MapDefinition::s_definitions.size() ); ++mapDefIndex )
    {
        MapDefinition* mapDefinition = MapDefinition::s_definitions[ mapDefIndex ];

        if ( mapDefinition )
        {
            Map* map = new Map( this, mapDefinition );
            m_maps.push_back( map );
        }
    }

    m_map = m_maps[ m_mapIndex ];
}

//-----------------------------------------------------------------------------------------------
void Game::DestoryMaps()
{
    for ( int mapIndex = 0; mapIndex < static_cast< int >( m_maps.size() ); ++mapIndex )
    {
        Map* map = m_maps[ mapIndex ];
        if ( map )
        {
            delete map;
        }
    }
    m_maps.clear();
    m_map = nullptr;
}

//-----------------------------------------------------------------------------------------------
void Game::DestroyPlayerControllers()
{
    for ( int playerIndex = 0; playerIndex < static_cast< int >( m_playerControllers.size() ); ++playerIndex )
    {
        if ( m_playerControllers[ playerIndex ] )
        {
            delete m_playerControllers[ playerIndex ];
            m_playerControllers[ playerIndex ] = nullptr;
        }
    }
    m_playerControllers.clear();
}

//-----------------------------------------------------------------------------------------------
void Game::ResetGame()
{
    DestoryMaps();
    DestroyPlayerControllers();
    CreateMaps();
}

//-----------------------------------------------------------------------------------------------
void Game::CreatePlayerController( InputDeviceType inputDeviceType, int controllerIndex )
{
    PlayerController* playerController  = new PlayerController();
    playerController->m_controllerIndex = controllerIndex;
    playerController->m_inputDeviceType = inputDeviceType;
    for ( int playerIndex = 0; playerIndex < static_cast< int >( m_playerControllers.size() ); ++playerIndex )
    {
        if ( m_playerControllers[ playerIndex ] == nullptr )
        {
            m_playerControllers[ playerIndex ] = playerController;
            playerController->m_playerIndex    = playerIndex;
            return;
        }
    }
    m_playerControllers.push_back( playerController );
    playerController->m_playerIndex = static_cast< int >( m_playerControllers.size() ) - 1;
}

//-----------------------------------------------------------------------------------------------
int Game::GetJoinedPlayerCount() const
{
    int numOfJoinedPlayer = 0;
    for ( int i = 0; i < static_cast< int >( g_app->m_game->m_playerControllers.size() ); ++i )
    {
        if ( g_app->m_game->m_playerControllers[ i ] )
        {
            numOfJoinedPlayer++;
        }
    }
    return numOfJoinedPlayer;
}

//-----------------------------------------------------------------------------------------------
void Game::PlayMusic( std::string file )
{
    SoundID newMusicSoundID = g_engine->m_audio->CreateOrGetSound( file );
    float   musicVolume     = g_gameConfigBlackboard.GetValue( "musicVolume", 0.1f );

    if ( newMusicSoundID == m_currentMusicSoundID )
    {
        return;
    }

    if ( m_currentMusicPlaybackID != MISSING_SOUND_ID )
    {
        g_engine->m_audio->StopSound( m_currentMusicPlaybackID );
    }

    m_currentMusicPlaybackID = g_engine->m_audio->StartSound( newMusicSoundID, true, musicVolume );
    m_currentMusicSoundID    = newMusicSoundID;
}

//-----------------------------------------------------------------------------------------------
void Game::Play2DSoundOnce( std::string file, float volume )
{
    SoundID musicSoundID = g_engine->m_audio->CreateOrGetSound( file );
    g_engine->m_audio->StartSound( musicSoundID, false, volume );
}

//-----------------------------------------------------------------------------------------------
SoundPlaybackID Game::Play3DSoundOnce( std::string file, Vec3 const& position )
{
    SoundID musicSoundID = g_engine->m_audio->CreateOrGetSound( file );
    return g_engine->m_audio->StartSoundAt( musicSoundID, position, false, 1.f );
}

//-----------------------------------------------------------------------------------------------
void Game::PlayClickSound()
{
    std::string buttonClickSound = g_gameConfigBlackboard.GetValue( "buttonClickSound", "Data/Audio/Click.mp3" );
    Play2DSoundOnce( buttonClickSound );
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateNumListener()
{
    g_engine->m_audio->SetNumListeners( GetJoinedPlayerCount() );
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateListeners()
{
    for ( int playerIndex = 0; playerIndex < static_cast< int >( m_playerControllers.size() ); ++playerIndex )
    {
        PlayerController* playerController = m_playerControllers[ playerIndex ];

        if ( playerController && playerController->m_actorHandle.IsValid() )
        {
            Actor* possessedActor = playerController->GetActor();
            if ( !possessedActor )
            {
                return;
            }

            Mat44 listenerTransform = possessedActor->m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
            Vec3  listenerForward   = listenerTransform.GetIBasis3D();
            Vec3  listenerUp        = listenerTransform.GetKBasis3D();

            g_engine->m_audio->UpdateListener( playerController->m_playerIndex, possessedActor->m_position, listenerForward, listenerUp );
        }
    }
}

//-----------------------------------------------------------------------------------------------
void Game::UnpossessedAll()
{
    for ( int playerIndex = 0; playerIndex < static_cast< int >( m_playerControllers.size() ); ++playerIndex )
    {
        Actor* actor = m_playerControllers[ playerIndex ]->GetActor();
        if ( actor )
        {
            actor->OnUnpossessed();
        }
    }
}

void Game::SetLightConstants() const
{
    LightConstants lightingConstants     = {};
    lightingConstants.m_sunDirection     = Vec3( 0.f, 0.f, -1.f );
    lightingConstants.m_sunIntensity     = 0.85f;
    lightingConstants.m_ambientIntensity = 0.35f;

    g_engine->m_render->CopyCPUToGPU( &lightingConstants, sizeof( LightConstants ), m_lightCBO );
    g_engine->m_render->BindConstantBuffer( static_cast< int >( ConstantBufferSlot::Light ), m_lightCBO );
}

//-----------------------------------------------------------------------------------------------
bool Game::AreAllPlayersReady() const
{
    for ( PlayerController* playerController : m_playerControllers )
    {
        if ( playerController == nullptr )
        {
            continue;
        }

        if ( !playerController->m_isReady )
        {
            return false;
        }
    }

    return true;
}

//-----------------------------------------------------------------------------------------------
void Game::ResetPlayerReadyStates()
{
    for ( PlayerController* playerController : m_playerControllers )
    {
        if ( playerController == nullptr )
        {
            continue;
        }

        playerController->m_isReady = false;
    }
}

//-----------------------------------------------------------------------------------------------
void Game::CreatePlayerControllersForAutoChess()
{
    PlayerController* playerController1  = new PlayerController();
    playerController1->m_inputDeviceType = InputDeviceType::Keyboard;

    SpawnInfo spawnInfo1;
    spawnInfo1.m_name        = "Marine";
    spawnInfo1.m_position    = Vec3( 3.0f, -4.0f, 5.0f );
    spawnInfo1.m_orientation = EulerAngles( 90.f, 45.f, 0.f );

    Actor* player1                   = m_map->SpawnActor( spawnInfo1 );
    playerController1->m_actorHandle = player1->m_handle;
    playerController1->m_map         = m_map;
    playerController1->m_team        = "player1";
    player1->OnPossessed( playerController1 );

    m_playerControllers.push_back( playerController1 );

    PlayerController* playerController2  = new PlayerController();
    playerController2->m_inputDeviceType = InputDeviceType::Keyboard;

    SpawnInfo spawnInfo2;
    spawnInfo2.m_name        = "Marine";
    spawnInfo2.m_position    = Vec3( 4.0f, 12.8f, 5.0f );
    spawnInfo2.m_orientation = EulerAngles( -90.f, 45.f, 0.f );

    Actor* player2                   = m_map->SpawnActor( spawnInfo2 );
    playerController2->m_actorHandle = player2->m_handle;
    playerController2->m_map         = m_map;
    playerController2->m_team        = "player2";
    player2->OnPossessed( playerController2 );

    m_playerControllers.push_back( playerController2 );

    m_currentPlayerController = playerController1;
}

//-----------------------------------------------------------------------------------------------
bool Game::IsControllerAssigned( int controllerIndex ) const
{
    for ( int playerIndex = 0; playerIndex < static_cast< int >( m_playerControllers.size() ); ++playerIndex )
    {
        PlayerController* playerController = m_playerControllers[ playerIndex ];
        if ( playerController && playerController->m_controllerIndex == controllerIndex )
        {
            return true;
        }
    }
    return false;
}
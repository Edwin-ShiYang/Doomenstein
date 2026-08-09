#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Clock.hpp"

#include "Game/GameGold.hpp"
#include "Game/Game.hpp"
#include "Game/Map.hpp"
#include "Game/TextBlock.hpp"
#include "Game/MapDefinition.hpp"
#include "Game/GameCommon.hpp"
#include "Game/TileDefinition.hpp"
#include "Game/ActorDefinition.hpp"

//-----------------------------------------------------------------------------------------------
GameGold::GameGold()
	: m_screenCamera( new Camera() )
	, m_worldCamera( new Camera() )
	, m_clock( new Clock( Clock::GetSystemClock() ) )
{
	std::string actorDefinitionsPath = g_gameConfigBlackboard.GetValue( "actorDefinitionsPath", "Data/Definitions/ActorDefinitions.xml" );
	std::string projectileActorDefinitionsPath = g_gameConfigBlackboard.GetValue( "projectileActorDefinitionsPath", "Data/Definitions/ProjectileActorDefinitionsPath.xml" );

	TileDefinition::InitializeDefinitions();
	MapDefinition::InitializeDefinitions();
	ActorDefinition::InitializeDefinitions( projectileActorDefinitionsPath );
	WeaponDefinition::InitializeDefinitions();
	ActorDefinition::InitializeDefinitions( actorDefinitionsPath );

	m_worldCamera->SetCameraToRenderTransform( Mat44::MakeCameraToRenderTransform() );
}


//-----------------------------------------------------------------------------------------------
GameGold::~GameGold()
{
	delete m_worldCamera;
	m_worldCamera = nullptr;

	delete m_screenCamera;
	m_screenCamera = nullptr;
}


//-----------------------------------------------------------------------------------------------
void GameGold::Startup()
{

}


//-----------------------------------------------------------------------------------------------
void GameGold::Shutdown()
{
}


//-----------------------------------------------------------------------------------------------
void GameGold::BeginFrame()
{
}


//-----------------------------------------------------------------------------------------------
void GameGold::EndFrame()
{
}


//-----------------------------------------------------------------------------------------------
void GameGold::EnterState( GameState state )
{
	switch ( state )
	{
		case GameState::ATTRACT:
		{
			break;
		}
		case GameState::PLAYING:
			CreatePlayerControllers();
			CreateMap();
			break;

		default:
			break;
	}
}




void GameGold::ExitState( GameState state )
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

		default:
			break;
	}
}

//-----------------------------------------------------------------------------------------------
void GameGold::Update()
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
		UpdateAttractMode();
	}

	if ( m_currentState == GameState::PLAYING )
	{
		g_engine->m_input->SetCursorMode( CursorMode::POINTER );
		if ( m_map ) 
		{
			m_map->Update();
		}
	}

	UpdateCameras();
}


//-----------------------------------------------------------------------------------------------
void GameGold::UpdateAttractMode()
{
	if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_SPACE ) )
	{
		m_nextState = GameState::PLAYING;
	}
}


//-----------------------------------------------------------------------------------------------
void GameGold::UpdateCameras()
{
	m_screenCamera->SetOrthographicView( m_bound.m_mins, m_bound.m_maxs );
}


//-----------------------------------------------------------------------------------------------
void GameGold::Render() const
{
	g_engine->m_render->ClearScreen( Rgba8( 0, 0, 0 ) );

	if ( m_currentState == GameState::ATTRACT )
	{
		RenderAttractMode();
		return;
	}

	//if ( m_map )
	//{
	//	m_map->Render( playerController->m_worldCamera );
	//}
	//g_engine->m_render->EndCamera( *playerController->m_worldCamera );
}


//-----------------------------------------------------------------------------------------------
void GameGold::RenderAttractMode() const
{
	g_engine->m_render->BeginCamera( *m_screenCamera );
	TextBlock text = TextBlock( "GOLD", m_bound, 100.f, Vec2( 0.5f, 0.5f ), Rgba8::CATPPUCCIN_SKY );
	text.Render();

	g_engine->m_render->EndCamera( *m_screenCamera );
}


//-----------------------------------------------------------------------------------------------
void GameGold::CreateMap()
{
	MapDefinition const* mapDef = MapDefinition::GetByName( "AutoChessMap" );
	m_map = new Map( this, mapDef );
}


//-----------------------------------------------------------------------------------------------
void GameGold::CreatePlayerControllers()
{
	PlayerController* player1 = new PlayerController();
	player1->m_worldCamera = m_worldCamera;
	m_players.push_back( player1 );

	PlayerController* player2 = new PlayerController();
	player2->m_worldCamera = m_worldCamera;
	m_players.push_back( player2 );
}

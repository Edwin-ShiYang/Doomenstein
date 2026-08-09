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
#include "Game.hpp"


//-----------------------------------------------------------------------------------------------
class RandomNumberGenerator;
extern RandomNumberGenerator g_rng;


//-----------------------------------------------------------------------------------------------
class  Camera;
class  Clock;
class  Entity;
class  Map;
class  Actor;
class  GoldMap;
class  PlayerController;
struct Vertex;



//-----------------------------------------------------------------------------------------------
class GameGold : public Game
{
public:
	GameGold();
	~GameGold();

	void                             Startup();
	void                             Shutdown();

	void                             BeginFrame();
	void                             EndFrame();

	void                             EnterState( GameState state ) override;
	void                             ExitState( GameState state ) override;

	void		                     Update() override;
	void		                     UpdateAttractMode() override;
	void                             UpdateCameras();

	void		                     Render() const override;
	void		                     RenderAttractMode() const override;

	void                             CreateMap();
	void                             CreatePlayerControllers();

public:
	Clock*                           m_clock = nullptr;

	std::vector< PlayerController* > m_players;
	PlayerController*                m_playerController;

	GameState                        m_currentState = GameState::ATTRACT;
	GameState                        m_nextState    = GameState::ATTRACT;
	Map*                             m_map          = nullptr;
	AABB2                            m_bound        = AABB2( 0.f, 0.f, 1600.f, 800.f );

	Camera*                          m_screenCamera = nullptr;
	Camera*                          m_worldCamera  = nullptr;
};
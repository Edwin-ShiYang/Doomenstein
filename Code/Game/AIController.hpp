#pragma once


//-----------------------------------------------------------------------------------------------
#include "Game/Controller.hpp"


//-----------------------------------------------------------------------------------------------
class AIController : public Controller
{
public:
	AIController( Map* map, ActorHandle const& actorHandle );
	~AIController();
	
	void Update();
	void DamagedBy( ActorHandle targetActorHandle );


	ActorHandle m_targetActorHandle = ActorHandle::INVALID;


#pragma region Gold
	void RunAutoChessAI();
	Actor* FindClosestTarget( Actor* actor );
#pragma endregion

};
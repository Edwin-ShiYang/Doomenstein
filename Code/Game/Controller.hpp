#pragma once


//-----------------------------------------------------------------------------------------------
#include "Game/ActorHandle.hpp"


//-----------------------------------------------------------------------------------------------
class Map;
class Actor;


//-----------------------------------------------------------------------------------------------
class Controller
{
public:
	Controller() = default;
	Controller( Map* map, ActorHandle const& actorHandle );
	virtual ~Controller() = default;

	void   Possess( ActorHandle const& actorHandle );
	Actor* GetActor() const;

	ActorHandle m_actorHandle = ActorHandle::INVALID;
	Map*        m_map         = nullptr;
};
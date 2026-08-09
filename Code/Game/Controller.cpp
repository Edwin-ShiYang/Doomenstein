#include "Game/Controller.hpp"
#include "Game/AIController.hpp"
#include "Game/ActorDefinition.hpp"
#include "Game/Map.hpp"


//-----------------------------------------------------------------------------------------------
Controller::Controller( Map* map, ActorHandle const& actorHandle )
	: m_map( map )
	, m_actorHandle( actorHandle )

{
}


//-----------------------------------------------------------------------------------------------
void Controller::Possess( ActorHandle const& actorHandle )
{
	Actor* oldPossessedActor = GetActor();
	oldPossessedActor->OnUnpossessed();

	m_actorHandle = actorHandle;
	Actor* newPossessedActor = GetActor();
	newPossessedActor->OnPossessed( dynamic_cast< PlayerController* >( this ) );
}


//-----------------------------------------------------------------------------------------------
Actor* Controller::GetActor() const
{
	if ( m_actorHandle == ActorHandle::INVALID )
	{
		return nullptr;
	}

	unsigned int index = m_actorHandle.GetIndex();
	
	return m_map->m_actors [ index ];
}
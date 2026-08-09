#pragma once


//-----------------------------------------------------------------------------------------------
#include "Engine/Core/XmlUtils.hpp"
#include "Engine/Renderer/SpriteAnimDefinition.hpp"
#include <map>

//-----------------------------------------------------------------------------------------------
class ActorDefinition;
class SpriteSheet;

//-----------------------------------------------------------------------------------------------
class SpriteAnimationGroupDefinition
{
public:
	bool LoadFromXmlElement( XmlElement const& element );

	const SpriteAnimDefinition& GetAnimationForDirection( Vec3 const& direction ) const;
	float GetDuration() const;

private:
	SpriteAnimPlaybackType GetPlaybackTypeFromString() const;

public:
	std::string                         m_name;
	std::string                         m_playbackMode = "UNKNOWN MODE";
	bool                                m_scaleBySpeed = false;
	std::vector< Vec3 >                 m_directions;

	std::vector< SpriteAnimDefinition > m_spriteAnimationDefinitions;
	ActorDefinition*                    m_actorDef;

#pragma region Gold
public:
	float                               m_scale = 0.5f;
#pragma endregion

};
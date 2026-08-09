#pragma once


//-----------------------------------------------------------------------------------------------
#include "Engine/Math/Vec3.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Core/XmlUtils.hpp"
#include <string>


//-----------------------------------------------------------------------------------------------
class ActorDefinition;


//-----------------------------------------------------------------------------------------------
class SpawnInfo 
{
public:
	SpawnInfo() = default;
	explicit SpawnInfo( std::string const& name, std::string const& faction, Vec3 const& position, EulerAngles const& orientation );
	~SpawnInfo() = default;

	bool             LoadFromXmlElement( XmlElement const& element );
	std::string      m_name            = "UNKNOWN NAME";
	std::string      m_faction         = "UNKNOWN FACTION";
	Vec3             m_position        = Vec3::ZERO;
	EulerAngles      m_orientation     = EulerAngles::ZERO;
	Vec3             m_velocity        = Vec3::ZERO;

	ActorDefinition const* m_actorDefinition  = nullptr;
};
#include "Game/SpawnInfo.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"


//-----------------------------------------------------------------------------------------------
SpawnInfo::SpawnInfo( std::string const& name, std::string const& faction, Vec3 const& position, EulerAngles const& orientation )
	: m_name( name )
	, m_faction( faction )
	, m_position( position )
	, m_orientation( orientation )
{
}


//-----------------------------------------------------------------------------------------------
bool SpawnInfo::LoadFromXmlElement( XmlElement const& element )
{
	m_name        = ParseXmlAttribute( element, "actor",       m_name );
	m_faction     = ParseXmlAttribute( element, "faction",     m_faction );
	m_position    = ParseXmlAttribute( element, "position",    m_position );
	m_orientation = ParseXmlAttribute( element, "orientation", m_orientation );

	return true;
}

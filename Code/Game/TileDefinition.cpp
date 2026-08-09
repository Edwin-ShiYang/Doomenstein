#include "Game/TileDefinition.hpp"
#include "Game/GameCommon.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"


//-----------------------------------------------------------------------------------------------
std::vector< TileDefinition* > TileDefinition::s_definitions;


//-----------------------------------------------------------------------------------------------
bool TileDefinition::LoadFromXmlElement( XmlElement const& element )
{
	m_name                = ParseXmlAttribute( element, "name", m_name );
	GUARANTEE_OR_DIE( !m_name.empty(), Stringf( "TileDefinition::LoadFromXmlElement - name is empty!" ) );

	m_isSolid             = ParseXmlAttribute( element, "isSolid", m_isSolid );
	m_mapImagePixelColor  = ParseXmlAttribute( element, "mapImagePixelColor",  m_mapImagePixelColor );
	m_floorSpriteCoords   = ParseXmlAttribute( element, "floorSpriteCoords",   m_floorSpriteCoords );
	m_ceilingSpriteCoords = ParseXmlAttribute( element, "ceilingSpriteCoords", m_ceilingSpriteCoords );
	m_wallSpriteCoords    = ParseXmlAttribute( element, "wallSpriteCoords",    m_wallSpriteCoords );

	return true;
}


//-----------------------------------------------------------------------------------------------
void TileDefinition::InitializeDefinitions()
{
	XmlDocument tileDefsXml;
	std::string filePath = g_gameConfigBlackboard.GetValue( "tileDefinitionPath", "Data/Definitions/tileDefinitions.xml" );
	XmlResult result = tileDefsXml.LoadFile( filePath.c_str() );
	GUARANTEE_OR_DIE( result == XML_SUCCESS, Stringf( "Failed to load tile defs file: %s", filePath.c_str() ) );

	XmlElement* rootElement = tileDefsXml.RootElement();
	GUARANTEE_OR_DIE( rootElement, Stringf( "Root Element is not found!" ) );

	XmlElement* tileDefElement = rootElement->FirstChildElement();
	while ( tileDefElement )
	{
		std::string elementName = tileDefElement->Name();
		GUARANTEE_OR_DIE( elementName == "TileDefinition", Stringf( "Root child is not TileDefinition" ) );

		TileDefinition* tileDef = new TileDefinition();
		tileDef->LoadFromXmlElement( *tileDefElement );
		s_definitions.push_back( tileDef );

		tileDefElement = tileDefElement->NextSiblingElement();
	}
}


//-----------------------------------------------------------------------------------------------
void TileDefinition::ClearDefinitions()
{
	for ( int tileIndex = 0; tileIndex < static_cast< int >( s_definitions.size() ); ++ tileIndex )
	{
		if ( s_definitions [ tileIndex ] )
		{
			delete s_definitions [ tileIndex ];
			s_definitions [ tileIndex ] = nullptr;
		}
	}
}


//-----------------------------------------------------------------------------------------------
const TileDefinition* TileDefinition::GetByName( std::string const& name )
{
	for ( int tileIndex = 0; tileIndex < static_cast< int >( s_definitions.size() ); ++ tileIndex )
	{
		TileDefinition* tileDef = s_definitions [ tileIndex ];
		if ( tileDef->m_name == name )
		{
			return tileDef;
		}
	}
	return nullptr;
}


//-----------------------------------------------------------------------------------------------
const TileDefinition* TileDefinition::GetByImagePixelColor( Rgba8 const& color )
{
	for ( int tileIndex = 0; tileIndex < static_cast< int >( s_definitions.size() ); ++ tileIndex )
	{
		TileDefinition* tileDef = s_definitions [ tileIndex ];
		if ( tileDef->m_mapImagePixelColor.IsRGBEqual( color ) )
		{
			return tileDef;
		}
	}
	return nullptr;
}

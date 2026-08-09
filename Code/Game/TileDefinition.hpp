#pragma once


//-----------------------------------------------------------------------------------------------
#include "Engine/Core/XmlUtils.hpp"


//-----------------------------------------------------------------------------------------------
class TileDefinition
{
public:
	TileDefinition() = default;

	bool         LoadFromXmlElement( XmlElement const& element );
	
	static void  InitializeDefinitions();
	static void  ClearDefinitions();
	static const TileDefinition* GetByName( std::string const& name );
	static const TileDefinition* GetByImagePixelColor( Rgba8 const& color );
	
	static std::vector< TileDefinition* > s_definitions;

	std::string m_name                 = "UNNAMED TILE TYPE";
	bool        m_isSolid              = false;
	Rgba8       m_mapImagePixelColor   = Rgba8::WHITE;
	IntVec2     m_floorSpriteCoords    = IntVec2( -1, -1 );
	IntVec2     m_ceilingSpriteCoords  = IntVec2( -1, -1 );
	IntVec2     m_wallSpriteCoords     = IntVec2( -1, -1 );
};
#include "Game/Tile.hpp"


//-----------------------------------------------------------------------------------------------
Tile::Tile( TileDefinition const* tileDef, IntVec2 const& tileCoords )
	: m_tileDef( tileDef )
	, m_tileCoords( tileCoords )
{
}


//-----------------------------------------------------------------------------------------------
bool Tile::IsSolid() const
{
	return m_tileDef->m_isSolid;
}


//-----------------------------------------------------------------------------------------------
TileDefinition const& Tile::GetDef() const
{
	return *m_tileDef;
}
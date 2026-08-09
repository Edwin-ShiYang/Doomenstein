#pragma once


//-----------------------------------------------------------------------------------------------
#include "Game/TileDefinition.hpp"
#include "Engine/Math/AABB3.hpp"


//-----------------------------------------------------------------------------------------------
class Tile
{
public:
	Tile() = default;
	~Tile() = default;
	explicit Tile( TileDefinition const* tileDef, IntVec2 const& tileCoords );

	bool			      IsSolid()       const;
	TileDefinition const& GetDef()        const;

	TileDefinition const* m_tileDef = nullptr;
	IntVec2				  m_tileCoords = IntVec2( -1, -1 );
	AABB3                 m_bounds;
};
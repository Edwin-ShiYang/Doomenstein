#include "Game/Game.hpp"
#include "Game/Cube.hpp"
#include "Game/Entity.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Core/Engine.hpp"


//-----------------------------------------------------------------------------------------------
Cube::Cube( Game* owner, const Rgba8& color )
	: Prop( owner, color )
{
	AABB3 bounds = AABB3( Vec3( -0.5f, -0.5f, -0.5f ), Vec3( 0.5f, 0.5f, 0.5f ) );
	AddVertsForAABB3D( m_vertexes, bounds, color );
}


//-----------------------------------------------------------------------------------------------
Cube::Cube( Game* owner, Rgba8 const& colorXPos, Rgba8 const& colorXNeg, Rgba8 const& colorYPos, Rgba8 const& colorYNeg, Rgba8 const& colorZPos, Rgba8 const& colorZNeg )
	: Prop( owner )
	, m_colorXPos( colorXPos )
	, m_colorXNeg( colorXNeg )
	, m_colorYPos( colorYPos )
	, m_colorYNeg( colorYNeg )
	, m_colorZPos( colorZPos )
	, m_colorZNeg( colorZNeg )
{
	AABB3 bounds = AABB3( Vec3( -0.5f, -0.5f, -0.5f ), Vec3( 0.5f, 0.5f, 0.5f ) );
	AddVertsForAABB3D( m_vertexes, bounds, colorXPos, colorXNeg, colorYPos, colorYNeg, colorZPos, colorZNeg );
}


//-----------------------------------------------------------------------------------------------
Cube::~Cube()
{
}


//-----------------------------------------------------------------------------------------------
void Cube::Update()
{
	Prop::Update();
}


//-----------------------------------------------------------------------------------------------
void Cube::Render() const
{
	Prop::Render();
}

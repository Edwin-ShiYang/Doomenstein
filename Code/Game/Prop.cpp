#include "Game/Prop.hpp"
#include "Game/Game.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Clock.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"


//-----------------------------------------------------------------------------------------------
Prop::Prop( Game* owner, Rgba8 const& color )
	: Entity( owner )

{
	m_color = color;
}


//-----------------------------------------------------------------------------------------------
void Prop::Render() const
{
	g_engine->m_render->SetBlendMode( BlendMode::OPAQUE );
	Entity::Render();
	g_engine->m_render->DrawVertexArray( m_vertexes );
}


//-----------------------------------------------------------------------------------------------
void Prop::Update()
{
	float deltaSeconds = static_cast< float > ( m_game->m_clock->GetDeltaSeconds() );
	m_orientation.m_yawDegrees   += m_angularVelocity.m_yawDegrees   * deltaSeconds;
	m_orientation.m_pitchDegrees += m_angularVelocity.m_pitchDegrees * deltaSeconds;
	m_orientation.m_rollDegrees  += m_angularVelocity.m_rollDegrees  * deltaSeconds;
}
#include "Game/TextBlock.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Vertex.hpp"

#include <vector>


//-----------------------------------------------------------------------------------------------
TextBlock::TextBlock( std::string const& text, AABB2 const& bounds, float fontSize, Vec2 const& alignment, Rgba8 const& fontColor )
	: m_text( text )
	, m_bounds( bounds )
	, m_fontSize( fontSize )
	, m_alignment( alignment )
	, m_fontColor( fontColor )
{
}


//-----------------------------------------------------------------------------------------------
void TextBlock::Render() const
{
	std::vector< Vertex > verts;
	BitmapFont* font = g_engine->m_render->m_loadedFontsByName [ "SquirrelFixedFont" ];
	g_engine->m_render->BindTexture( &font->GetTexture() );
	font->AddVertsForTextInBox2D( verts, m_text, m_bounds, m_fontSize, m_fontColor, 1.f, m_alignment, TextDrawMode::OVERRUN );
	g_engine->m_render->DrawVertexArray( verts );
	g_engine->m_render->BindTexture( nullptr );
}

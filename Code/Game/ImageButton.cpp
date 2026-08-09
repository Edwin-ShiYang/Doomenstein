#include "Game/ImageButton.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Vertex.hpp"

#include <vector>
#include "Engine/Core/VertexUtils.hpp"
#include "Card.hpp"

//-----------------------------------------------------------------------------------------------
ImageButton::ImageButton( Card card, AABB2 const& bounds, float fontSize, Vec2 const& alignment, Rgba8 const& fontColor /*= Rgba8::WHITE */ )
	: m_card( card )
	, m_bounds( bounds )
	, m_fontSize( fontSize )
	, m_alignment( alignment )
	, m_fontColor( fontColor )
{
}


//-----------------------------------------------------------------------------------------------
void ImageButton::Render() const
{
	CardDefinition const* cardDef = m_card.m_definition;

	if ( !m_card.m_definition )
	{
		std::vector< Vertex > backgroundVerts;
		AddVertsForAABB2D( backgroundVerts, m_bounds, Rgba8::BLACK );

		Texture* backgroundTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/UI/bone_breakers.png" );
		g_engine->m_render->BindTexture( backgroundTexture );
		g_engine->m_render->DrawVertexArray( backgroundVerts );
		g_engine->m_render->BindTexture( nullptr );
		return;
	}

	Rgba8 color;
	if ( cardDef->m_cost == 1 )
	{
		color = Rgba8::WHITE;
	}
	else if ( cardDef->m_cost == 2 )
	{
		color = Rgba8::CATPPUCCIN_GREEN;
	}
	else if ( cardDef->m_cost == 3 )
	{
		color = Rgba8::CATPPUCCIN_BLUE;
	}
	else if ( cardDef->m_cost == 4 )
	{
		color = Rgba8::CATPPUCCIN_MAUVE;
	}
	else if ( cardDef->m_cost == 5 )
	{
		color = Rgba8::CATPPUCCIN_YELLOW;
	}

	std::vector< Vertex > backgroundVerts;
	AddVertsForAABB2D( backgroundVerts, m_bounds, color );

	Texture* backgroundTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/UI/bone_breakers.png" );
	g_engine->m_render->BindTexture( backgroundTexture );
	g_engine->m_render->DrawVertexArray( backgroundVerts );
	g_engine->m_render->BindTexture( nullptr );

	std::vector< Vertex > buttonVerts;
	float padding = 15.f;
	AddVertsForAABB2D( buttonVerts, AABB2( m_bounds.m_mins.x + padding, m_bounds.m_mins.y + padding, m_bounds.m_maxs.x - padding, m_bounds.m_maxs.y - padding ), color );

	Texture* cardTexture = g_engine->m_render->CreateOrGetTextureFromFile( cardDef->m_file.c_str() );
	g_engine->m_render->BindTexture( cardTexture );
	g_engine->m_render->DrawVertexArray( buttonVerts );
	g_engine->m_render->BindTexture( nullptr );


	std::vector< Vertex > costVerts;
	AddVertsForAABB2D( costVerts, AABB2( m_bounds.m_mins.x, m_bounds.m_mins.y - 24.f, m_bounds.m_maxs.x, m_bounds.m_maxs.y - 154.f ), color );
	g_engine->m_render->BindTexture( backgroundTexture );
	g_engine->m_render->DrawVertexArray( costVerts );
	g_engine->m_render->BindTexture( nullptr );


	std::vector<Vertex> costIconVerts;
	Texture* costIconTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/UI/gold.png" );
	g_engine->m_render->BindTexture( costIconTexture );
	AABB2 costIconBounds = AABB2( m_bounds.m_mins.x + 60.f, m_bounds.m_mins.y - 24.f, m_bounds.m_maxs.x - 70.f, m_bounds.m_maxs.y - 154.f );
	AddVertsForAABB2D( costIconVerts, costIconBounds, Rgba8::WHITE );
	g_engine->m_render->DrawVertexArray( costIconVerts );
	g_engine->m_render->BindTexture( nullptr );



	std::vector< Vertex > textVerts;
	std::string costText = Stringf( "%d", cardDef->m_cost );
	BitmapFont* font = g_engine->m_render->m_loadedFontsByName [ "SquirrelFixedFont" ];
	g_engine->m_render->BindTexture( &font->GetTexture() );

	font->AddVertsForTextInBox2D( textVerts, costText, AABB2( m_bounds.m_mins.x, m_bounds.m_mins.y - 24.f, m_bounds.m_maxs.x, m_bounds.m_maxs.y - 154.f ), m_fontSize, color, 1.f, m_alignment, TextDrawMode::OVERRUN );
	g_engine->m_render->DrawVertexArray( textVerts );
	g_engine->m_render->BindTexture( nullptr );
}
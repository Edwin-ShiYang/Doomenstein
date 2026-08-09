#pragma once


//-----------------------------------------------------------------------------------------------
#include "Engine/Math/AABB2.hpp"
#include "Engine/Core/Rgba8.hpp"
#include <string>
#include "Card.hpp"


//-----------------------------------------------------------------------------------------------
struct ImageButton
{
public:
	ImageButton( Card card, AABB2 const& bounds, float fontSize, Vec2 const& alignment, Rgba8 const& fontColor = Rgba8::WHITE );
	void Render() const;

	Card        m_card;
	float       m_fontSize;
	Vec2        m_alignment;
	AABB2       m_bounds;
	Rgba8       m_fontColor;
};
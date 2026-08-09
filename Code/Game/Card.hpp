#pragma once


//-----------------------------------------------------------------------------------------------
#include "Game/WeaponDefinition.hpp"
#include "Game/CardDefinition.hpp"


//-----------------------------------------------------------------------------------------------
class Actor;


//-----------------------------------------------------------------------------------------------
class Card
{
public:
	Card() = default;
	Card( CardDefinition const* cardDefinition );
	~Card() = default;

	CardDefinition  const* m_definition = nullptr;
	bool                   m_isSold     = false;
	Rgba8                  m_color      = Rgba8::WHITE;
};
#pragma once

//-----------------------------------------------------------------------------------------------
#include "Engine/Core/NamedStrings.hpp"

//-----------------------------------------------------------------------------------------------
extern NamedStrings g_gameConfigBlackboard;

//-----------------------------------------------------------------------------------------------

struct LightConstants
{
    Vec3  m_sunDirection;
    float m_sunIntensity;
    float m_ambientIntensity;
    float m_padding0;
    float m_padding1;
    float m_padding2;
};

//-----------------------------------------------------------------------------------------------
constexpr char const* GAME_CONFIG_PATH = "Data/GameConfig.xml";
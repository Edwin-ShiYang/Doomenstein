#pragma once


//-----------------------------------------------------------------------------------------------
#include "Engine/Core/XmlUtils.hpp"
#include "Engine/Renderer/SpriteAnimDefinition.hpp"
#include <map>

//-----------------------------------------------------------------------------------------------
class Texture;


//-----------------------------------------------------------------------------------------------
class WeaponDefinition 
{
public:
	WeaponDefinition()  = default;
	~WeaponDefinition() = default;

	bool           LoadFromXmlElement( XmlElement const& element );
	void           LoadDataFromChildElement( XmlElement const& parentElement, std::string const& elementName );
	Texture const* CreateOrGetTextureFromFile( XmlElement const& element, std::string const& file );
	SpriteAnimDefinition const& GetSpriteAnimationDefinitionByName( std::string const& name ) const;

	static void  InitializeDefinitions();
	static void  ClearDefinitions();
	static const WeaponDefinition* GetByName( std::string const& name );

	static std::vector< WeaponDefinition* > s_definitions;

	std::string      m_name            = "UNKNOWN NAME";
	float            m_refireTime      = 0.f;
	int              m_rayCount        = 0;
	float            m_rayCone         = 0.f;
	float            m_rayRange        = 0.f;
	FloatRange       m_rayDamage       = FloatRange( 0.f, 0.f ); 
	float            m_rayImpulse      = 0.f;
	int              m_projectileCount = 0;
	float            m_projectileCone  = 0.f;
	float            m_projectileSpeed = 0.f;
	std::string      m_projectileActor = "UNKNOWN NAME";
	int              m_meleeCount      = 0;
	float            m_meleeRange      = 0.f;
	float            m_meleeArc        = 0.f;
	FloatRange       m_meleeDamage     = FloatRange( 0.f, 0.f );
	float            m_meleeImpulse    = 0.f;

#pragma region HUD
	std::string                                    m_shader         = "Default";
	Texture const*                                 m_baseTexture    = nullptr;
	Texture const*                                 m_reticleTexture = nullptr;
	IntVec2                                        m_reticleSize    = IntVec2( 1, 1 );
	IntVec2                                        m_spriteSize     = IntVec2( 1, 1 );
	Vec2                                           m_spritePivot    = Vec2( 0.5f, 0.f );

	std::string                                    m_weaponShader;
	std::map< std::string, SpriteAnimDefinition  > m_spriteAnimDefinitions;
#pragma endregion

#pragma region Sounds
	std::string                                    m_soundName     = "UNKNOWN NAME";
	std::string                                    m_soundFilePath = "UNKNOWN FILE";
#pragma endregion
};
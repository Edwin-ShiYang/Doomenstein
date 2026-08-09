#include "Game/WeaponDefinition.hpp"
#include "Game/GameCommon.hpp"

#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/Engine.hpp"


//-----------------------------------------------------------------------------------------------
std::vector< WeaponDefinition* > WeaponDefinition::s_definitions;


//-----------------------------------------------------------------------------------------------
bool WeaponDefinition::LoadFromXmlElement( XmlElement const& element )
{
	m_name            = ParseXmlAttribute( element, "name",           m_name             );
	m_refireTime      = ParseXmlAttribute( element, "refireTime",      m_refireTime      );
	m_rayCount        = ParseXmlAttribute( element, "rayCount",        m_rayCount        );
	m_rayCone         = ParseXmlAttribute( element, "rayCone",         m_rayCone         );
	m_rayRange        = ParseXmlAttribute( element, "rayRange",        m_rayRange        );
	m_rayDamage       = ParseXmlAttribute( element, "rayDamage",       m_rayDamage, '~'  );
	m_rayImpulse      = ParseXmlAttribute( element, "rayImpulse",      m_rayImpulse      );
	m_projectileCount = ParseXmlAttribute( element, "projectileCount", m_projectileCount );
	m_projectileCone  = ParseXmlAttribute( element, "projectileCone",  m_projectileCone  );
	m_projectileSpeed = ParseXmlAttribute( element, "projectileSpeed", m_projectileSpeed );
	m_projectileActor = ParseXmlAttribute( element, "projectileActor", m_projectileActor );
	m_meleeCount      = ParseXmlAttribute( element, "meleeCount",      m_meleeCount      );
	m_meleeRange      = ParseXmlAttribute( element, "meleeRange",      m_meleeRange      );
	m_meleeArc        = ParseXmlAttribute( element, "meleeArc",        m_meleeArc        ); 
	m_meleeDamage     = ParseXmlAttribute( element, "meleeDamage",     m_meleeDamage, '~');
	m_meleeImpulse    = ParseXmlAttribute( element, "meleeImpulse",    m_meleeImpulse    );

	LoadDataFromChildElement( element, "HUD" );
	LoadDataFromChildElement( element, "Sounds" );


	return false;
}


//-----------------------------------------------------------------------------------------------
void WeaponDefinition::LoadDataFromChildElement( XmlElement const& parentElement, std::string const& elementName )
{
	XmlElement const* element = parentElement.FirstChildElement( elementName.c_str() );
	if ( !element )
	{
		return;
	}

	if ( elementName == "HUD" )
	{
		m_shader         = ParseXmlAttribute( *element, "shader",         m_shader         );
		m_reticleSize    = ParseXmlAttribute( *element, "reticleSize",    m_reticleSize    );
		m_spriteSize     = ParseXmlAttribute( *element, "spriteSize",     m_spriteSize     );
		m_spritePivot    = ParseXmlAttribute( *element, "spritePivot",    m_spritePivot    ); 

		m_baseTexture    = CreateOrGetTextureFromFile( *element, "baseTexture" );
		m_reticleTexture = CreateOrGetTextureFromFile( *element, "reticleTexture" );

		// <Animation> 
		XmlElement const* animationElement = element->FirstChildElement( "Animation" );
		GUARANTEE_OR_DIE( animationElement, Stringf( "animationElement is not Found" ) );
		while ( animationElement )
		{
			std::string spriteSheetPath = ParseXmlAttribute( *animationElement, "spriteSheet", "EMPTY PATH" );
			GUARANTEE_OR_DIE( spriteSheetPath != "EMPTY PATH", Stringf( "WeaponDefinition::LoadDataFromChildElement - spriteSheetPath is EMPTY!!" ) );

			Texture* texture = g_engine->m_render->CreateOrGetTextureFromFile( spriteSheetPath.c_str() );
			GUARANTEE_OR_DIE( texture, Stringf( "WeaponDefinition::LoadDataFromChildElement - texture is null!!" ) );

			float         secondsPerFrame  = ParseXmlAttribute( *animationElement, "secondsPerFrame", 1.0f );
			std::string   animationName    = ParseXmlAttribute( *animationElement, "name", "UNKNOWN NAME" );
			IntVec2       cellCount        = ParseXmlAttribute( *animationElement, "cellCount", IntVec2( 1, 1 ) );
			SpriteSheet*  spriteSheet      = new SpriteSheet( *texture, cellCount );

			SpriteAnimDefinition spriteAnimationDefinition = SpriteAnimDefinition( *spriteSheet, 1.0f / secondsPerFrame, SpriteAnimPlaybackType::ONCE );
			spriteAnimationDefinition.LoadFromXmlElement( *animationElement );
			m_spriteAnimDefinitions.emplace( animationName, spriteAnimationDefinition );

			animationElement = animationElement->NextSiblingElement();
		}
	}

	if ( elementName == "Sounds" ) 
	{
		XmlElement const* soundElement = element->FirstChildElement( "Sound" );
		GUARANTEE_OR_DIE( soundElement, Stringf( "soundElement is not Found" ) );
		while ( soundElement )
		{
			m_soundName     = ParseXmlAttribute( *soundElement, "sound", m_soundName     );
			m_soundFilePath = ParseXmlAttribute( *soundElement, "name",  m_soundFilePath );
			g_engine->m_audio->CreateOrGetSound( m_soundFilePath, SoundType::Sound3D     );

			soundElement = soundElement->NextSiblingElement();
		}
	}
}


//-----------------------------------------------------------------------------------------------
Texture const* WeaponDefinition::CreateOrGetTextureFromFile( XmlElement const& element, std::string const& file )
{
	std::string filePath = ParseXmlAttribute( element, file.c_str(), "Default" );
	return g_engine->m_render->CreateOrGetTextureFromFile( filePath.c_str() );
}


//-----------------------------------------------------------------------------------------------
SpriteAnimDefinition const& WeaponDefinition::GetSpriteAnimationDefinitionByName( std::string const& name ) const
{
	auto iter = m_spriteAnimDefinitions.find( name );
	if ( iter != m_spriteAnimDefinitions.end() )
	{
		return iter->second;
	}
	ERROR_AND_DIE( Stringf( "Animation '%s' not found", name.c_str() ) );
}


//-----------------------------------------------------------------------------------------------
void WeaponDefinition::InitializeDefinitions()
{
	XmlDocument weaponDefsXml;
	std::string filePath = g_gameConfigBlackboard.GetValue( "weaponDefinitionsPath", "Data/Definitions/WeaponDefinitions.xml" );
	XmlResult result = weaponDefsXml.LoadFile( filePath.c_str() );
	GUARANTEE_OR_DIE( result == XML_SUCCESS, Stringf( "Failed to load weapon defs file: %s", filePath.c_str() ) );

	XmlElement* rootElement = weaponDefsXml.RootElement();
	GUARANTEE_OR_DIE( rootElement, Stringf( "Root Element is not found!" ) );

	XmlElement* weaponDefElement = rootElement->FirstChildElement();
	while ( weaponDefElement )
	{
		std::string elementName = weaponDefElement->Name();
		GUARANTEE_OR_DIE( elementName == "WeaponDefinition", Stringf( "Root child is not WeaponDefinition" ) );

		WeaponDefinition* weaponDef = new WeaponDefinition();
		weaponDef->LoadFromXmlElement( *weaponDefElement );
		s_definitions.push_back( weaponDef );

		weaponDefElement = weaponDefElement->NextSiblingElement();
	}
}


//-----------------------------------------------------------------------------------------------
void WeaponDefinition::ClearDefinitions()
{
	for ( int weaponDefIndex = 0; weaponDefIndex < static_cast< int >( s_definitions.size() ); ++ weaponDefIndex )
	{
		if ( s_definitions [ weaponDefIndex ] )
		{
			delete s_definitions [ weaponDefIndex ];
			s_definitions [ weaponDefIndex ] = nullptr;
		}
	}
}


//-----------------------------------------------------------------------------------------------
const WeaponDefinition* WeaponDefinition::GetByName( std::string const& name )
{
	for ( int weaponDefIndex = 0; weaponDefIndex < static_cast< int >( s_definitions.size() ); ++ weaponDefIndex )
	{
		WeaponDefinition* weaponDef = s_definitions [ weaponDefIndex ];
		if ( weaponDef->m_name == name )
		{
			return weaponDef;
		}
	}
	return nullptr;
}


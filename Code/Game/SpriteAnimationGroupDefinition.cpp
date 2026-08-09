#include "Game/SpriteAnimationGroupDefinition.hpp"
#include "Game/ActorDefinition.hpp"

#include "Engine/Renderer/SpriteAnimDefinition.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Core/Engine.hpp"


//-----------------------------------------------------------------------------------------------
bool SpriteAnimationGroupDefinition::LoadFromXmlElement( XmlElement const& element )
{
	m_name         = ParseXmlAttribute( element, "name",          m_name );
	m_scaleBySpeed = ParseXmlAttribute( element, "scaleBySpeed",  m_scaleBySpeed );
	m_playbackMode = ParseXmlAttribute( element, "playbackMode",  m_playbackMode );
	m_scale        = ParseXmlAttribute( element, "scale",         m_scale );


	float secondsPerFrame = ParseXmlAttribute( element, "secondsPerFrame", 1.0f );
	float fps = 1.0f / secondsPerFrame;

	SpriteAnimPlaybackType playbackMode = GetPlaybackTypeFromString();

	XmlElement const* directionElement = element.FirstChildElement( "Direction" );
	while ( directionElement != nullptr )
	{
		Vec3 direction = ParseXmlAttribute( *directionElement, "vector", Vec3( 1.0f, 0.f, 0.f ) ).GetNormalized();
		XmlElement const* animationElement = directionElement->FirstChildElement( "Animation" );
		GUARANTEE_OR_DIE( animationElement, Stringf( "Could not find animation element for \"%s\"", directionElement->Name() ) );
		if ( m_actorDef->m_isChess ) 
		{
			// SpriteSheet
			std::string spriteSheetPath = ParseXmlAttribute( *directionElement, "spriteSheet", "EMPTY PATH" );
			GUARANTEE_OR_DIE( spriteSheetPath != "EMPTY PATH", Stringf( "SpriteAnimationGroupDefinition::LoadFromXmlElement - spriteSheetPath is EMPTY!!" ) );
			Texture* texture = g_engine->m_render->CreateOrGetTextureFromFile( spriteSheetPath.c_str() );
			GUARANTEE_OR_DIE( texture, Stringf( "SpriteAnimationGroupDefinition::LoadFromXmlElement - texture is null!!" ) );
			IntVec2	cellCount = ParseXmlAttribute( *directionElement, "cellCount", IntVec2::ZERO );
			SpriteSheet* spriteSheet = new SpriteSheet( *texture, cellCount );

			SpriteAnimDefinition spriteAnimationDefinition( *spriteSheet, fps, playbackMode );
			spriteAnimationDefinition.LoadFromXmlElement( * animationElement );

			m_directions.push_back( direction );
			m_spriteAnimationDefinitions.push_back( spriteAnimationDefinition );

		}
		else 
		{
			SpriteSheet* const spriteSheet = m_actorDef->m_spriteSheet;
			GUARANTEE_OR_DIE( spriteSheet, Stringf( "SpriteAnimationGroupDefinition::LoadFromXmlElement - spriteSheet is null" ) );

			SpriteAnimDefinition spriteAnimationDefinition( *spriteSheet, fps, playbackMode );
			spriteAnimationDefinition.LoadFromXmlElement( * animationElement );

			m_directions.push_back( direction );
			m_spriteAnimationDefinitions.push_back( spriteAnimationDefinition );
		}
		directionElement = directionElement->NextSiblingElement();
	}

	return true;
}


//-----------------------------------------------------------------------------------------------
const SpriteAnimDefinition& SpriteAnimationGroupDefinition::GetAnimationForDirection( Vec3 const& direction ) const
{
	float maxDot = FLT_MIN;
	int   index  = 0;

	for ( int directionIndex = 0; directionIndex < static_cast< int >( m_directions.size() ); ++ directionIndex )
	{
		float dot = DotProduct3D( direction, m_directions [ directionIndex ] );
		if ( dot > maxDot )
		{
			maxDot = dot;
			index = directionIndex;
		}
	}

	return m_spriteAnimationDefinitions [ index ];
}


//-----------------------------------------------------------------------------------------------
float SpriteAnimationGroupDefinition::GetDuration() const
{
	SpriteAnimDefinition const& spriteAnimDefinition = GetAnimationForDirection( Vec3( 1.f, 0.f, 0.f ) );
	return spriteAnimDefinition.GetDuration();
}


//-----------------------------------------------------------------------------------------------
SpriteAnimPlaybackType SpriteAnimationGroupDefinition::GetPlaybackTypeFromString() const
{
	SpriteAnimPlaybackType playbackMode = SpriteAnimPlaybackType::LOOP;
	if ( m_playbackMode == "Loop" )
	{
		playbackMode = SpriteAnimPlaybackType::LOOP;
	}
	else if ( m_playbackMode == "Once" )
	{
		playbackMode = SpriteAnimPlaybackType::ONCE;
	}
	else
	{
		playbackMode = SpriteAnimPlaybackType::PINGPONG;
	}

	return playbackMode;
}

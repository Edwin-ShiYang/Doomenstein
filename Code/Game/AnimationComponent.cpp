#include "Game/AnimationComponent.hpp"
#include "Game/SpriteAnimationGroupDefinition.hpp"
#include "Game/ActorDefinition.hpp"
#include "Game/Actor.hpp"
#include "Game/App.hpp"
#include "Game/Game.hpp"

#include "Engine/Core/Clock.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/Engine.hpp"



//-----------------------------------------------------------------------------------------------
AnimationComponent::AnimationComponent( Actor* owner, Clock* parentClock )
	: m_owner( owner )
	, m_clock( new Clock( *parentClock ) )
{
}


//-----------------------------------------------------------------------------------------------
AnimationComponent::~AnimationComponent()
{
	delete m_clock;
	m_clock = nullptr;
}


//-----------------------------------------------------------------------------------------------
void AnimationComponent::Update()
{
	if ( m_deathSoundID != MISSING_SOUND_ID )
	{
		g_engine->m_audio->SetSoundPosition( m_deathSoundID, m_owner->m_position );
	}


	if ( m_owner->m_isDead )
	{
		if ( m_currentState != AnimState::Death )
		{
			SetState( AnimState::Death );
			m_deathSoundID = g_app->m_game->Play3DSoundOnce(
				m_owner->m_definition->GetSoundByName( "Death" ),
				m_owner->m_position
			);
		}
		return;
	}

	if ( m_currentState == AnimState::Walk )
	{
		float speed = m_owner->m_velocity.GetLength();
		float runSpeed = m_owner->m_definition->m_runSpeed;

		float timeScale = speed / runSpeed;
		timeScale = GetClamped( timeScale, 0.1f, 2.0f );

		m_clock->SetTimeScale( timeScale );
	}
	else
	{
		m_clock->SetTimeScale( 1.0f );
	}

	if ( m_clock->GetTotalSeconds() < m_animationDuration )
	{
		return;
	}

	if ( m_owner->m_velocity.GetLengthSquared() < 0.0001f )
	{
		SetState( AnimState::Idle );
	}
	else
	{
		SetState( AnimState::Walk );
	}
}


//-----------------------------------------------------------------------------------------------
void AnimationComponent::SetState( AnimState newState )
{
	if ( m_currentState == newState )
	{
		return;
	}

	m_previousState = m_currentState;
	m_currentState = newState;

	m_clock->Reset();

	SetAnimationDuration( newState );
}


//-----------------------------------------------------------------------------------------------
void AnimationComponent::SetAnimationDuration( AnimState state )
{
	switch ( state )
	{
		case AnimState::Attack:
		{
			SpriteAnimationGroupDefinition* spriteAnimationGroupDefinition = m_owner->m_definition->GetSpriteAnimationGroupDefinitionByName( "Attack" );
			m_animationDuration = spriteAnimationGroupDefinition->GetDuration();
			break;
		}

		case AnimState::Hurt:
		{
			SpriteAnimationGroupDefinition* spriteAnimationGroupDefinition = m_owner->m_definition->GetSpriteAnimationGroupDefinitionByName( "Hurt" );
			m_animationDuration = spriteAnimationGroupDefinition->GetDuration();
			break;
		}

		case AnimState::Death:
		{
			// SpriteAnimationGroupDefinition* spriteAnimationGroupDefinition = m_owner->m_definition->GetSpriteAnimationGroupDefinitionByName( "Death" );
			//m_animationDuration = spriteAnimationGroupDefinition->GetDuration();
			m_animationDuration = 0.08f;
			break;
		}

		default:
			m_animationDuration = -1.f;
			break;
	}
}


//-----------------------------------------------------------------------------------------------
SpriteDefinition const& AnimationComponent::GetCurrentSpriteDef( Vec3 const& direction ) const
{
	float totalTime = static_cast< float >( m_clock->GetTotalSeconds() );
	SpriteAnimationGroupDefinition* spriteAnimationGroupDefinition = m_owner->m_definition->GetSpriteAnimationGroupDefinitionByName( GetCurrentState() );

	SpriteAnimDefinition const& spriteAnimDefinition = spriteAnimationGroupDefinition->GetAnimationForDirection( direction );
	return spriteAnimDefinition.GetSpriteDefAtTime( totalTime );
}


//-----------------------------------------------------------------------------------------------
float AnimationComponent::GetCurrentSpriteDefScale( [[maybe_unused]] Vec3 const& direction ) const
{
	SpriteAnimationGroupDefinition* spriteAnimationGroupDefinition = m_owner->m_definition->GetSpriteAnimationGroupDefinitionByName( GetCurrentState() );
	return spriteAnimationGroupDefinition->m_scale;
}


//-----------------------------------------------------------------------------------------------
std::string AnimationComponent::GetCurrentState() const
{
	switch ( m_currentState )
	{
		case AnimState::Walk:     return "Walk";
		case AnimState::Attack:   return "Attack";
		case AnimState::Death:    return "Death";
		case AnimState::Hurt:     return "Hurt";
	}
	return "Idle";
}
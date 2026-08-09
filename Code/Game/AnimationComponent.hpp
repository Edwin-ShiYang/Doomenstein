#pragma once


//-----------------------------------------------------------------------------------------------
#include "Engine/Renderer/SpriteDefinition.hpp"
#include "Engine/Math/Vec3.hpp"
#include "Engine/Audio/AudioSystem.hpp"


//-----------------------------------------------------------------------------------------------
class Actor;
class Clock;
class SpriteAnimationGroupDefinition;


//-----------------------------------------------------------------------------------------------
enum class AnimState
{
	Idle,
	Walk,
	Attack,
	Death,
	Hurt,
};


//-----------------------------------------------------------------------------------------------
class AnimationComponent 
{
public:
	explicit AnimationComponent( Actor* owner, Clock* parentClock );
	~AnimationComponent();

	void Update();
	void SetState( AnimState newState );
	void SetAnimationDuration( AnimState state );

	SpriteDefinition const& GetCurrentSpriteDef( Vec3 const& direction ) const;
	float GetCurrentSpriteDefScale( Vec3 const& direction ) const;



	std::string GetCurrentState() const;

	Actor* m_owner = nullptr;
	Clock* m_clock = nullptr;

	AnimState m_currentState  = AnimState::Idle;
	AnimState m_previousState = AnimState::Idle;

	SoundPlaybackID m_deathSoundID = MISSING_SOUND_ID;

	float m_animationDuration = -1.0f;

};
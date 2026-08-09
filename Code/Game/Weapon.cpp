#include "Game/Weapon.hpp"
#include "Game/WeaponDefinition.hpp"
#include "Game/Actor.hpp"
#include "Game/App.hpp"
#include "Game/Game.hpp"
#include "Game/Map.hpp"
#include "Game/ActorDefinition.hpp"

#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/DebugRenderSystem.hpp"
#include "AIController.hpp"


//-----------------------------------------------------------------------------------------------
Weapon::Weapon( WeaponDefinition const* weaponDefinition )
	: m_weaponDef( weaponDefinition )
{
}


//----------------------------------------------------------------	-------------------------------
void Weapon::Fire( Actor* instigator )
{
	ActorDefinition  const* projectileActorDefinition = ActorDefinition::GetByName( m_weaponDef->m_projectileActor );
	if ( projectileActorDefinition )
	{
		for ( int i = 0; i < m_weaponDef->m_projectileCount; ++ i )
		{
			Vec3 forward = instigator->m_orientation.GetForwardDir_IFwd_JLeft_KUp();
			Vec3 velocity = GetRandomDirectionInCone( instigator->m_orientation, m_weaponDef->m_projectileCone );

			SpawnInfo spawnInfo;
			spawnInfo.m_name = projectileActorDefinition->m_name;
			spawnInfo.m_position = instigator->m_position + forward * 0.2f;
			spawnInfo.m_position.z += ( instigator->m_definition->m_eyeHeight - 0.03f ) - ( projectileActorDefinition->m_physicsHeight * 0.5f );
			spawnInfo.m_orientation = instigator->m_orientation;

			Actor* projectile = g_app->m_game->m_map->SpawnActor( spawnInfo );
			projectile->m_velocity = velocity * m_weaponDef->m_projectileSpeed;
			projectile->m_owner = instigator;
		}
	}
	else if ( m_weaponDef->m_name == "DemonMelee" )
	{
		float meleeArc        = m_weaponDef->m_meleeArc;
		float meleeRange      = m_weaponDef->m_meleeRange;
		float meleeImpulse    = m_weaponDef->m_meleeImpulse;
		Vec2  instigatorPosXY = Vec2( instigator->m_position.x, instigator->m_position.y );

		for ( int i = 0; i < m_weaponDef->m_meleeCount; ++ i ) 
		{
			for ( int actorIndex = 0; actorIndex < static_cast< int >( g_app->m_game->m_map->m_actors.size() ); ++ actorIndex )
			{
				Actor* actor = g_app->m_game->m_map->m_actors [ actorIndex ];
				if ( !actor )
				{
					continue;
				}

				Vec2   targetPosXY = Vec2( actor->m_position.x, actor->m_position.y );

				if ( IsPointInsideOrientedSector2D( targetPosXY, instigatorPosXY, instigator->m_orientation.m_yawDegrees, meleeArc, meleeRange ) )
				{
					if ( actor->m_definition->m_faction == instigator->m_definition->m_faction )
					{
						return;
					}

					FloatRange meleeDamage = m_weaponDef->m_meleeDamage;
					float damage = g_rng.RollRandomFloatInRange( meleeDamage.m_min, meleeDamage.m_max );
					if ( actor->TakeDamage( static_cast< int >( damage ), instigator ) )
					{
						Vec3 instigatorForward = instigator->m_orientation.GetForwardDir_IFwd_JLeft_KUp();
						Vec3 impulseForce = instigatorForward * meleeImpulse;

						actor->AddImpulse( impulseForce );
					};
				}
			}
		}
	}
	else if ( m_weaponDef->m_name == "Pistol" )
	{
		float      rayRange   = m_weaponDef->m_rayRange;
		FloatRange rayDamage  = m_weaponDef->m_rayDamage;
		float      rayImpulse = m_weaponDef->m_rayImpulse;

		for ( int i = 0; i < m_weaponDef->m_rayCount; ++ i ) 
		{
			float damage = g_rng.RollRandomFloatInRange( rayDamage.m_min, rayDamage.m_max );
			Vec3  start = instigator->m_position;
			Vec3  direction = GetRandomDirectionInCone( instigator->m_orientation, m_weaponDef->m_rayCone );

			start.z = start.z + instigator->m_definition->m_eyeHeight - 0.03f;

			RaycastResult result = g_app->m_game->m_map->RaycastAll( start, direction, rayRange, instigator );

			//DebugAddWorldCylinder( start, start + direction * rayRange, 0.01f, 1.f, Rgba8::CATPPUCCIN_BLUE, Rgba8::CATPPUCCIN_BLUE, DebugRenderMode::X_RAY );

			if ( !result.m_didImpact )
			{
				return;
			}

	/*	DebugAddWorldSphere( result.m_impactPosition, 0.06f, 1.0, Rgba8::WHITE, Rgba8::WHITE, DebugRenderMode::USE_DEPTH );
		DebugAddWorldArrow( result.m_impactPosition, result.m_impactPosition + result.m_impactNormal * 0.3f, 0.03f, 1.f, Rgba8::BLUE, Rgba8::BLUE, DebugRenderMode::USE_DEPTH );*/


			if ( result.m_actorHandle.IsValid() )
			{
				Actor* targetActor = g_app->m_game->m_map->GetActorByHandle( result.m_actorHandle );
				if ( targetActor && targetActor->TakeDamage( static_cast< int >( damage ), instigator ) )
				{
					AIController* aiController = dynamic_cast< AIController* >( targetActor->m_controller );
					if ( aiController )
					{
						aiController->DamagedBy( instigator->m_handle );
					}

					Vec3 instigatorForward = instigator->m_orientation.GetForwardDir_IFwd_JLeft_KUp();
					Vec3 impulseForce = instigatorForward * rayImpulse;

					targetActor->AddImpulse( impulseForce );

					SpawnInfo spawnInfo;
					spawnInfo.m_name = "BloodSplatter";
					spawnInfo.m_position = result.m_impactPosition;
					g_app->m_game->m_map->SpawnActor( spawnInfo );
				}
			}
			else 
			{
				SpawnInfo spawnInfo;
				spawnInfo.m_name = "BulletHit";
				spawnInfo.m_position = result.m_impactPosition;
				g_app->m_game->m_map->SpawnActor( spawnInfo );
			}
		}
	}
}


//-----------------------------------------------------------------------------------------------
Vec3 Weapon::GetRandomDirectionInCone( EulerAngles orientation, float cone )
{
	float yawOffset   = g_rng.RollRandomFloatInRange( -cone, cone );
	float ptichOffset = g_rng.RollRandomFloatInRange( -cone, cone );
	EulerAngles newOrientation = EulerAngles( orientation.m_yawDegrees + yawOffset, orientation.m_pitchDegrees + ptichOffset, orientation.m_rollDegrees );

	return newOrientation.GetForwardDir_IFwd_JLeft_KUp();
}


//-----------------------------------------------------------------------------------------------
WeaponDefinition const& Weapon::GetDef() const
{
	return *m_weaponDef;
}

void Weapon::AutoChessFire( Actor* instigator )
{
	ActorDefinition  const* projectileActorDefinition = ActorDefinition::GetByName( m_weaponDef->m_projectileActor );
	if ( projectileActorDefinition )
	{
		for ( int i = 0; i < m_weaponDef->m_projectileCount; ++ i )
		{
			Vec3 forward = instigator->m_orientation.GetForwardDir_IFwd_JLeft_KUp();
			Vec3 velocity = GetRandomDirectionInCone( instigator->m_orientation, m_weaponDef->m_projectileCone );

			SpawnInfo spawnInfo;
			spawnInfo.m_name = projectileActorDefinition->m_name;
			spawnInfo.m_position = instigator->m_position + forward * 0.2f;
			spawnInfo.m_position.z += ( instigator->m_definition->m_eyeHeight - 0.03f ) - ( projectileActorDefinition->m_physicsHeight * 0.5f );
			spawnInfo.m_orientation = instigator->m_orientation;

			Actor* projectile = g_app->m_game->m_map->SpawnActor( spawnInfo );
			projectile->m_velocity = velocity * m_weaponDef->m_projectileSpeed;
			projectile->m_owner = instigator;
		}
	}

		
	if ( m_weaponDef->m_name == "Melee" )
	{
		float meleeArc = m_weaponDef->m_meleeArc;
		float meleeRange = m_weaponDef->m_meleeRange;
		float meleeImpulse = m_weaponDef->m_meleeImpulse;
		Vec2  instigatorPosXY = Vec2( instigator->m_position.x, instigator->m_position.y );

		for ( int i = 0; i < m_weaponDef->m_meleeCount; ++ i )
		{
			for ( int actorIndex = 0; actorIndex < static_cast< int >( g_app->m_game->m_map->m_actors.size() ); ++ actorIndex )
			{
				Actor* actor = g_app->m_game->m_map->m_actors [ actorIndex ];
				if ( !actor )
				{
					continue;
				}

				Vec2   targetPosXY = Vec2( actor->m_position.x, actor->m_position.y );

				if ( IsPointInsideOrientedSector2D( targetPosXY, instigatorPosXY, instigator->m_orientation.m_yawDegrees, meleeArc, meleeRange ) )
				{
					FloatRange meleeDamage = m_weaponDef->m_meleeDamage;
					float damage = g_rng.RollRandomFloatInRange( meleeDamage.m_min, meleeDamage.m_max );
					if ( actor->TakeDamage( static_cast< int >( damage ), instigator ) )
					{
						Vec3 instigatorForward = instigator->m_orientation.GetForwardDir_IFwd_JLeft_KUp();
						Vec3 impulseForce = instigatorForward * meleeImpulse;

						actor->AddImpulse( impulseForce );
					};
				}
			}
		}
	}
}


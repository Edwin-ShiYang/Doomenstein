#pragma once


//-----------------------------------------------------------------------------------------------
#include "Game/WeaponDefinition.hpp"


//-----------------------------------------------------------------------------------------------
class Actor;


//-----------------------------------------------------------------------------------------------
class Weapon 
{
public:
	Weapon( WeaponDefinition const* weaponDefinition );
	~Weapon() = default;
	
	void Fire( Actor* instigator );
	Vec3 GetRandomDirectionInCone( EulerAngles orientation, float cone );

	WeaponDefinition const& GetDef() const;
	WeaponDefinition const* m_weaponDef = nullptr;


	void AutoChessFire( Actor* instigator );
};
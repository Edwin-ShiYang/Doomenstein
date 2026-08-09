#pragma once


//-----------------------------------------------------------------------------------------------
#include "Game/Weapon.hpp"
#include "Engine/Core/XmlUtils.hpp"
#include "Engine/Math/MathUtils.hpp"
#include <map>


//-----------------------------------------------------------------------------------------------
class Shader;
class SpriteSheet;
class SpriteAnimationGroupDefinition;

//-----------------------------------------------------------------------------------------------
class ActorDefinition 
{
public:
	ActorDefinition()  = default;
	~ActorDefinition();

	bool LoadFromXmlElement( XmlElement const& element );
	void LoadDataFromChildElement( XmlElement const& parentElement, std::string const& elementName );

	SpriteAnimationGroupDefinition* GetSpriteAnimationGroupDefinitionByName( std::string const& name ) const;
	BillboardType GetBillboardTypeFromString( std::string type );
	std::string GetSoundByName( std::string name ) const;
	
	
	static const ActorDefinition* GetByName( std::string const& name );
	static void  InitializeDefinitions( std::string const& filePath );
	static void  ClearDefinitions();

	static std::vector< ActorDefinition* > s_definitions;

	std::vector< std::string >                                m_weaponNames;
	std::string									              m_name               = "UNKNOWN NAME";
	std::string									              m_faction            = "NEUTRAL";
												              
	int											              m_health             = 1;
	float										              m_corpseLifetime     = 0.f;
	float										              m_physicsRadius      = 0.f;
	float										              m_physicsHeight      = 0.f;
	float										              m_walkSpeed          = 0.f;
	float										              m_runSpeed           = 0.f;
	float										              m_turnSpeed          = 0.f;
	float										              m_drag               = 0.f;
	float										              m_eyeHeight          = 0.f;
	float										              m_cameraFOV          = 60.f;
	bool										              m_aiEnabled          = false;
	bool										              m_flying             = false;
	float										              m_sightRadius        = 0.f;
	float										              m_sightAngle         = 0.f;
	FloatRange                                                m_damageOnCollide    = FloatRange( 0.f, 0.f );
	float                                                     m_impulseOnCollide   = 0.f;
	bool										              m_canBePossessed     = false;
	bool										              m_collidesWithWorld  = false;
	bool										              m_collidesWithActors = false;
	bool										              m_visible            = false;
	bool										              m_simulated          = false;
	bool                                                      m_dieOnCollide       = false;
	std::map< std::string, std::string >                      m_sounds;

#pragma region Visuals
	bool										              m_dieOnSpawn         = false;
	Vec2										              m_size               = Vec2( 1.f, 1.f );
	Vec2										              m_pivot              = Vec2( 0.5f, 0.5f );
	BillboardType									          m_billboardType      = BillboardType::None;
	bool										              m_renderLit          = false;
	bool										              m_renderRounded      = false;
	Shader*										              m_shader             = nullptr;
	SpriteSheet*								              m_spriteSheet        = nullptr;
	IntVec2										              m_cellCount          = IntVec2( 1, 1 );
	std::map< std::string, SpriteAnimationGroupDefinition*  > m_animationGroups;
#pragma endregion


#pragma region Gold
	float                                                     m_attackRange = 0.f;
	bool                                                      m_isChess     = false;
	float                                                     m_refireTime  = 0.f;
#pragma endregion
};
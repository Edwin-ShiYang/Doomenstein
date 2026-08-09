#pragma once


//-----------------------------------------------------------------------------------------------
#include "Game/Controller.hpp"

#include "Engine/Math/Vec3.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Core/Engine.hpp"
#include "SpawnInfo.hpp"


//-----------------------------------------------------------------------------------------------
class   Camera;
class   Game;
class   Clock;
class   CardDefinition;
struct  Mat44; 


//-----------------------------------------------------------------------------------------------
enum class CameraMode
{
	Actor,
	FreeFly
};


//-----------------------------------------------------------------------------------------------
enum class PlayerState
{
	Idle,
	Fire
};


//-----------------------------------------------------------------------------------------------
enum class InputDeviceType
{
	Keyboard,
	Gamepad,
	None
};


//-----------------------------------------------------------------------------------------------
class PlayerController : public Controller
{
public:
	PlayerController();
	PlayerController( Map* map, ActorHandle const& actorHandle );
	~PlayerController();
	
	void     Update();
	void     UpdateFreeFlyCameraFromInput();
	void     UpdateFreeFlyCameraFromKeyboard( Vec3& direction, float rotateSpeed, float deltaSeconds );
	void     UpdateFreeFlyCameraFromController( Vec3& direction, float rotateSpeed, float deltaSeconds );
	void     UpdateFreeFlyCamera();
		     
	void     UpdatePossessedActorFromInput( float deltaSeconds );
		     
	void     UpdatePossessedActorFromKeyboard( Actor* possessedActor, float deltaSeconds );
	void     UpdatePossessedActorController( Actor* possessedActor, float deltaSeconds );
	void     UpdatePossessedActorCamera();
		     
	void     UpdateLobby();
		     
		     
	void     Render()    const;
	void     RenderHUD() const;
		     
	void     RenderStatusBar()const;
	void     RenderWeapon() const;

	Mat44    GetModelToWorldTransform() const;
	Viewport GetViewport() const;
	AABB2    GetCameraBounds() const;

	void     ToggleCameraMode();

	void     KilledBy( ActorHandle actorHandle );

public:
	Camera*         m_worldCamera          = nullptr;
	Camera*         m_screenCamera         = nullptr;
	Vec3            m_position             = Vec3::ZERO;
	Vec3            m_velocity             = Vec3::ZERO;
	EulerAngles     m_orientation          = EulerAngles::ZERO;
	Rgba8           m_color                = Rgba8::WHITE;
	CameraMode      m_cameraMode           = CameraMode::Actor;
	PlayerState     m_playerState          = PlayerState::Idle;
	Clock*          m_weaponAnimationClock = nullptr;
	float           m_weaponAnimationTime  = 0.f;
	int             m_playerIndex          = -1;
	Viewport        m_viewport;
	InputDeviceType m_inputDeviceType      = InputDeviceType::None;
	int             m_deathCount           = 0;
	int             m_killCount            = 0;
	bool            m_isLeaving            = false;
	int             m_controllerIndex      = 0;


#pragma region Gold
	void                         RenderAutoChessHUD();
	void                         RenderTraits();
	void                         RenderClasses();

	void                         OnReadyClick( Vec2 mousePos );
	void                         OnReRollClick( Vec2 mousePos ); 
	bool                         HasLivingAutoChessUnits();
	void                         UpdateTraitCount();
	void                         UpdateClassCount();
	void                         HandleUpgrade();
	
							     
	AABB2                        m_readyButtonBound   = AABB2( 1325.f, 220.f, 1520.f, 280.f );
	AABB2                        m_levelUpButtonBound = AABB2( 360.f, 103.f, 460.f, 123.f );
	AABB2                        m_rerollButtonBound  = AABB2( 60.f, 30.f, 260.f, 80.f );
	bool                         m_isReady            = false;
	std::string                  m_team;
	int                          m_level              = 3;
	int                          m_money              = 5;
	int                          m_health             = 100;


	std::vector< SpawnInfo >                       m_spawnInfos;
	std::map< std::string, int >                   m_traits;
	std::map< std::string, int >                   m_classes;
#pragma endregion
};
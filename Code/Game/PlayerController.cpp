#include "Game/PlayerController.hpp"
#include "Game/Game.hpp"
#include "Game/Map.hpp"
#include "Game/ActorDefinition.hpp"
#include "Game/TextBlock.hpp"
#include "Game/App.hpp"

#include "Engine/Renderer/Camera.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Clock.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Renderer/DebugRenderSystem.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "GameCommon.hpp"

//-----------------------------------------------------------------------------------------------
PlayerController::PlayerController( Map* map, ActorHandle const& actorHandle )
    : Controller( map, actorHandle )
    , m_worldCamera( new Camera() )
    , m_screenCamera( new Camera() )
{
    m_weaponAnimationClock = new Clock( *map->m_game->m_clock );
    m_worldCamera->SetCameraToRenderTransform( Mat44::MakeCameraToRenderTransform() );
}

//-----------------------------------------------------------------------------------------------
PlayerController::PlayerController()
    : m_worldCamera( new Camera() )
    , m_screenCamera( new Camera() )
{
    m_weaponAnimationClock = new Clock( *g_app->m_game->m_clock );
    m_worldCamera->SetCameraToRenderTransform( Mat44::MakeCameraToRenderTransform() );
}

//-----------------------------------------------------------------------------------------------
PlayerController::~PlayerController()
{
    delete m_worldCamera;
    m_worldCamera = nullptr;

    delete m_screenCamera;
    m_screenCamera = nullptr;

    delete m_weaponAnimationClock;
    m_weaponAnimationClock = nullptr;
}

//-----------------------------------------------------------------------------------------------
void PlayerController::Update()
{
    Actor* possessedActor = GetActor();
    if ( !possessedActor )
    {
        return;
    }

    float deltaSeconds = static_cast< float >( m_map->m_game->m_clock->GetDeltaSeconds() );
    if ( possessedActor && m_cameraMode == CameraMode::Actor )
    {
        UpdatePossessedActorFromInput( deltaSeconds );
        UpdatePossessedActorCamera();
    }
    else if ( m_cameraMode == CameraMode::FreeFly )
    {
        if ( m_map->m_game->GetJoinedPlayerCount() < 2 )
        {
            g_engine->m_input->SetCursorMode( CursorMode::FPS );
            UpdateFreeFlyCameraFromInput();
        }
    }

    if ( m_playerState == PlayerState::Fire )
    {
        if ( m_weaponAnimationClock->GetTotalSeconds() >= m_weaponAnimationTime )
        {
            m_playerState = PlayerState::Idle;
        }
    }

    AABB2 bounds = GetCameraBounds();
    m_screenCamera->SetOrthographicView( bounds.m_mins, bounds.m_maxs );
}

//-----------------------------------------------------------------------------------------------
void PlayerController::UpdatePossessedActorFromInput( float deltaSeconds )
{
    Actor* possessedActor = GetActor();
    if ( !possessedActor || possessedActor->m_isDead || m_map->m_game->m_clock->IsPaused() )
    {
        return;
    }

    if ( m_inputDeviceType == InputDeviceType::Keyboard )
    {
        UpdatePossessedActorFromKeyboard( possessedActor, deltaSeconds );
    }
    else
    {
        UpdatePossessedActorController( possessedActor, deltaSeconds );
    }
}

//-----------------------------------------------------------------------------------------------
void PlayerController::UpdatePossessedActorFromKeyboard( Actor* possessedActor, [[maybe_unused]] float deltaSeconds )
{
    float walkSpeed   = possessedActor->m_definition->m_walkSpeed;
    float runSpeed    = possessedActor->m_definition->m_runSpeed;
    int   numOfWeapon = static_cast< int >( possessedActor->m_weapons.size() );
    float speed       = walkSpeed;

    Vec3  direction        = Vec3::ZERO;
    Vec2  cursorDelta      = g_engine->m_input->GetCursorClientDelta();
    float mouseSensitivity = 0.075f;

    Mat44 orientationMatrix = possessedActor->m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
    Vec3  forwardVector     = orientationMatrix.GetIBasis3D();
    Vec3  leftVector        = orientationMatrix.GetJBasis3D();

    if ( g_engine->m_input->IsKeyDown( 'S' ) )
    {
        direction -= forwardVector;
    }

    if ( g_engine->m_input->IsKeyDown( 'W' ) )
    {
        direction += forwardVector;
    }

    if ( g_engine->m_input->IsKeyDown( 'A' ) )
    {
        direction += leftVector;
    }

    if ( g_engine->m_input->IsKeyDown( 'D' ) )
    {
        direction -= leftVector;
    }

    if ( g_engine->m_input->IsKeyDown( KEYCODE_SHIFT ) )
    {
        speed = runSpeed;
    }

    if ( g_engine->m_input->WasKeyJustPressed( '1' ) )
    {
        possessedActor->EquipWeapon( 0 );
    }

    if ( g_engine->m_input->WasKeyJustPressed( '2' ) )
    {
        possessedActor->EquipWeapon( 1 );
    }

    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_LEFTARROW ) )
    {
        possessedActor->m_equipedWeaponIndex = ( possessedActor->m_equipedWeaponIndex + numOfWeapon - 1 ) % numOfWeapon;
    }

    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_RIGHTARROW ) )
    {
        possessedActor->m_equipedWeaponIndex = ( possessedActor->m_equipedWeaponIndex + 1 ) % numOfWeapon;
    }

    if ( g_engine->m_input->IsKeyDown( KEYCODE_LEFT_MOUSE ) )
    {
        if ( possessedActor->m_refireTime <= 0.f )
        {
            Weapon const& weapon = possessedActor->m_weapons[ possessedActor->m_equipedWeaponIndex ];
            possessedActor->Attack();
            m_playerState = PlayerState::Fire;
            if ( weapon.m_weaponDef->m_name == "DemonMelee" )
            {
                return;
            }
            SpriteAnimDefinition const& anim = weapon.GetDef().GetSpriteAnimationDefinitionByName( "Attack" );
            m_weaponAnimationTime            = anim.GetDuration();
            m_weaponAnimationClock->Reset();
        }
    }

    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_ESC ) )
    {
        m_map->m_game->m_nextState = GameState::ATTRACT;
        m_map->m_game->PlayClickSound();
    }

    EulerAngles orientation = possessedActor->m_orientation;

    float       newYaw   = orientation.m_yawDegrees - cursorDelta.x * mouseSensitivity;
    float       newPitch = GetClamped( orientation.m_pitchDegrees + cursorDelta.y * mouseSensitivity, -85.f, 85.f );

    possessedActor->m_orientation = EulerAngles( newYaw, newPitch, orientation.m_rollDegrees );

    if ( direction.GetLengthSquared() <= 0.0f )
    {
        return;
    }

    direction = direction.GetNormalized();
    possessedActor->MoveInDirection( direction, speed );
}

//-----------------------------------------------------------------------------------------------
void PlayerController::UpdatePossessedActorController( Actor* possessedActor, float deltaSeconds )
{
    XboxController const& controller  = g_engine->m_input->GetController( m_controllerIndex );
    float                 walkSpeed   = possessedActor->m_definition->m_walkSpeed;
    float                 runSpeed    = possessedActor->m_definition->m_runSpeed;
    float                 speed       = walkSpeed;
    Vec3                  direction   = Vec3::ZERO;
    int                   numOfWeapon = static_cast< int >( possessedActor->m_weapons.size() );

    Mat44                 orientationMatrix = possessedActor->m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
    Vec3                  forwardVector     = orientationMatrix.GetIBasis3D();
    Vec3                  leftVector        = orientationMatrix.GetJBasis3D();

    Vec2                  leftStickPos  = controller.GetLeftStick().GetPosition();
    Vec2                  rightStickPos = controller.GetRightStick().GetPosition();

    direction += forwardVector * leftStickPos.y;
    direction -= leftVector * leftStickPos.x;

    if ( controller.IsButtonDown( XboxButtonID::A ) )
    {
        speed = runSpeed;
    }

    if ( controller.WasButtonJustPressed( XboxButtonID::X ) )
    {
        possessedActor->EquipWeapon( 0 );
    }

    if ( controller.WasButtonJustPressed( XboxButtonID::Y ) )
    {
        possessedActor->EquipWeapon( 1 );
    }

    if ( controller.WasButtonJustPressed( XboxButtonID::UP ) )
    {
        possessedActor->m_equipedWeaponIndex = ( possessedActor->m_equipedWeaponIndex + numOfWeapon - 1 ) % numOfWeapon;
    }

    if ( controller.WasButtonJustPressed( XboxButtonID::DOWN ) )
    {
        possessedActor->m_equipedWeaponIndex = ( possessedActor->m_equipedWeaponIndex + 1 ) % numOfWeapon;
    }

    if ( controller.IsButtonDown( XboxButtonID::RIGHT_TRIGGER ) )
    {
        if ( possessedActor->m_refireTime <= 0.f )
        {
            Weapon const& weapon = possessedActor->m_weapons[ possessedActor->m_equipedWeaponIndex ];
            possessedActor->Attack();
            m_playerState = PlayerState::Fire;

            SpriteAnimDefinition const& anim = weapon.GetDef().GetSpriteAnimationDefinitionByName( "Attack" );
            m_weaponAnimationTime            = anim.GetDuration();
            m_weaponAnimationClock->Reset();
        }
    }

    if ( controller.WasButtonJustPressed( XboxButtonID::BACK ) )
    {
        m_map->m_game->m_nextState = GameState::ATTRACT;
    }

    float       turnRate    = possessedActor->m_definition->m_turnSpeed;
    EulerAngles orientation = possessedActor->m_orientation;

    float       newYaw   = orientation.m_yawDegrees - rightStickPos.x * turnRate * deltaSeconds;
    float       newPitch = GetClamped( orientation.m_pitchDegrees - rightStickPos.y * turnRate * deltaSeconds, -85.f, 85.f );

    possessedActor->m_orientation = EulerAngles( newYaw, newPitch, orientation.m_rollDegrees );

    if ( direction.GetLengthSquared() <= 0.0f )
    {
        return;
    }

    direction = direction.GetNormalized();
    possessedActor->MoveInDirection( direction, speed );
}

//-----------------------------------------------------------------------------------------------
void PlayerController::UpdateFreeFlyCameraFromInput()
{
    float                 speed        = 1.0f;
    float                 rotateSpeed  = 180.f;
    Vec3                  direction    = Vec3::ZERO;
    float                 deltaSeconds = static_cast< float >( Clock::GetSystemClock().GetDeltaSeconds() );
    XboxController const& controller   = g_engine->m_input->GetController( 0 );

    UpdateFreeFlyCameraFromKeyboard( direction, rotateSpeed, deltaSeconds );
    UpdateFreeFlyCameraFromController( direction, rotateSpeed, deltaSeconds );

    if ( g_engine->m_input->IsKeyDown( KEYCODE_SHIFT ) || controller.IsButtonDown( XboxButtonID::A ) )
    {
        speed *= 15.f;
    }

    if ( g_engine->m_input->IsKeyDown( 'Z' ) || controller.IsButtonDown( XboxButtonID::LEFT_SHOULDER ) )
    {
        direction -= Vec3::WORLD_UP;
    }

    if ( g_engine->m_input->IsKeyDown( 'C' ) || controller.IsButtonDown( XboxButtonID::RIGHT_SHOULDER ) )
    {
        direction += Vec3::WORLD_UP;
    }

    if ( g_engine->m_input->IsKeyDown( 'H' ) || controller.WasButtonJustPressed( XboxButtonID::START ) )
    {
        m_position    = Vec3::ZERO;
        m_orientation = EulerAngles();
    }

    if ( g_engine->m_input->IsKeyDown( KEYCODE_ESC ) )
    {
        m_map->m_game->m_nextState = GameState::ATTRACT;
    }

    if ( direction.GetLengthSquared() > 1.0f )
    {
        direction = direction.GetNormalized();
    }

    m_velocity = direction * speed;
    m_position += m_velocity * deltaSeconds;

    UpdateFreeFlyCamera();
}

//-----------------------------------------------------------------------------------------------
void PlayerController::UpdateFreeFlyCameraFromKeyboard( Vec3& direction, float rotateSpeed, float deltaSeconds )
{
    Vec2  cursorDelta      = g_engine->m_input->GetCursorClientDelta();
    float mouseSensitivity = 0.075f;

    Mat44 orientationMatrix = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
    Vec3  forwardVector     = orientationMatrix.GetIBasis3D();
    Vec3  leftVector        = orientationMatrix.GetJBasis3D();

    if ( g_engine->m_input->IsKeyDown( 'S' ) )
    {
        direction -= forwardVector;
    }

    if ( g_engine->m_input->IsKeyDown( 'W' ) )
    {
        direction += forwardVector;
    }

    if ( g_engine->m_input->IsKeyDown( 'A' ) )
    {
        direction += leftVector;
    }

    if ( g_engine->m_input->IsKeyDown( 'D' ) )
    {
        direction -= leftVector;
    }

    if ( g_engine->m_input->IsKeyDown( 'Q' ) )
    {
        m_orientation.m_rollDegrees -= deltaSeconds * rotateSpeed;
    }

    if ( g_engine->m_input->IsKeyDown( 'E' ) )
    {
        m_orientation.m_rollDegrees += deltaSeconds * rotateSpeed;
    }

    float newYaw   = m_orientation.m_yawDegrees - cursorDelta.x * mouseSensitivity;
    float newPitch = GetClamped( m_orientation.m_pitchDegrees + cursorDelta.y * mouseSensitivity, -85.f, 85.f );
    float newRoll  = GetClamped( m_orientation.m_rollDegrees, -45.f, 45.f );

    m_orientation = EulerAngles( newYaw, newPitch, newRoll );
}

//-----------------------------------------------------------------------------------------------
void PlayerController::UpdateFreeFlyCameraFromController( Vec3& direction, float rotateSpeed, float deltaSeconds )
{
    XboxController const& controller = g_engine->m_input->GetController( 0 );

    Mat44                 orientationMatrix = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
    Vec3                  forwardVector     = orientationMatrix.GetIBasis3D();
    Vec3                  leftVector        = orientationMatrix.GetJBasis3D();

    Vec2                  leftStickPos  = controller.GetLeftStick().GetPosition();
    Vec2                  rightStickPos = controller.GetRightStick().GetPosition();
    float                 leftTrigger   = controller.GetLeftTrigger();
    float                 rightTrigger  = controller.GetRightTrigger();

    direction += forwardVector * leftStickPos.y;
    direction -= leftVector * leftStickPos.x;

    m_orientation.m_rollDegrees += deltaSeconds * rotateSpeed * rightTrigger;
    m_orientation.m_rollDegrees -= deltaSeconds * rotateSpeed * leftTrigger;

    float newYaw   = m_orientation.m_yawDegrees - rightStickPos.x * rotateSpeed * deltaSeconds;
    float newPitch = GetClamped( m_orientation.m_pitchDegrees - rightStickPos.y * rotateSpeed * deltaSeconds, -85.f, 85.f );
    float newRoll  = GetClamped( m_orientation.m_rollDegrees, -45.f, 45.f );

    m_orientation = EulerAngles( newYaw, newPitch, newRoll );
}

//-----------------------------------------------------------------------------------------------
void PlayerController::UpdateFreeFlyCamera()
{
    m_worldCamera->SetPosition( m_position );
    m_worldCamera->SetOrientation( m_orientation );
}

//-----------------------------------------------------------------------------------------------
void PlayerController::UpdatePossessedActorCamera()
{
    Actor*      possessedActor = GetActor();
    float       eyeHeight      = possessedActor->m_definition->m_eyeHeight;

    Vec3        position    = possessedActor->m_position + Vec3( 0.f, 0.f, eyeHeight );
    EulerAngles orientation = possessedActor->m_orientation;

    if ( possessedActor->m_isDead )
    {
        float corpseLifetime   = possessedActor->m_definition->m_corpseLifetime;
        float droppingDuration = corpseLifetime * 0.5f;
        float currentEyeHeight = 0.0f;

        if ( possessedActor->m_lifeSpan > droppingDuration )
        {
            currentEyeHeight = RangeMap( possessedActor->m_lifeSpan, corpseLifetime, droppingDuration, eyeHeight, 0.f );
        }

        Vec3 camPos = Vec3( possessedActor->m_position.x, possessedActor->m_position.y, possessedActor->m_position.z + currentEyeHeight );
        m_worldCamera->SetPosition( camPos );
    }
    else
    {
        m_worldCamera->SetPosition( position );
        m_worldCamera->SetOrientation( orientation );
    }
}

//-----------------------------------------------------------------------------------------------
void PlayerController::UpdateLobby()
{
    Game* game = g_app->m_game;
    switch ( m_inputDeviceType )
    {
        case InputDeviceType::Keyboard:
            {
                if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_SPACE ) )
                {
                    game->m_nextState = GameState::PLAYING;
                    game->PlayClickSound();
                }

                if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_ESC ) )
                {
                    if ( game->GetJoinedPlayerCount() == 1 )
                    {
                        game->m_nextState = GameState::ATTRACT;
                    }
                    else
                    {
                        m_isLeaving = true;
                    }
                    game->PlayClickSound();
                }
                break;
            }
        case InputDeviceType::Gamepad:
            {
                XboxController const& controller = g_engine->m_input->GetController( m_controllerIndex );
                if ( controller.WasButtonJustPressed( XboxButtonID::START ) )
                {
                    game->m_nextState = GameState::PLAYING;
                    game->PlayClickSound();
                }

                if ( controller.WasButtonJustPressed( XboxButtonID::BACK ) )
                {
                    if ( game->GetJoinedPlayerCount() == 1 )
                    {
                        game->m_nextState = GameState::ATTRACT;
                    }
                    else
                    {
                        m_isLeaving = true;
                    }
                    game->PlayClickSound();
                }
                break;
            }
    }
    AABB2 bounds = GetCameraBounds();
    m_screenCamera->SetOrthographicView( bounds.m_mins, bounds.m_maxs );
}

//-----------------------------------------------------------------------------------------------
void PlayerController::Render() const
{
    Mat44 modelToWorldTransform = GetModelToWorldTransform();
    g_engine->m_render->SetModelConstants( modelToWorldTransform, m_color );
}

//-----------------------------------------------------------------------------------------------
void PlayerController::RenderHUD() const
{
    g_engine->m_render->BeginCamera( *m_screenCamera, GetViewport() );

    if ( g_app->m_game->m_currentState == GameState::LOBBY )
    {
        AABB2       cameraBounds     = GetCameraBounds();
        std::string playerNumber     = Stringf( "Player %d\n", m_playerIndex + 1 );
        TextBlock   playerNumberText = TextBlock( playerNumber, GetCameraBounds(), 30.f, Vec2( 0.5f, 0.6f ), Rgba8::CATPPUCCIN_SKY );
        playerNumberText.Render();

        std::string inputType     = m_inputDeviceType == InputDeviceType::Keyboard ? "Keyboard and Mouse" : "Controller";
        TextBlock   inputTypeText = TextBlock( inputType, GetCameraBounds(), 20.f, Vec2( 0.5f, 0.55f ), Rgba8::CATPPUCCIN_SKY );
        inputTypeText.Render();

        std::string prompt1Text = m_inputDeviceType == InputDeviceType::Keyboard ? "Press SPACE to start game" : "Press START to start game";
        float       alignmentY  = g_app->m_game->GetJoinedPlayerCount() == 1 ? 0.41f : 0.39f;

        TextBlock   prompt1 = TextBlock( prompt1Text, GetCameraBounds(), 15.f, Vec2( 0.5f, 0.45f ), Rgba8::CATPPUCCIN_SKY );
        prompt1.Render();

        std::string prompt2Text = m_inputDeviceType == InputDeviceType::Keyboard ? "Press ESCAPE to to leave game" : "Press BACK to to leave game";
        TextBlock   prompt2     = TextBlock( prompt2Text, GetCameraBounds(), 15.f, Vec2( 0.5f, alignmentY ), Rgba8::CATPPUCCIN_SKY );
        prompt2.Render();

        if ( g_app->m_game->GetJoinedPlayerCount() < 2 )
        {
            std::string prompt3Text = m_inputDeviceType == InputDeviceType::Keyboard ? "Press Start to join player" : "Press SPACE to join player";
            TextBlock   prompt3     = TextBlock( prompt3Text, GetCameraBounds(), 15.f, Vec2( 0.5f, 0.37f ), Rgba8::CATPPUCCIN_SKY );
            prompt3.Render();
        }
    }
    else if ( m_cameraMode == CameraMode::Actor )
    {
        RenderStatusBar();
        RenderWeapon();

        Actor* possessedActor = GetActor();
        if ( possessedActor && possessedActor->m_isDead )
        {
            std::vector< Vertex > verts;

            AABB2                 bounds = GetCameraBounds();
            AddVertsForAABB2D( verts, bounds, Rgba8::TRANSPARENT_BLACK );

            g_engine->m_render->BindTexture( nullptr );
            g_engine->m_render->DrawVertexArray( verts );
        }
    }

    g_engine->m_render->EndCamera( *m_screenCamera );
}

//---------------------------------------------------------- -------------------------------------
void PlayerController::RenderStatusBar() const
{
    Actor* possessedActor = GetActor();
    if ( !possessedActor )
    {
        return;
    }

    Weapon                  equipedWeapon    = possessedActor->m_weapons[ possessedActor->m_equipedWeaponIndex ];
    WeaponDefinition const& weaponDefinition = equipedWeapon.GetDef();

    if ( !weaponDefinition.m_baseTexture )
    {
        return;
    }

    float                 scale = static_cast< float >( g_app->m_game->GetJoinedPlayerCount() );

    std::vector< Vertex > verts;
    AABB2                 bounds = AABB2( 0.f, 0.f, 1600.f, 120.f / scale );

    AddVertsForAABB2D( verts, bounds, Rgba8::WHITE );

    g_engine->m_render->BindTexture( weaponDefinition.m_baseTexture );
    g_engine->m_render->DrawVertexArray( verts );
    g_engine->m_render->BindTexture( nullptr );

    std::vector< Vertex > reticleVerts;
    AABB2                 cameraBounds = GetCameraBounds();

    float                 halfWidth  = cameraBounds.GetDimensions().x * 0.5f;
    float                 halfHeight = cameraBounds.GetDimensions().y * 0.5f;

    float                 offsetX = static_cast< float >( weaponDefinition.m_reticleSize.x ) * 0.5f;
    float                 offsetY = static_cast< float >( weaponDefinition.m_reticleSize.y ) * 0.5f;

    AABB2                 reticleBounds = AABB2( halfWidth - offsetX, halfHeight - offsetY, halfWidth + offsetX, halfHeight + offsetY );
    AddVertsForAABB2D( reticleVerts, reticleBounds, Rgba8::WHITE );

    g_engine->m_render->BindTexture( weaponDefinition.m_reticleTexture );
    g_engine->m_render->DrawVertexArray( reticleVerts );
    g_engine->m_render->BindTexture( nullptr );

    std::string health          = Stringf( "%d", GetClamped( possessedActor->m_health, 0, possessedActor->m_definition->m_health ) );
    TextBlock   healthTextBlock = TextBlock( health, AABB2( 440.f, 50.f / scale, 540.f, 100.f / scale ), 50.f / scale, Vec2( 0.5f, 0.5f ), Rgba8::CATPPUCCIN_GREEN );
    healthTextBlock.Render();

    std::string kill          = Stringf( "%d", m_killCount );
    TextBlock   killTextBlock = TextBlock( kill, AABB2( 55.f, 50.f / scale, 155.f, 100.f / scale ), 50.f / scale, Vec2( 0.5f, 0.5f ), Rgba8::CATPPUCCIN_SKY );
    killTextBlock.Render();

    std::string death          = Stringf( "%d", m_deathCount );
    TextBlock   deathTextBlock = TextBlock( death, AABB2( 1450.f, 50.f / scale, 1550.f, 100.f / scale ), 50.f / scale, Vec2( 0.5f, 0.5f ), Rgba8::CATPPUCCIN_RED );
    deathTextBlock.Render();
}

//-----------------------------------------------------------------------------------------------
void PlayerController::RenderWeapon() const
{
    Actor* possessedActor = GetActor();
    if ( !possessedActor )
    {
        return;
    }

    Weapon                  equipedWeapon    = possessedActor->m_weapons[ possessedActor->m_equipedWeaponIndex ];
    WeaponDefinition const& weaponDefinition = equipedWeapon.GetDef();

    if ( weaponDefinition.m_name == "DemonMelee" )
    {
        return;
    }

    float                 scale = static_cast< float >( m_map->m_game->GetJoinedPlayerCount() );

    std::vector< Vertex > verts;

    AABB2                 cameraBounds = GetCameraBounds();
    AABB2                 bounds       = AABB2( 800.f - 128.f / scale, 120.f / scale, 800.f + 128.f / scale, 367.f / scale );

    if ( m_playerState == PlayerState::Idle )
    {
        SpriteAnimDefinition const& spriteAnimDefinition = weaponDefinition.GetSpriteAnimationDefinitionByName( "Idle" );
        SpriteDefinition const&     spriteDefinition     = spriteAnimDefinition.GetSpriteDefAtTime( 0.f );
        AABB2                       UVs                  = spriteDefinition.GetUVs();
        Texture const&              texture              = spriteDefinition.GetTexture();

        AddVertsForQuad2D( verts, bounds, Rgba8::WHITE, UVs );
        g_engine->m_render->BindTexture( &texture );
    }
    else if ( m_playerState == PlayerState::Fire )
    {
        SpriteAnimDefinition const& spriteAnimDefinition = weaponDefinition.GetSpriteAnimationDefinitionByName( "Attack" );
        SpriteDefinition const&     spriteDefinition     = spriteAnimDefinition.GetSpriteDefAtTime( static_cast< float >( m_weaponAnimationClock->GetTotalSeconds() ) );
        AABB2                       UVs                  = spriteDefinition.GetUVs();
        Texture const&              texture              = spriteDefinition.GetTexture();

        AddVertsForQuad2D( verts, bounds, Rgba8::WHITE, UVs );
        g_engine->m_render->BindTexture( &texture );
    }

    g_engine->m_render->DrawVertexArray( verts );
    g_engine->m_render->BindTexture( nullptr );
}

//-----------------------------------------------------------------------------------------------
Mat44 PlayerController::GetModelToWorldTransform() const
{
    Mat44 modelToWorldTransform;

    Mat44 rotation = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
    rotation.Orthonormalize_XFwd_YLeft_ZUp();
    modelToWorldTransform.AppendTranslation3D( m_position );
    modelToWorldTransform.Append( rotation );
    return modelToWorldTransform;
}

//-----------------------------------------------------------------------------------------------
Viewport PlayerController::GetViewport() const
{
    int numOfJoinedPlayer = g_app->m_game->GetJoinedPlayerCount();
    if ( numOfJoinedPlayer == 2 )
    {
        if ( m_playerIndex == 0 ) return { 0.f, 0.0f, 1.f, 0.5f };
        if ( m_playerIndex == 1 ) return { 0.f, 0.5f, 1.f, 0.5f };
    }

    return { 0.f, 0.f, 1.f, 1.f };
}

//-----------------------------------------------------------------------------------------------
AABB2 PlayerController::GetCameraBounds() const
{
    if ( g_app->m_game->GetJoinedPlayerCount() == 2 )
    {
        return AABB2( 0.f, 0.f, 1600.f, 400.f );
    }

    return AABB2( 0.f, 0.f, 1600.f, 800.f );
}

//-----------------------------------------------------------------------------------------------
void PlayerController::ToggleCameraMode()
{
    if ( m_cameraMode == CameraMode::Actor )
    {
        m_cameraMode = CameraMode::FreeFly;
    }
    else
    {
        m_cameraMode = CameraMode::Actor;
    }
}

//-----------------------------------------------------------------------------------------------
void PlayerController::KilledBy( ActorHandle actorHandle )
{
    for ( int i = 0; i < static_cast< int >( m_map->m_game->m_playerControllers.size() ); ++i )
    {
        PlayerController* playerController = dynamic_cast< PlayerController* >( m_map->m_game->m_playerControllers[ i ] );
        if ( playerController && playerController->m_actorHandle == actorHandle )
        {
            playerController->m_killCount++;
        }
    }
}

//-----------------------------------------------------------------------------------------------
#pragma region Gold
void PlayerController::RenderAutoChessHUD()
{
    g_engine->m_render->BeginCamera( *m_screenCamera );

    // gold
    std::vector< Vertex > goldVerts;
    Texture*              goldTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/UI/gold.png" );
    g_engine->m_render->BindTexture( goldTexture );
    AABB2 goldBounds = AABB2( 120.f, 750.f, 220.f, 800.f );
    AddVertsForAABB2D( goldVerts, goldBounds, Rgba8::WHITE );
    g_engine->m_render->DrawVertexArray( goldVerts );
    g_engine->m_render->BindTexture( nullptr );

    // health
    std::vector< Vertex > heartVerts;
    Texture*              heartTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/UI/heart.png" );
    g_engine->m_render->BindTexture( heartTexture );
    AABB2 heartBounds = AABB2( 230.f, 750.f, 330.f, 800.f );
    AddVertsForAABB2D( heartVerts, heartBounds, Rgba8::WHITE );
    g_engine->m_render->DrawVertexArray( heartVerts );
    g_engine->m_render->BindTexture( nullptr );

    //traits
    std::vector< Vertex > traitsVerts;
    Texture*              traitsTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/UI/panel.png" );
    g_engine->m_render->BindTexture( traitsTexture );
    AABB2 traitsBounds = AABB2( 10.f, 10.f, 300.f, 750.f );
    AddVertsForAABB2D( traitsVerts, traitsBounds, Rgba8::WHITE );
    g_engine->m_render->DrawVertexArray( traitsVerts );
    g_engine->m_render->BindTexture( nullptr );

    // level
    std::vector< Vertex > levelVerts;
    Texture*              levelTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/UI/level.png" );
    g_engine->m_render->BindTexture( levelTexture );
    AABB2 levelBounds = AABB2( 310.f, 10.f, 510.f, 200.f );
    AddVertsForAABB2D( levelVerts, levelBounds, Rgba8::WHITE );
    g_engine->m_render->DrawVertexArray( levelVerts );
    g_engine->m_render->BindTexture( nullptr );

    // Traits
    RenderTraits();

    // Classes
    RenderClasses();

    // ready button
    std::vector< Vertex > readyverts;
    Texture*              texture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/UI/bone_breakers.png" );
    g_engine->m_render->BindTexture( texture );
    AddVertsForAABB2D( readyverts, m_readyButtonBound, Rgba8::WHITE );
    g_engine->m_render->DrawVertexArray( readyverts );
    g_engine->m_render->BindTexture( nullptr );

    // texts
    std::vector< Vertex > textVerts;
    BitmapFont*           font = g_engine->m_render->m_loadedFontsByName[ "SquirrelFixedFont" ];
    g_engine->m_render->BindTexture( &font->GetTexture() );

    font->AddVertsForTextInBox2D( textVerts, "Ready", m_readyButtonBound, 20.f, Rgba8::WHITE, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    font->AddVertsForTextInBox2D( textVerts, m_team, AABB2( 0.f, 750.f, 150.f, 800.f ), 15.f, Rgba8::CATPPUCCIN_RED, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );

    font->AddVertsForTextInBox2D( textVerts, Stringf( "%d", GetClamped( m_money, 0, 999999 ) ), AABB2( 200.f, 750.f, 300.f, 800.f ), 15.f, Rgba8::WHITE, 1.f, Vec2( 0.f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    font->AddVertsForTextInBox2D( textVerts, Stringf( "%d", GetClamped( m_health, 0, 100 ) ), AABB2( 310.f, 750.f, 410.f, 800.f ), 15.f, Rgba8::WHITE, 1.f, Vec2( 0.f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );

    font->AddVertsForTextInBox2D( textVerts, "Reroll", m_rerollButtonBound, 15.f, Rgba8::WHITE, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    font->AddVertsForTextInBox2D( textVerts, "Level Up", m_levelUpButtonBound, 10.f, Rgba8::WHITE, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );

    font->AddVertsForTextInBox2D( textVerts, Stringf( "%d", m_level ), AABB2( 370.f, 153.f, 470.f, 173.f ), 15.f, Rgba8::CATPPUCCIN_RED, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );

    g_engine->m_render->DrawVertexArray( textVerts );
    g_engine->m_render->BindTexture( nullptr );

    g_engine->m_render->EndCamera( *m_screenCamera );
}

//-----------------------------------------------------------------------------------------------
void PlayerController::RenderTraits()
{
    //std::vector<Vertex> verts;
    //AABB2 b = AABB2( 100.f, 655.f, 280.f, 675.f );
    //AddVertsForAABB2D( verts, b, Rgba8::WHITE );
    //g_engine->m_render->DrawVertexArray( verts );

    std::vector< Vertex > traitVerts;
    BitmapFont*           font = g_engine->m_render->m_loadedFontsByName[ "SquirrelFixedFont" ];
    g_engine->m_render->BindTexture( &font->GetTexture() );

    // Demon
    font->AddVertsForTextInBox2D( traitVerts, Stringf( "%d", m_traits[ "Demon" ] ), AABB2( 230.f, 674.f, 250.f, 694.f ), 15.f, Rgba8::CATPPUCCIN_RED, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    font->AddVertsForTextInBox2D( traitVerts, "5", AABB2( 260.f, 674.f, 280.f, 694.f ), 15.f, Rgba8::CATPPUCCIN_RED, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );

    std::string demonText = "";
    if ( m_traits[ "Demon" ] == 2 )
    {
        demonText = "+15% Damage";
    }
    else if ( m_traits[ "Demon" ] == 3 || m_traits[ "Demon" ] == 4 )
    {
        demonText = "+20% Damage";
    }
    else if ( m_traits[ "Demon" ] == 5 )
    {
        demonText = "Summon Boss";
    }
    font->AddVertsForTextInBox2D( traitVerts, demonText, AABB2( 100.f, 655.f, 280.f, 675.f ), 10.f, Rgba8::WHITE, 1.f, Vec2( 0.f, 0.5f ), TextDrawMode::OVERRUN );

    // Undead
    font->AddVertsForTextInBox2D( traitVerts, Stringf( "%d", m_traits[ "Undead" ] ), AABB2( 230.f, 604.f, 250.f, 624.f ), 15.f, Rgba8::CATPPUCCIN_MAUVE, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    font->AddVertsForTextInBox2D( traitVerts, "4", AABB2( 260.f, 604.f, 280.f, 624.f ), 15.f, Rgba8::CATPPUCCIN_MAUVE, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );

    std::string undeadText = "";
    if ( m_traits[ "Undead" ] == 2 || m_traits[ "Undead" ] == 3 )
    {
        undeadText = "+15% Lifesteal";
    }
    else if ( m_traits[ "Undead" ] == 4 )
    {
        undeadText = "+30% Lifesteal";
    }
    font->AddVertsForTextInBox2D( traitVerts, undeadText, AABB2( 100.f, 585.f, 280.f, 605.f ), 10.f, Rgba8::WHITE, 1.f, Vec2( 0.f, 0.5f ), TextDrawMode::OVERRUN );

    // Beast
    font->AddVertsForTextInBox2D( traitVerts, Stringf( "%d", m_traits[ "Beast" ] ), AABB2( 230.f, 534.f, 250.f, 554.f ), 15.f, Rgba8::CATPPUCCIN_GREEN, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    font->AddVertsForTextInBox2D( traitVerts, "4", AABB2( 260.f, 534.f, 280.f, 554.f ), 15.f, Rgba8::CATPPUCCIN_GREEN, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    std::string beastText = "";
    if ( m_traits[ "Beast" ] == 2 || m_traits[ "Beast" ] == 3 )
    {
        beastText = "+10% Attack Speed";
    }
    else if ( m_traits[ "Beast" ] == 4 )
    {
        beastText = "+25% Attack Speed";
    }
    font->AddVertsForTextInBox2D( traitVerts, beastText, AABB2( 100.f, 515.f, 280.f, 535.f ), 10.f, Rgba8::WHITE, 1.f, Vec2( 0.f, 0.5f ), TextDrawMode::OVERRUN );

    // Human
    font->AddVertsForTextInBox2D( traitVerts, Stringf( "%d", m_traits[ "Human" ] ), AABB2( 230.f, 464.f, 250.f, 484.f ), 15.f, Rgba8::CATPPUCCIN_YELLOW, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    font->AddVertsForTextInBox2D( traitVerts, "2", AABB2( 260.f, 464.f, 280.f, 484.f ), 15.f, Rgba8::CATPPUCCIN_YELLOW, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );

    std::string humanText = "";
    if ( m_traits[ "Human" ] == 2 )
    {
        humanText = "+5 Armor for all allies";
    }
    font->AddVertsForTextInBox2D( traitVerts, humanText, AABB2( 100.f, 445.f, 280.f, 465.f ), 10.f, Rgba8::WHITE, 1.f, Vec2( 0.f, 0.5f ), TextDrawMode::OVERRUN );
    g_engine->m_render->DrawVertexArray( traitVerts );
    g_engine->m_render->BindTexture( nullptr );
}

//-----------------------------------------------------------------------------------------------
void PlayerController::RenderClasses()
{
    std::vector< Vertex > traitVerts;
    BitmapFont*           font = g_engine->m_render->m_loadedFontsByName[ "SquirrelFixedFont" ];
    g_engine->m_render->BindTexture( &font->GetTexture() );

    // Warrior
    font->AddVertsForTextInBox2D( traitVerts, Stringf( "%d", m_classes[ "Warrior" ] ), AABB2( 230.f, 346.f, 250.f, 366.f ), 15.f, Rgba8::CATPPUCCIN_YELLOW, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    font->AddVertsForTextInBox2D( traitVerts, "5", AABB2( 260.f, 346.f, 280.f, 366.f ), 15.f, Rgba8::CATPPUCCIN_YELLOW, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    std::string warriorText = "";
    if ( m_classes[ "Warrior" ] == 2 )
    {
        warriorText = "+10 Armor";
    }
    else if ( m_classes[ "Warrior" ] == 3 || m_classes[ "Warrior" ] == 4 )
    {
        warriorText = "+20 Armor";
    }
    else if ( m_classes[ "Warrior" ] == 5 )
    {
        warriorText = "+35 Armor";
    }
    font->AddVertsForTextInBox2D( traitVerts, warriorText, AABB2( 100.f, 326.f, 280.f, 346.f ), 10.f, Rgba8::WHITE, 1.f, Vec2( 0.f, 0.5f ), TextDrawMode::OVERRUN );

    // Mage
    font->AddVertsForTextInBox2D( traitVerts, Stringf( "%d", m_classes[ "Mage" ] ), AABB2( 230.f, 276.f, 250.f, 296.f ), 15.f, Rgba8::CATPPUCCIN_BLUE, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    font->AddVertsForTextInBox2D( traitVerts, "4", AABB2( 260.f, 276.f, 280.f, 296.f ), 15.f, Rgba8::CATPPUCCIN_BLUE, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    std::string mageText = "";
    if ( m_classes[ "Mage" ] == 2 || m_classes[ "Mage" ] == 3 )
    {
        mageText = "+20% Spell Damage";
    }
    else if ( m_classes[ "Mage" ] == 4 )
    {
        mageText = "+40% Spell Damage";
    }
    font->AddVertsForTextInBox2D( traitVerts, mageText, AABB2( 100.f, 256.f, 280.f, 276.f ), 10.f, Rgba8::WHITE, 1.f, Vec2( 0.f, 0.5f ), TextDrawMode::OVERRUN );

    // Assassin
    font->AddVertsForTextInBox2D( traitVerts, Stringf( "%d", m_classes[ "Assassin" ] ), AABB2( 230.f, 206.f, 250.f, 226.f ), 15.f, Rgba8::CATPPUCCIN_MAUVE, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    font->AddVertsForTextInBox2D( traitVerts, "3", AABB2( 260.f, 206.f, 280.f, 226.f ), 15.f, Rgba8::CATPPUCCIN_MAUVE, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    std::string assassinText = "";
    if ( m_classes[ "Assassin" ] == 2 )
    {
        assassinText = "+15% Crit Chance";
    }
    else if ( m_classes[ "Assassin" ] == 3 )
    {
        assassinText = "+20% Crit Chance";
    }
    font->AddVertsForTextInBox2D( traitVerts, assassinText, AABB2( 100.f, 186.f, 280.f, 206.f ), 10.f, Rgba8::WHITE, 1.f, Vec2( 0.f, 0.5f ), TextDrawMode::OVERRUN );

    // Tank
    font->AddVertsForTextInBox2D( traitVerts, Stringf( "%d", m_classes[ "Tank" ] ), AABB2( 230.f, 136.f, 250.f, 156.f ), 15.f, Rgba8::CATPPUCCIN_GREEN, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    font->AddVertsForTextInBox2D( traitVerts, "3", AABB2( 260.f, 136.f, 280.f, 156.f ), 15.f, Rgba8::CATPPUCCIN_GREEN, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    std::string tankText = "";
    if ( m_classes[ "Tank" ] == 2 )
    {
        tankText = "+250 Max Health";
    }
    else if ( m_classes[ "Tank" ] == 3 )
    {
        tankText = "+500 Max Health";
    }
    font->AddVertsForTextInBox2D( traitVerts, tankText, AABB2( 100.f, 116.f, 280.f, 136.f ), 10.f, Rgba8::WHITE, 1.f, Vec2( 0.f, 0.5f ), TextDrawMode::OVERRUN );

    g_engine->m_render->DrawVertexArray( traitVerts );
    g_engine->m_render->BindTexture( nullptr );
}

//-----------------------------------------------------------------------------------------------
void PlayerController::HandleUpgrade()
{
    std::map< std::string, std::vector< Actor* > > handCards;
    for ( int actorIndex = 0; actorIndex < static_cast< int >( m_map->m_actors.size() ); ++actorIndex )
    {
        Actor* actor = m_map->m_actors[ actorIndex ];
        if ( actor == nullptr )
        {
            continue;
        }

        if ( actor->m_definition->m_faction == "Marine" )
        {
            continue;
        }

        if ( actor->m_team != m_team )
        {
            continue;
        }

        if ( actor->m_definition->m_name == "Abominable" )
        {
            handCards[ "Abominable" ].push_back( actor );
        }

        if ( actor->m_definition->m_name == "Barbarian" )
        {
            handCards[ "Barbarian" ].push_back( actor );
        }

        if ( actor->m_definition->m_name == "Baron" )
        {
            handCards[ "Baron" ].push_back( actor );
        }

        if ( actor->m_definition->m_name == "Blunderbore" )
        {
            handCards[ "Blunderbore" ].push_back( actor );
        }

        if ( actor->m_definition->m_name == "DarkMage" )
        {
            handCards[ "DarkMage" ].push_back( actor );
        }

        if ( actor->m_definition->m_name == "Diablo" )
        {
            handCards[ "Diablo" ].push_back( actor );
        }

        if ( actor->m_definition->m_name == "FallenShaman" )
        {
            handCards[ "FallenShaman" ].push_back( actor );
        }

        if ( actor->m_definition->m_name == "Ghost" )
        {
            handCards[ "Ghost" ].push_back( actor );
        }

        if ( actor->m_definition->m_name == "HellBovine" )
        {
            handCards[ "HellBovine" ].push_back( actor );
        }

        if ( actor->m_definition->m_name == "HellKnight" )
        {
            handCards[ "HellKnight" ].push_back( actor );
        }

        if ( actor->m_definition->m_name == "Noc" )
        {
            handCards[ "Noc" ].push_back( actor );
        }

        if ( actor->m_definition->m_name == "Salamander" )
        {
            handCards[ "Salamander" ].push_back( actor );
        }

        if ( actor->m_definition->m_name == "SkeletonSword" )
        {
            handCards[ "SkeletonSword" ].push_back( actor );
        }

        if ( actor->m_definition->m_name == "SpiderDemon" )
        {
            handCards[ "SpiderDemon" ].push_back( actor );
        }

        if ( actor->m_definition->m_name == "Wolf" )
        {
            handCards[ "Wolf" ].push_back( actor );
        }
    }

    for ( auto iter = handCards.begin(); iter != handCards.end(); ++iter )
    {
        std::vector< Actor* > chessList = iter->second;

        for ( int i = 0; i < 2; ++i )
        {
            std::vector< Actor* > tempList;
            for ( int j = 0; j < static_cast< int >( chessList.size() ); ++j )
            {
                Actor* actor = chessList[ j ];
                if ( !actor )
                {
                    continue;
                }

                if ( actor->m_level == i + 1 )
                {
                    tempList.push_back( actor );
                }
            }

            if ( tempList.size() >= 3 )
            {
                tempList[ 1 ]->m_isDestroyed = true;
                tempList[ 2 ]->m_isDestroyed = true;
                tempList[ 0 ]->m_level++;
                m_map->m_game->Play2DSoundOnce( "Data/Audio/Upgrade.mp3", 1.f );
                return;
            }
        }
    }
}

//-----------------------------------------------------------------------------------------------
void PlayerController::OnReadyClick( Vec2 mousePos )
{
    if ( m_map->m_isBattlePhase || m_map->m_isResultPhase )
    {
        return;
    }

    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_LEFT_MOUSE ) && IsPointInsideAABB2D( mousePos, m_readyButtonBound ) )
    {
        m_isReady = true;
        m_spawnInfos.clear();

        for ( int actorIndex = 0; actorIndex < static_cast< int >( m_map->m_actors.size() ); ++actorIndex )
        {
            Actor* actor = m_map->m_actors[ actorIndex ];
            if ( !actor )
            {
                continue;
            }

            if ( !actor->m_definition->m_isChess )
            {
                continue;
            }

            if ( actor->m_team != m_team )
            {
                continue;
            }

            SpawnInfo spawnInfo;
            spawnInfo.m_actorDefinition = actor->m_definition;
            spawnInfo.m_position        = actor->m_position;
            m_spawnInfos.push_back( spawnInfo );
        }

        for ( int playerIndex = 0; playerIndex < static_cast< int >( m_map->m_game->m_playerControllers.size() ); ++playerIndex )
        {
            PlayerController* playerController = m_map->m_game->m_playerControllers[ playerIndex ];
            if ( playerController != this )
            {
                m_map->m_game->m_currentPlayerController = playerController;
                return;
            }
        }
    }
}

//-----------------------------------------------------------------------------------------------
void PlayerController::OnReRollClick( Vec2 mousePos )
{
    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_LEFT_MOUSE ) && IsPointInsideAABB2D( mousePos, m_rerollButtonBound ) )
    {
        for ( int buttonIndex = 0; buttonIndex < static_cast< int >( m_map->m_imageButtons.size() ); ++buttonIndex )
        {
            ImageButton& slot = m_map->m_imageButtons[ buttonIndex ];
            int          cost = m_map->RollShopCardCost( m_level );
            Card         card = m_map->DrawRandomCardByCost( cost );

            slot.m_card = card;
        }
        m_map->m_game->Play2DSoundOnce( "Data/Audio/Buy.mp3", 1.f );
    }
}

//-----------------------------------------------------------------------------------------------
bool PlayerController::HasLivingAutoChessUnits()
{
    for ( int actorIndex = 0; actorIndex < static_cast< int >( m_map->m_actors.size() ); ++actorIndex )
    {
        Actor* actor = m_map->m_actors[ actorIndex ];

        if ( actor == nullptr )
        {
            continue;
        }

        if ( actor->m_definition->m_faction == "Marine" )
        {
            continue;
        }

        if ( actor->IsOnBench() )
        {
            continue;
        }

        if ( actor->m_team == m_team )
        {
            return true;
        }
    }

    return false;
}

//-----------------------------------------------------------------------------------------------
void PlayerController::UpdateTraitCount()
{
    int                                  demonCount  = 0;
    int                                  undeadCount = 0;
    int                                  beastCount  = 0;
    int                                  humanCount  = 0;

    std::map< std::string, std::string > nameToTrait;
    for ( int actorIndex = 0; actorIndex < static_cast< int >( m_map->m_actors.size() ); ++actorIndex )
    {
        Actor* actor = m_map->m_actors[ actorIndex ];
        if ( actor == nullptr )
        {
            continue;
        }

        if ( actor->m_definition->m_faction == "Marine" )
        {
            continue;
        }

        if ( actor->IsOnBench() )
        {
            continue;
        }

        if ( actor->m_team != m_team )
        {
            continue;
        }

        CardDefinition const* cardDef              = CardDefinition::GetByName( actor->m_definition->m_name );
        nameToTrait[ actor->m_definition->m_name ] = cardDef->m_trait;
    }

    for ( auto iter = nameToTrait.begin(); iter != nameToTrait.end(); ++iter )
    {
        std::string const& trait = iter->second;
        if ( trait == "Demon" )
        {
            demonCount++;
        }

        if ( trait == "Undead" )
        {
            undeadCount++;
        }

        if ( trait == "Human" )
        {
            humanCount++;
        }

        if ( trait == "Beast" )
        {
            beastCount++;
        }
    }

    m_traits[ "Demon" ]  = demonCount;
    m_traits[ "Undead" ] = undeadCount;
    m_traits[ "Human" ]  = humanCount;
    m_traits[ "Beast" ]  = beastCount;

    //DebuggerPrintf( "Demon:  %d\n", demonCount );
    //DebuggerPrintf( "Undead: %d\n", undeadCount );
    //DebuggerPrintf( "Human:  %d\n", humanCount );
    //DebuggerPrintf( "Beast:  %d\n", beastCount );
}

//-----------------------------------------------------------------------------------------------
void PlayerController::UpdateClassCount()
{
    int                                  warriorCount  = 0;
    int                                  mageCount     = 0;
    int                                  assassinCount = 0;
    int                                  tankCount     = 0;

    std::map< std::string, std::string > nameToClass;
    for ( int actorIndex = 0; actorIndex < static_cast< int >( m_map->m_actors.size() ); ++actorIndex )
    {
        Actor* actor = m_map->m_actors[ actorIndex ];
        if ( actor == nullptr )
        {
            continue;
        }

        if ( actor->m_definition->m_faction == "Marine" )
        {
            continue;
        }

        if ( actor->IsOnBench() )
        {
            continue;
        }

        if ( actor->m_team != m_team )
        {
            continue;
        }

        CardDefinition const* cardDef              = CardDefinition::GetByName( actor->m_definition->m_name );
        nameToClass[ actor->m_definition->m_name ] = cardDef->m_class;
    }

    for ( auto iter = nameToClass.begin(); iter != nameToClass.end(); ++iter )
    {
        std::string const& trait = iter->second;
        if ( trait == "Warrior" )
        {
            warriorCount++;
        }

        if ( trait == "Mage" )
        {
            mageCount++;
        }

        if ( trait == "Tank" )
        {
            tankCount++;
        }

        if ( trait == "Assassin" )
        {
            assassinCount++;
        }
    }

    m_classes[ "Warrior" ]  = warriorCount;
    m_classes[ "Mage" ]     = mageCount;
    m_classes[ "Tank" ]     = assassinCount;
    m_classes[ "Assassin" ] = tankCount;
}

#pragma endregion
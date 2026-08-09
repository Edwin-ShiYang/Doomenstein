#include "Game/App.hpp"
#include "Game/Game.hpp"
#include "Game/GameCommon.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Time.hpp"
#include "Engine/Core/Clock.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/DebugRenderSystem.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"

#include "Engine/Math/AABB2.hpp"

//-----------------------------------------------------------------------------------------------
App* g_app = nullptr;

//-----------------------------------------------------------------------------------------------
App::App()
{
    Startup();
    EngineConfig config = CreateEngineConfig();

    Clock::CreateSystemClock();

    g_engine = new Engine( config );
    g_engine->Startup();

    g_engine->m_render->CreateOrGetTextureFromFile( "Data/Fonts/SquirrelFixedFont.png" );
    g_engine->m_render->CreateOrGetBitmapFont( "Data/Fonts/SquirrelFixedFont", "SquirrelFixedFont" );

    DebugRenderConfig debugRenderConfig;
    DebugRenderSystemStartup( debugRenderConfig );

    LoadGameConfig();
    m_game = new Game();
    m_game->Startup();

    SubscribeEventCallbackFunction( "Quit", App::Event_Quit );
    SubscribeEventCallbackFunction( "TimeScale", App::Event_SetTimeScale );

    PrintKeyBindings();
    g_engine->m_devConsole->PrintRegisteredCommands();
}

//-----------------------------------------------------------------------------------------------
App::~App()
{
    Shutdown();

    m_game->Shutdown();

    delete m_game;
    m_game = nullptr;

    delete g_engine;
    g_engine = nullptr;

    Clock::DestroySystemClock();

    DebugRenderSystemShutdown();
}

//-----------------------------------------------------------------------------------------------
void App::Startup()
{
    LoadGameConfig( "Data/GameConfig.xml" );
}

//-----------------------------------------------------------------------------------------------
void App::Shutdown()
{
}

//-----------------------------------------------------------------------------------------------
void App::RunMainLoop()
{
    while ( !IsQuitting() )
    {
        RunFrame();
    }
}

//-----------------------------------------------------------------------------------------------
void App::RunFrame()
{
    Clock::GetSystemClock().TickSystemClock();

    g_engine->BeginFrame();
    DebugRenderBeginFrame();
    m_game->BeginFrame();

    Update();
    Render();

    m_game->EndFrame();
    DebugRenderEndFrame();
    g_engine->EndFrame();
}

//-----------------------------------------------------------------------------------------------
void App::Update()
{
    UpdateFromKeyboard();

    bool lostFocus = !g_engine->m_window->HasFocus();
    if ( lostFocus || g_engine->m_devConsole->IsOpen() )
    {
        g_engine->m_input->SetCursorMode( CursorMode::POINTER );
    }
    else
    {
        g_engine->m_input->SetCursorMode( CursorMode::FPS );
    }

    if ( m_game )
    {
        m_game->Update();
    }
}

//-----------------------------------------------------------------------------------------------
void App::Render() const
{
    if ( m_game )
    {
        m_game->Render();
    }

    RenderDevConsole();
}

//-----------------------------------------------------------------------------------------------
void App::RenderDevConsole() const
{
    if ( g_engine->m_devConsole->GetMode() == DevConsoleMode::OPEN_FULL )
    {
        AABB2 devConsoleBound = g_gameConfigBlackboard.GetValue( "screenSize", AABB2( 0.f, 0.f, 1600.f, 800.f ) );
        g_engine->m_devConsole->Render( devConsoleBound );
    }
}

//-----------------------------------------------------------------------------------------------
void App::UpdateFromKeyboard()
{
    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_TILDE ) )
    {
        g_engine->m_devConsole->ToggleOpen( DevConsoleMode::OPEN_FULL );
        g_engine->m_input->SetCursorMode( CursorMode::POINTER );
    }
}

//-----------------------------------------------------------------------------------------------
void App::SetIsQuitting()
{
    m_isQuitting = true;
}

//-----------------------------------------------------------------------------------------------
bool App::IsQuitting() const
{
    return m_isQuitting;
}

//-----------------------------------------------------------------------------------------------
void App::PrintKeyBindings() const
{
    g_engine->m_devConsole->AddLine( Rgba8( 166, 227, 161 ), "Key Bindings" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "Left Mouse: Drag Unit" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "Right Mouse: Sell Unit Under Cursor" );
}

//-----------------------------------------------------------------------------------------------
EngineConfig App::CreateEngineConfig()
{
    EngineConfig config;

    // Animation
    bool         enableAnimation               = g_gameConfigBlackboard.GetValue( "animation", false );
    config.m_animationSystemConfig.m_isEnabled = enableAnimation;
    if ( enableAnimation )
    {
        config.m_animationSystemConfig.m_animationGraphDefsFilePath = g_gameConfigBlackboard.GetValue( "animationGraphDefs", "" );
        GUARANTEE_OR_DIE( !config.m_animationSystemConfig.m_animationGraphDefsFilePath.empty(), "GameConfig is missing required attribute: animationGraphDefs" );

        config.m_animationSystemConfig.m_animationSetDefsFilePath = g_gameConfigBlackboard.GetValue( "animationSetDefs", "" );
        GUARANTEE_OR_DIE( !config.m_animationSystemConfig.m_animationSetDefsFilePath.empty(), "GameConfig is missing required attribute: animationSetDefs" );
    }

    // GAS
    bool enableGAS                           = g_gameConfigBlackboard.GetValue( "gas", false );
    config.m_abilitySystemConfig.m_isEnabled = enableGAS;
    if ( enableGAS )
    {
        config.m_abilitySystemConfig.m_gameplayEffectDefsFilePath = g_gameConfigBlackboard.GetValue( "gameplayEffectDefs", "" );
        GUARANTEE_OR_DIE( !config.m_abilitySystemConfig.m_gameplayEffectDefsFilePath.empty(), "GameConfig is missing required attribute: gameplayEffectDefs" );

        config.m_abilitySystemConfig.m_gameplayAbilityDefsFilePath = g_gameConfigBlackboard.GetValue( "gameplayAbilityDefs", "" );
        GUARANTEE_OR_DIE( !config.m_abilitySystemConfig.m_gameplayAbilityDefsFilePath.empty(), "GameConfig is missing required attribute: gameplayAbilityDefs" );

        config.m_abilitySystemConfig.m_abilitySystemComponentDefsFilePath = g_gameConfigBlackboard.GetValue( "abilitySystemComponentDefs", "" );
        GUARANTEE_OR_DIE( !config.m_abilitySystemConfig.m_abilitySystemComponentDefsFilePath.empty(), "GameConfig is missing required attribute: abilitySystemComponentDefs" );
    }

    // Window
    bool        isFullScreen             = g_gameConfigBlackboard.GetValue( "isFullScreen", false );
    std::string windowTitle              = g_gameConfigBlackboard.GetValue( "windowTitle", "Unknow Title" );
    config.m_windowConfig.m_windowTitle  = windowTitle;
    config.m_windowConfig.m_isFullScreen = isFullScreen;

    // ImGUI
    std::string imguiFontPath                 = g_gameConfigBlackboard.GetValue( "imguiFontPath", "Data/Fonts/Consolas-Regular.ttf" );
    float       imguiFontSize                 = g_gameConfigBlackboard.GetValue( "imguiFontSize", 18.0f );
    config.m_dearImGUISystemConfig.m_fontPath = imguiFontPath;
    config.m_dearImGUISystemConfig.m_fontSize = imguiFontSize;

    // Network
    config.m_networkConfig.m_isEnabled = false;

    // Render
    config.m_renderConfig.m_enablePBR                = false;
    config.m_renderConfig.m_hdrTexture               = g_gameConfigBlackboard.GetValue( "hdrTexture", "" );
    config.m_renderConfig.m_pbrLitStatic             = g_gameConfigBlackboard.GetValue( "pbrLitStatic", "Data/Shaders/pbrLitStatic" );
    config.m_renderConfig.m_pbrLitSkinned            = g_gameConfigBlackboard.GetValue( "pbrLitSkinned", "Data/Shaders/pbrLitSkinned" );
    config.m_renderConfig.m_brightPass               = g_gameConfigBlackboard.GetValue( "brightPass", "Data/Shaders/BrightPass" );
    config.m_renderConfig.m_horizontalBlurPass       = g_gameConfigBlackboard.GetValue( "horizontalBlurPass", "Data/Shaders/HorizontalBlurPass" );
    config.m_renderConfig.m_verticalBlurPass         = g_gameConfigBlackboard.GetValue( "verticalBlurPass", "Data/Shaders/VerticalBlur" );
    config.m_renderConfig.m_toneMappingPass          = g_gameConfigBlackboard.GetValue( "toneMappingPass", "Data/Shaders/ToneMapping" );
    config.m_renderConfig.m_shadowMap                = g_gameConfigBlackboard.GetValue( "shadowMap", "Data/Shaders/ShadowMap" );
    config.m_renderConfig.m_skybox                   = g_gameConfigBlackboard.GetValue( "skybox", "Data/Shaders/Skybox" );
    config.m_renderConfig.m_equirectangularToCubemap = g_gameConfigBlackboard.GetValue( "equirectangularToCubemap", "Data/Shaders/EquirectangularToCubemap" );
    config.m_renderConfig.m_irradianceConvolution    = g_gameConfigBlackboard.GetValue( "irradianceConvolution", "Data/Shaders/IrradianceConvolution" );
    config.m_renderConfig.m_prefilterEnvironment     = g_gameConfigBlackboard.GetValue( "prefilterEnvironment", "Data/Shaders/PrefilterEnvironment" );
    config.m_renderConfig.m_brdfIntegration          = g_gameConfigBlackboard.GetValue( "brdfIntegration", "Data/Shaders/BRDFIntegration" );

    return config;
}

//-----------------------------------------------------------------------------------------------
bool App::Event_Quit( [[maybe_unused]] EventArgs& args )
{
    g_app->SetIsQuitting();
    return true;
}

//-----------------------------------------------------------------------------------------------
bool App::Event_SetTimeScale( EventArgs& args )
{
    if ( !g_engine->m_devConsole || !g_engine->m_devConsole->IsOpen() )
    {
        return false;
    }

    float scale = static_cast< float >( args.GetValue( "Scale", -1.f ) );

    if ( scale < 0.f )
    {
        g_engine->m_devConsole->AddLine( DevConsole::ERROR_COLOR, "[Error] Set the time scale by typing: TimeScale Scale=0.1" );

        return false;
    }

    g_app->m_game->m_clock->SetTimeScale( scale );
    return true;
}

//-----------------------------------------------------------------------------------------------
void App::LoadGameConfig()
{
    XmlResult result = m_gameConfigDoc.LoadFile( GAME_CONFIG_PATH );
    GUARANTEE_OR_DIE( result == XML_SUCCESS, "Failed to load XML file!" );

    XmlElement* root = m_gameConfigDoc.RootElement();
    GUARANTEE_OR_DIE( root != nullptr, "No root element!" );

    g_gameConfigBlackboard.PopulateFromXmlElementAttributes( *root );
}

//-----------------------------------------------------------------------------------------------
void App::LoadGameConfig( char const* path )
{
    XmlResult result = m_gameConfigDoc.LoadFile( path );
    GUARANTEE_OR_DIE( result == XML_SUCCESS, "Failed to load XML file!" );

    XmlElement* root = m_gameConfigDoc.RootElement();
    GUARANTEE_OR_DIE( root != nullptr, "No root element!" );

    g_gameConfigBlackboard.PopulateFromXmlElementAttributes( *root );
}
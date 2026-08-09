#pragma once

//-----------------------------------------------------------------------------------------------
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Core/Engine.hpp"

//-----------------------------------------------------------------------------------------------
class Game;
class Camera;
class App;
class NamedStrings;

extern App* g_app;

//-----------------------------------------------------------------------------------------------
class App
{
public:
    App();
    ~App();

    void         Startup();
    void         Shutdown();

    void         RunMainLoop();
    void         RunFrame();

    void         Update();
    void         UpdateFromKeyboard();

    void         Render() const;
    void         RenderDevConsole() const;

    void         SetIsQuitting();
    bool         IsQuitting() const;

    void         PrintKeyBindings() const;

    EngineConfig CreateEngineConfig();
    void         LoadGameConfig( char const* path );

    static bool  Event_Quit( EventArgs& args );
    static bool  Event_SetTimeScale( EventArgs& args );

private:
    void LoadGameConfig();

public:
    bool  m_isQuitting = false;
    Game* m_game;

private:
    XmlDocument m_gameConfigDoc;
};
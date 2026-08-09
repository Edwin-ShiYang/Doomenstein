#include "Game/ActorDefinition.hpp"
#include "Game/GameCommon.hpp"
#include "Game/SpriteAnimationGroupDefinition.hpp"

#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/VertexLayout.hpp"

//-----------------------------------------------------------------------------------------------
std::vector< ActorDefinition* > ActorDefinition::s_definitions;

//-----------------------------------------------------------------------------------------------
ActorDefinition::~ActorDefinition()
{
    for ( std::map< std::string, SpriteAnimationGroupDefinition* >::iterator it = m_animationGroups.begin(); it != m_animationGroups.end(); ++it )
    {
        delete it->second;
    }
    m_animationGroups.clear();

    m_shader      = nullptr;
    m_spriteSheet = nullptr;
}

//-----------------------------------------------------------------------------------------------
bool ActorDefinition::LoadFromXmlElement( XmlElement const& element )
{
    m_name           = ParseXmlAttribute( element, "name", m_name );
    m_faction        = ParseXmlAttribute( element, "faction", m_faction );
    m_health         = ParseXmlAttribute( element, "health", m_health );
    m_canBePossessed = ParseXmlAttribute( element, "canBePossessed", m_canBePossessed );
    m_corpseLifetime = ParseXmlAttribute( element, "corpseLifetime", m_corpseLifetime );
    m_visible        = ParseXmlAttribute( element, "visible", m_visible );
    m_dieOnSpawn     = ParseXmlAttribute( element, "dieOnSpawn", m_dieOnSpawn );
    m_isChess        = ParseXmlAttribute( element, "isChess", m_isChess );
    m_refireTime     = ParseXmlAttribute( element, "refireTime", m_refireTime );

    LoadDataFromChildElement( element, "Collision" );
    LoadDataFromChildElement( element, "Physics" );
    LoadDataFromChildElement( element, "Camera" );
    LoadDataFromChildElement( element, "AI" );
    LoadDataFromChildElement( element, "Visuals" );
    LoadDataFromChildElement( element, "Inventory" );
    LoadDataFromChildElement( element, "Sounds" );

    return false;
}

//-----------------------------------------------------------------------------------------------
void ActorDefinition::LoadDataFromChildElement( XmlElement const& parentElement, std::string const& elementName )
{
    XmlElement const* element = parentElement.FirstChildElement( elementName.c_str() );
    if ( !element )
    {
        return;
    }

    if ( elementName == "Collision" )
    {
        m_physicsRadius      = ParseXmlAttribute( *element, "radius", m_physicsRadius );
        m_physicsHeight      = ParseXmlAttribute( *element, "height", m_physicsHeight );
        m_collidesWithWorld  = ParseXmlAttribute( *element, "collidesWithWorld", m_collidesWithWorld );
        m_collidesWithActors = ParseXmlAttribute( *element, "collidesWithActors", m_collidesWithActors );
        m_dieOnCollide       = ParseXmlAttribute( *element, "dieOnCollide", m_dieOnCollide );
        m_damageOnCollide    = ParseXmlAttribute( *element, "damageOnCollide", m_damageOnCollide, '~' );
        m_impulseOnCollide   = ParseXmlAttribute( *element, "impulseOnCollide", m_impulseOnCollide );
    }
    else if ( elementName == "Physics" )
    {
        m_simulated = ParseXmlAttribute( *element, "simulated", m_simulated );
        m_walkSpeed = ParseXmlAttribute( *element, "walkSpeed", m_walkSpeed );
        m_runSpeed  = ParseXmlAttribute( *element, "runSpeed", m_runSpeed );
        m_turnSpeed = ParseXmlAttribute( *element, "turnSpeed", m_turnSpeed );
        m_drag      = ParseXmlAttribute( *element, "drag", m_drag );
        m_flying    = ParseXmlAttribute( *element, "flying", m_flying );
    }
    else if ( elementName == "Camera" )
    {
        m_eyeHeight = ParseXmlAttribute( *element, "eyeHeight", m_eyeHeight );
        m_cameraFOV = ParseXmlAttribute( *element, "cameraFOV", m_cameraFOV );
    }
    else if ( elementName == "AI" )
    {
        m_aiEnabled   = ParseXmlAttribute( *element, "aiEnabled", m_aiEnabled );
        m_sightRadius = ParseXmlAttribute( *element, "sightRadius", m_sightRadius );
        m_sightRadius = ParseXmlAttribute( *element, "sightRadius", m_sightRadius );
        m_sightAngle  = ParseXmlAttribute( *element, "sightAngle", m_sightAngle );
        m_attackRange = ParseXmlAttribute( *element, "attackRange", m_attackRange );
    }
    else if ( elementName == "Visuals" )
    {
        m_size          = ParseXmlAttribute( *element, "size", m_size );
        m_pivot         = ParseXmlAttribute( *element, "pivot", m_pivot );
        m_billboardType = GetBillboardTypeFromString( ParseXmlAttribute( *element, "billboardType", "NONE" ) );
        m_renderLit     = ParseXmlAttribute( *element, "renderLit", m_renderLit );
        m_renderRounded = ParseXmlAttribute( *element, "renderRounded", m_renderRounded );
        m_cellCount     = ParseXmlAttribute( *element, "cellCount", m_cellCount );

        if ( !m_isChess )
        {
            // SpriteSheet
            std::string spriteSheetPath = ParseXmlAttribute( *element, "spriteSheet", "EMPTY PATH" );
            GUARANTEE_OR_DIE( spriteSheetPath != "EMPTY PATH", Stringf( "ActorDefinition::LoadDataFromChildElement - spriteSheetPath is EMPTY!!" ) );
            Texture* texture = g_engine->m_render->CreateOrGetTextureFromFile( spriteSheetPath.c_str() );
            GUARANTEE_OR_DIE( texture, Stringf( "ActorDefinition::LoadDataFromChildElement - texture is null!!" ) );

            m_spriteSheet = new SpriteSheet( *texture, m_cellCount );
        }

        // Shader
        std::string shaderPath = ParseXmlAttribute( *element, "shader", "EMPTY PATH" );
        GUARANTEE_OR_DIE( shaderPath != "EMPTY PATH", Stringf( "ActorDefinition::LoadDataFromChildElement - shaderPath is EMPTY!!" ) );
        m_shader = g_engine->m_render->CreateOrGetShader( shaderPath.c_str(), VertexLayoutType::PCUTBN );

        // <AnimationGroup>
        XmlElement const* animationGroupElement = element->FirstChildElement( "AnimationGroup" );
        GUARANTEE_OR_DIE( animationGroupElement, Stringf( "AnimationGroup is not Found" ) );

        while ( animationGroupElement )
        {
            SpriteAnimationGroupDefinition* spriteAnimationGroupDefinition = new SpriteAnimationGroupDefinition();
            spriteAnimationGroupDefinition->m_actorDef                     = this;
            spriteAnimationGroupDefinition->LoadFromXmlElement( *animationGroupElement );
            m_animationGroups[ spriteAnimationGroupDefinition->m_name ] = spriteAnimationGroupDefinition;

            animationGroupElement = animationGroupElement->NextSiblingElement();
        }
    }
    else if ( elementName == "Inventory" )
    {
        XmlElement const* weaponElement = element->FirstChildElement( "Weapon" );
        GUARANTEE_OR_DIE( weaponElement, Stringf( "weaponElement is not Found" ) );
        while ( weaponElement )
        {
            std::string weaponName = ParseXmlAttribute( *weaponElement, "name", "UNKNOWN NAME" );
            m_weaponNames.push_back( weaponName );
            weaponElement = weaponElement->NextSiblingElement();
        }
    }
    else if ( elementName == "Sounds" )
    {
        XmlElement const* soundElement = element->FirstChildElement( "Sound" );
        GUARANTEE_OR_DIE( soundElement, Stringf( "soundElement is not Found" ) );
        while ( soundElement )
        {
            std::string name = ParseXmlAttribute( *soundElement, "sound", "UNKNOWN NAME" );
            std::string file = ParseXmlAttribute( *soundElement, "name", "UNKNOWN FILE" );
            m_sounds[ name ] = file;
            soundElement     = soundElement->NextSiblingElement();
        }
    }
}

//-----------------------------------------------------------------------------------------------
void ActorDefinition::InitializeDefinitions( std::string const& filePath )
{
    XmlDocument actorDefsXml;
    XmlResult   result = actorDefsXml.LoadFile( filePath.c_str() );
    GUARANTEE_OR_DIE( result == XML_SUCCESS, Stringf( "Failed to load actor defs file: %s", filePath.c_str() ) );

    XmlElement* rootElement = actorDefsXml.RootElement();
    GUARANTEE_OR_DIE( rootElement, Stringf( "Root Element is not found!" ) );

    XmlElement* actorDefElement = rootElement->FirstChildElement();
    while ( actorDefElement )
    {
        std::string actorDefElementName = actorDefElement->Name();
        GUARANTEE_OR_DIE( actorDefElementName == "ActorDefinition", Stringf( "ActorDefinition is not Found" ) );

        ActorDefinition* actorDef = new ActorDefinition();
        actorDef->LoadFromXmlElement( *actorDefElement );
        s_definitions.push_back( actorDef );

        actorDefElement = actorDefElement->NextSiblingElement();
    }
}

//-----------------------------------------------------------------------------------------------
void ActorDefinition::ClearDefinitions()
{
    for ( int actorDefIndex = 0; actorDefIndex < static_cast< int >( s_definitions.size() ); ++actorDefIndex )
    {
        if ( s_definitions[ actorDefIndex ] )
        {
            delete s_definitions[ actorDefIndex ];
            s_definitions[ actorDefIndex ] = nullptr;
        }
    }
}

//-----------------------------------------------------------------------------------------------
ActorDefinition const* ActorDefinition::GetByName( std::string const& name )
{
    for ( int actorDefIndex = 0; actorDefIndex < static_cast< int >( s_definitions.size() ); ++actorDefIndex )
    {
        ActorDefinition* actorDef = s_definitions[ actorDefIndex ];
        if ( actorDef->m_name == name )
        {
            return actorDef;
        }
    }
    return nullptr;
}

//-----------------------------------------------------------------------------------------------
BillboardType ActorDefinition::GetBillboardTypeFromString( std::string type )
{
    if ( type == "WorldUpFacing" )
    {
        return BillboardType::WORLD_UP_FACING;
    }

    if ( type == "WorldUpOpposing" )
    {
        return BillboardType::WORLD_UP_OPPOSING;
    }

    if ( type == "FullOpposing" )
    {
        return BillboardType::FULL_OPPOSING;
    }

    if ( type == "FullFacing" )
    {
        return BillboardType::FULL_FACING;
    }

    return BillboardType::None;
}

//-----------------------------------------------------------------------------------------------
std::string ActorDefinition::GetSoundByName( std::string name ) const
{
    auto iter = m_sounds.find( name );
    if ( iter != m_sounds.end() )
    {
        return iter->second;
    }

    return "UNKNOWN SOUND";
}

//-----------------------------------------------------------------------------------------------
SpriteAnimationGroupDefinition* ActorDefinition::GetSpriteAnimationGroupDefinitionByName( std::string const& name ) const
{
    auto iter = m_animationGroups.find( name );
    if ( iter != m_animationGroups.end() )
    {
        return iter->second;
    }

    return nullptr;
}
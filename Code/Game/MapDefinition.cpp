#include "Game/GameCommon.hpp"
#include "Game/MapDefinition.hpp"
#include "Game/SpawnInfo.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Renderer/VertexLayout.hpp"

//-----------------------------------------------------------------------------------------------
std::vector< MapDefinition* > MapDefinition::s_definitions;

//-----------------------------------------------------------------------------------------------
bool                          MapDefinition::LoadFromXmlElement( XmlElement const& element )
{
    m_name = ParseXmlAttribute( element, "name", m_name );
    GUARANTEE_OR_DIE( !m_name.empty(), Stringf( "MapDefinition::LoadFromXmlElement - name is empty!" ) );

    m_image = CreateImage( element );
    GUARANTEE_OR_DIE( m_image.GetRawData(), Stringf( "MapDefinition::LoadFromXmlElement - image is empty!" ) );

    m_shader = CreateShader( element );
    GUARANTEE_OR_DIE( m_shader, Stringf( "MapDefinition::LoadFromXmlElement - m_shader is null!" ) );

    m_spriteSheetTexture = CreateTexture( element );
    GUARANTEE_OR_DIE( m_spriteSheetTexture, Stringf( "MapDefinition::LoadFromXmlElement - spriteSheetTexture is empty!" ) );

    m_spriteSheetCellCount = ParseXmlAttribute( element, "spriteSheetCellCount", m_spriteSheetCellCount );
    GUARANTEE_OR_DIE( m_spriteSheetCellCount.x > 0 && m_spriteSheetCellCount.y > 0, Stringf( "MapDefinition::LoadFromXmlElement - spriteSheetCellCount is ZERO" ) );

    return true;
}

//-----------------------------------------------------------------------------------------------
Image MapDefinition::CreateImage( XmlElement const& element )
{
    std::string imagePath = ParseXmlAttribute( element, "imagePath", std::string( "Data/Maps/TestMap.png" ) );
    return g_engine->m_render->CreateImageFromFile( imagePath.c_str() );
}

//-----------------------------------------------------------------------------------------------
Texture* MapDefinition::CreateTexture( XmlElement const& element )
{
    std::string spriteSheetTexturePath = ParseXmlAttribute( element, "spriteSheetTexturePath", std::string( "Data/Images/Terrain_8x8.png" ) );
    return g_engine->m_render->CreateOrGetTextureFromFile( spriteSheetTexturePath.c_str() );
}

//-----------------------------------------------------------------------------------------------
Shader* MapDefinition::CreateShader( XmlElement const& element )
{
    std::string shaderPath = ParseXmlAttribute( element, "shaderPath", std::string( "Data/Shaders/Diffuse" ) );
    return g_engine->m_render->CreateShaderAndComplie( shaderPath.c_str(), VertexLayoutType::PCUTBN );
}

//-----------------------------------------------------------------------------------------------
void MapDefinition::InitializeDefinitions()
{
    XmlDocument mapDefsXml;
    std::string filePath = g_gameConfigBlackboard.GetValue( "mapDefinitionPath", "Data/Definitions/MapDefinitions.xml" );
    XmlResult   result   = mapDefsXml.LoadFile( filePath.c_str() );
    GUARANTEE_OR_DIE( result == XML_SUCCESS, Stringf( "Failed to load map defs file: %s", filePath.c_str() ) );

    XmlElement* rootElement = mapDefsXml.RootElement();
    GUARANTEE_OR_DIE( rootElement, Stringf( "Root Element is not found!" ) );

    XmlElement* mapDefElement = rootElement->FirstChildElement();
    while ( mapDefElement )
    {
        std::string elementName = mapDefElement->Name();
        GUARANTEE_OR_DIE( elementName == "MapDefinition", Stringf( "Root child is not MapDefinition" ) );

        MapDefinition* mapDef = new MapDefinition();
        mapDef->LoadFromXmlElement( *mapDefElement );

        XmlElement* spawnInfoRootElement = mapDefElement->FirstChildElement();
        GUARANTEE_OR_DIE( spawnInfoRootElement, Stringf( "SpawnInfos is not found!" ) );

        XmlElement* spawnInfoElement = spawnInfoRootElement->FirstChildElement();
        while ( spawnInfoElement )
        {
            std::string spawnInfoElementName = spawnInfoElement->Name();
            GUARANTEE_OR_DIE( spawnInfoElementName == "SpawnInfo", Stringf( "SpawnInfo is Not Found" ) );

            SpawnInfo spawnInfo;
            spawnInfo.LoadFromXmlElement( *spawnInfoElement );
            mapDef->m_spawnInfos.push_back( spawnInfo );

            spawnInfoElement = spawnInfoElement->NextSiblingElement();
        }

        s_definitions.push_back( mapDef );

        mapDefElement = mapDefElement->NextSiblingElement();
    }
}

//-----------------------------------------------------------------------------------------------
void MapDefinition::ClearDefinitions()
{
    for ( int mapIndex = 0; mapIndex < static_cast< int >( s_definitions.size() ); ++mapIndex )
    {
        if ( s_definitions[ mapIndex ] )
        {
            delete s_definitions[ mapIndex ];
            s_definitions[ mapIndex ] = nullptr;
        }
    }
}

//-----------------------------------------------------------------------------------------------
MapDefinition const* MapDefinition::GetByName( std::string const& name )
{
    for ( int mapIndex = 0; mapIndex < static_cast< int >( s_definitions.size() ); ++mapIndex )
    {
        MapDefinition* mapDef = s_definitions[ mapIndex ];
        if ( mapDef->m_name == name )
        {
            return mapDef;
        }
    }
    return nullptr;
}
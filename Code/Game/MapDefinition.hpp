#pragma once


//-----------------------------------------------------------------------------------------------
#include "Engine/Core/XmlUtils.hpp"
#include "Engine/Core/Image.hpp"


//-----------------------------------------------------------------------------------------------
class Shader;
class Texture;
class SpawnInfo;


//-----------------------------------------------------------------------------------------------
class MapDefinition 
{
public:
	MapDefinition() = default;
	~MapDefinition() = default;

	bool         LoadFromXmlElement( XmlElement const& element );
	Image        CreateImage( XmlElement const& element );
	Texture*     CreateTexture( XmlElement const& element );
	Shader*      CreateShader( XmlElement const& element );

	static void  InitializeDefinitions();
	static void  ClearDefinitions();
	static const MapDefinition* GetByName( std::string const& name );  

	static std::vector< MapDefinition* > s_definitions;

	std::string               m_name = "UNKNOWN NAME";
	Image                     m_image;
	Shader*                   m_shader;
	Texture*                  m_spriteSheetTexture;
	IntVec2                   m_spriteSheetCellCount;
	std::vector< SpawnInfo > m_spawnInfos;
};
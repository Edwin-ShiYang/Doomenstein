#pragma once


//-----------------------------------------------------------------------------------------------
#include "Engine/Core/XmlUtils.hpp"


//-----------------------------------------------------------------------------------------------
class CardDefinition
{
public:
	CardDefinition() = default;
	~CardDefinition() = default;

	bool         LoadFromXmlElement( XmlElement const& element );

	static void  InitializeDefinitions();
	static void  ClearDefinitions();
	static const CardDefinition* GetByName( std::string const& name );

	static std::vector< CardDefinition* > s_definitions;

	std::string                m_name   = "UNKNOWN NAME";
	int                        m_cost   = 0;
	std::string                m_file   = "UNKNOWN FILE";
	std::string                m_trait;
	std::string                m_class;
};
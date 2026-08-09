#include "Game/CardDefinition.hpp"

#include "Engine/Core/ErrorWarningAssert.hpp"


//-----------------------------------------------------------------------------------------------	
std::vector<CardDefinition*> CardDefinition::s_definitions;


//-----------------------------------------------------------------------------------------------	
bool CardDefinition::LoadFromXmlElement( XmlElement const& element )
{
	m_name   = ParseXmlAttribute( element, "name",   m_name );
	m_cost   = ParseXmlAttribute( element, "cost",   m_cost );
	m_file   = ParseXmlAttribute( element, "file",   m_file );
	m_trait  = ParseXmlAttribute( element, "trait",  m_trait );
	m_class  = ParseXmlAttribute( element, "class",  m_class );

	return true;
}


//-----------------------------------------------------------------------------------------------
void CardDefinition::InitializeDefinitions()
{
	XmlDocument cardDefsXml;
	XmlResult result = cardDefsXml.LoadFile( "Data/Definitions/CardDefinitions.xml" );
	GUARANTEE_OR_DIE( result == XML_SUCCESS, Stringf( "Failed to load card defs file" ) );

	XmlElement* rootElement = cardDefsXml.RootElement();
	GUARANTEE_OR_DIE( rootElement, Stringf( "Root Element is not found!" ) );

	XmlElement* cardDefElement = rootElement->FirstChildElement();
	while ( cardDefElement )
	{
		std::string elementName = cardDefElement->Name();
		GUARANTEE_OR_DIE( elementName == "CardDefinition", Stringf( "Root child is not CardDefinition" ) );

		CardDefinition* cardDef = new CardDefinition();
		cardDef->LoadFromXmlElement( *cardDefElement );
		s_definitions.push_back( cardDef );

		cardDefElement = cardDefElement->NextSiblingElement();
	}
}


//-----------------------------------------------------------------------------------------------
const CardDefinition* CardDefinition::GetByName( std::string const& name )
{
	for ( int i = 0; i < static_cast< int >( s_definitions.size() ); ++ i )
	{
		CardDefinition* cardDef = s_definitions [ i ];
		if ( cardDef->m_name == name )
		{
			return cardDef;
		}
	}
	return nullptr;
}
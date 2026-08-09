#include "Game/Entity.hpp"
#include "Engine/Math/Mat44.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Core/Engine.hpp"


//-----------------------------------------------------------------------------------------------
Entity::Entity( Game* owner )
	: m_game( owner )
{
}


//-----------------------------------------------------------------------------------------------
Entity::~Entity()
{
}


//-----------------------------------------------------------------------------------------------
void Entity::Update()
{
}


//-----------------------------------------------------------------------------------------------
void Entity::Render() const
{
	Mat44 modelToWorldTransform = GetModelToWorldTransform();
	g_engine->m_render->SetModelConstants( modelToWorldTransform, m_color );
}


//-----------------------------------------------------------------------------------------------
Mat44 Entity::GetModelToWorldTransform() const
{
	Mat44 modelToWorldTransform;

	Mat44 rotation = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
	rotation.Orthonormalize_XFwd_YLeft_ZUp();

	Mat44 scaleMatrix = Mat44::MakeNonUniformScale3D( m_scale );

	modelToWorldTransform.AppendTranslation3D( m_position );
	modelToWorldTransform.Append( rotation );
	modelToWorldTransform.Append( scaleMatrix );
	return modelToWorldTransform;
}


//-----------------------------------------------------------------------------------------------
void Entity::SetUniformScale( float scale )
{
	m_scale = Vec3( scale, scale, scale );
}


//-----------------------------------------------------------------------------------------------
void Entity::SetNonUniformScale( Vec3 const& scale )
{
	m_scale = Vec3( scale.x, scale.y, scale.z );
}
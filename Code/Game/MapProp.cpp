#include "Game/MapProp.hpp"


//-----------------------------------------------------------------------------------------------
MapProp::MapProp( Map* owner, Vec3 position, EulerAngles orientation, float scale )
	: m_map( owner )
	, m_position( position )
	, m_orientation( orientation )
	, m_scale( scale )
{
}


//-----------------------------------------------------------------------------------------------
Mat44 MapProp::GetModelToWorldTransform() const
{
	Mat44 modelToWorldTransform;
	Mat44 orientation = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();

	modelToWorldTransform.AppendTranslation3D( m_position );
	modelToWorldTransform.Append( orientation );
	modelToWorldTransform.AppendScaleUniform3D( m_scale );

	return modelToWorldTransform;
}


//-----------------------------------------------------------------------------------------------
void MapProp::Render() const
{
	Mat44 modelToWorldTransform = GetModelToWorldTransform();
	g_engine->m_render->SetModelConstants( modelToWorldTransform );
	g_engine->m_render->BindTexture( m_texture );
	g_engine->m_render->DrawVertexArray( m_vertexes );
	g_engine->m_render->BindTexture( nullptr );
}


//-----------------------------------------------------------------------------------------------
void MapProp::Update()
{

}

#pragma once


//-----------------------------------------------------------------------------------------------
#include "Map.hpp"


//-----------------------------------------------------------------------------------------------
class Texture;


//-----------------------------------------------------------------------------------------------
class MapProp 
{
public:
	MapProp( Map* owner, Vec3 position, EulerAngles orientation, float scale );
	~MapProp() = default;

	Mat44 GetModelToWorldTransform() const;
	void Render() const;
	void Update();

	std::vector< Vertex > m_vertexes;
	Vec3                  m_position    = Vec3::ZERO;
	Map*                  m_map         = nullptr;
	EulerAngles           m_orientation = EulerAngles::ZERO;
	Texture*              m_texture     = nullptr;
	float                 m_scale       = 1.f;
};
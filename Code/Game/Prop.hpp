#pragma once


//-----------------------------------------------------------------------------------------------
#include "Game/Entity.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Core/Vertex.hpp"
#include <vector>


//-----------------------------------------------------------------------------------------------
class  Texture;
struct Rgba8;


//-----------------------------------------------------------------------------------------------
class Prop : public Entity 
{
public:
	Prop( Game* owner, Rgba8 const& color = Rgba8::WHITE );
	~Prop() = default;

	std::vector< Vertex > m_vertexes;
	Texture*              m_texture = nullptr;

	void Render() const override;
	void Update() override;
};
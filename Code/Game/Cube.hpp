#pragma once


//-----------------------------------------------------------------------------------------------
#include "Game/Prop.hpp"


//-----------------------------------------------------------------------------------------------
class Cube : public Prop
{
public:
	Cube( Game* owner, const Rgba8& color );
	Cube( Game* owner, Rgba8 const& colorXPos, Rgba8 const& colorXNeg, Rgba8 const& colorYPos, Rgba8 const& colorYNeg, Rgba8 const& colorZPos, Rgba8 const& colorZNeg );

	~Cube();

	void Update() override;
	void Render() const override;

public:
	Rgba8 m_colorXPos; 
	Rgba8 m_colorXNeg;
	Rgba8 m_colorYPos;
	Rgba8 m_colorYNeg;
	Rgba8 m_colorZPos;
	Rgba8 m_colorZNeg;
};
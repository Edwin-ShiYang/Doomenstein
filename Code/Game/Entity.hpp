#pragma once


//-----------------------------------------------------------------------------------------------
#include "Engine/Math/Vec3.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Math/Mat44.hpp"
#include "Engine/Core/Rgba8.hpp"


//-----------------------------------------------------------------------------------------------
class  Game;



//-----------------------------------------------------------------------------------------------
class Entity
{
public:
	Entity( Game* owner );
	virtual ~Entity();

#pragma region virtual
	virtual void  Update() = 0;
	virtual void  Render() const = 0;
	virtual Mat44 GetModelToWorldTransform() const;
#pragma endregion virtual


#pragma region Setters
	void          SetUniformScale( float scale );
	void          SetNonUniformScale( Vec3 const& scale );
#pragma endregion Setters


public:
	Vec3           m_position;           
	Vec3           m_velocity;
	Vec3           m_scale = Vec3( 1.0f, 1.0f, 1.0f );
	EulerAngles    m_orientation;
	EulerAngles    m_angularVelocity;
	Rgba8          m_color = Rgba8::WHITE;

protected:
	Game*          m_game = nullptr;
};  
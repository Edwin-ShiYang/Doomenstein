#pragma once

class GameBase 
{
public:
	GameBase() = default;
	virtual ~GameBase() = default;

	virtual void Update() = 0;
	virtual void Render() const = 0;

	virtual void Startup() = 0;
	virtual void Shutdown() = 0;

	virtual void BeginFrame() = 0;
	virtual void EndFrame() = 0;
};
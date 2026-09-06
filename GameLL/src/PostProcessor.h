#pragma once
#include "ShaderManager.h"

// Owns the full screen passes that turn the scene target into what the window
// shows. Deliberately knows nothing about SharedContext: Window owns one of
// these and StateManager.h already includes Window.h, so taking the shader
// manager directly keeps the includes acyclic.
//
// Every pass is optional. With no shader support, or if a shader fails to load,
// Apply falls back to blitting the scene unchanged.
class PostProcessor
{
public:
	PostProcessor();

	// Acquires the shaders. Safe to call more than once.
	void SetUp(ShaderManager* i_shaders);

	// Working targets follow the scene size.
	void OnResize(const sf::Vector2u& i_size);

	// Draws i_scene into i_target through the chain, using i_view as the screen
	// space view. Calls display() on the scene itself.
	void Apply(sf::RenderTexture& i_scene, sf::RenderTarget& i_target, const sf::View& i_view);

	void SetEnabled(bool i_enabled) { m_enabled = i_enabled; }
	bool IsEnabled() const { return m_enabled; }
	bool HasComposite() const { return m_composite != nullptr; }

	void SetVignetteStrength(float i_v) { m_vignetteStrength = i_v; }
	void SetGrainStrength(float i_v) { m_grainStrength = i_v; }

private:
	// Not owned. The shader manager outlives use but is destroyed before
	// Window, so no resource is released from here.
	ShaderManager* m_shaders = nullptr;
	sf::Shader* m_composite = nullptr;

	sf::Clock m_clock;
	bool m_enabled = true;
	float m_vignetteStrength = 0.35f;
	float m_grainStrength = 0.06f;
};

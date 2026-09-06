#pragma once
#include "ShaderManager.h"

// Owns the full screen passes that turn the scene target into what the window
// shows. Deliberately knows nothing about SharedContext: Window owns one of
// these and StateManager.h already includes Window.h, so taking the shader
// manager directly keeps the includes acyclic.
//
// Every pass is optional. With no shader support, or if a shader fails to load,
// Apply degrades to blitting the scene unchanged, and bloom is skipped on its
// own if only its shaders are missing.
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
	bool HasBloom() const { return m_brightPass != nullptr && m_blur != nullptr; }

	// Set every frame by Window. Null means the scene is left unlit.
	void SetLightmap(sf::RenderTexture* i_lightmap) { m_lightmap = i_lightmap; }

	void SetLightingStrength(float i_v) { m_lightingStrength = i_v; }
	void SetVignetteStrength(float i_v) { m_vignetteStrength = i_v; }
	void SetGrainStrength(float i_v) { m_grainStrength = i_v; }
	void SetBloomStrength(float i_v) { m_bloomStrength = i_v; }
	void SetBloomThreshold(float i_v) { m_bloomThreshold = i_v; }

private:
	// scene -> bright pass -> blur across -> blur down, leaving the result in
	// m_bloomA. Returns false when bloom is unavailable this frame.
	bool BuildBloom(sf::RenderTexture& i_scene);

	// Not owned. The shader manager outlives use but is destroyed before
	// Window, so no resource is released from here.
	ShaderManager* m_shaders = nullptr;
	sf::Shader* m_composite = nullptr;
	sf::Shader* m_brightPass = nullptr;
	sf::Shader* m_blur = nullptr;

	// Quarter resolution ping pong pair for the blur.
	sf::RenderTexture m_bloomA;
	sf::RenderTexture m_bloomB;

	// Not owned; Window builds it and hands it over each frame.
	sf::RenderTexture* m_lightmap = nullptr;
	float m_lightingStrength = 1.f;

	sf::Clock m_clock;
	bool m_enabled = true;
	float m_vignetteStrength = 0.35f;
	float m_grainStrength = 0.06f;
	float m_bloomStrength = 0.85f;
	float m_bloomThreshold = 0.5f;
};

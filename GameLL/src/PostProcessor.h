#pragma once
#include "ShaderManager.h"

// Turns the scene target into what the window shows:
//
//   scene -> x light map -> bright pass -> blur -> composite -> window
//
// The lighting step is a plain multiply blend rather than a shader, so it still
// works on a driver with no GLSL at all, and it runs before the bright pass so
// bloom comes from the lit image: a lit surface glows, one left in the dark
// does not.
//
// Deliberately knows nothing about SharedContext. Window owns one of these and
// StateManager.h already includes Window.h, so taking the shader manager
// directly keeps the includes acyclic.
//
// Every shader pass is optional. With no shader support Apply still lights the
// scene and then blits it, and bloom drops out on its own if only its two
// shaders are missing.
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

	// Set every frame by Window. Null leaves the scene unlit.
	void SetLightmap(sf::RenderTexture* i_lightmap) { m_lightmap = i_lightmap; }

	void SetEnabled(bool i_enabled) { m_enabled = i_enabled; }
	bool IsEnabled() const { return m_enabled; }
	bool HasComposite() const { return m_composite != nullptr; }
	bool HasBloom() const { return m_brightPass != nullptr && m_blur != nullptr; }

	void SetLightingEnabled(bool i_on) { m_lightingEnabled = i_on; }
	void SetVignetteStrength(float i_v) { m_vignetteStrength = i_v; }
	void SetGrainStrength(float i_v) { m_grainStrength = i_v; }
	void SetBloomStrength(float i_v) { m_bloomStrength = i_v; }
	void SetBloomThreshold(float i_v) { m_bloomThreshold = i_v; }

private:
	// scene x light map into m_lit. Returns whichever target the rest of the
	// chain should read from, which is the scene itself when there is nothing
	// to light with.
	sf::RenderTexture& ApplyLighting(sf::RenderTexture& i_scene);

	// source -> bright pass -> blur across and down, leaving the result in
	// m_bloomA. Returns false when bloom is unavailable this frame.
	bool BuildBloom(sf::RenderTexture& i_source);

	// Not owned. The shader manager outlives use but is destroyed before
	// Window, so no resource is released from here.
	ShaderManager* m_shaders = nullptr;
	sf::Shader* m_composite = nullptr;
	sf::Shader* m_brightPass = nullptr;
	sf::Shader* m_blur = nullptr;

	// Full resolution, holds the scene once the light map has been applied.
	sf::RenderTexture m_lit;
	// Quarter resolution ping pong pair for the blur.
	sf::RenderTexture m_bloomA;
	sf::RenderTexture m_bloomB;

	// Not owned; Window builds it and hands it over each frame.
	sf::RenderTexture* m_lightmap = nullptr;

	sf::Clock m_clock;
	bool m_enabled = true;
	bool m_lightingEnabled = true;
	float m_vignetteStrength = 0.35f;
	float m_grainStrength = 0.06f;
	float m_bloomStrength = 0.85f;
	float m_bloomThreshold = 0.5f;
};

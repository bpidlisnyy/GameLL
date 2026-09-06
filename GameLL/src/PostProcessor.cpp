#include "PostProcessor.h"

namespace {
	// Bloom is a blur, so it is built small: a quarter on each axis costs a
	// sixteenth of the fill rate, and it widens the glow for free because each
	// texel of the blur covers four screen pixels.
	const unsigned int BLOOM_DIVISOR = 4;
	// One five tap pass reaches about three texels. Repeating the separable
	// pair is much cheaper than a single kernel wide enough to look like glow.
	const int BLOOM_PASSES = 3;
}

PostProcessor::PostProcessor() {}

void PostProcessor::SetUp(ShaderManager* i_shaders) {
	m_shaders = i_shaders;
	if (!m_shaders) { return; }
	if (!ShaderManager::IsSupported()) {
		std::cerr << "! No shader support, post processing is off\n";
		return;
	}
	if (!m_composite && m_shaders->RequireResource("Composite")) {
		m_composite = m_shaders->GetResource("Composite");
	}
	if (!m_brightPass && m_shaders->RequireResource("BrightPass")) {
		m_brightPass = m_shaders->GetResource("BrightPass");
	}
	if (!m_blur && m_shaders->RequireResource("Blur")) {
		m_blur = m_shaders->GetResource("Blur");
	}
}

void PostProcessor::OnResize(const sf::Vector2u& i_size) {
	if (i_size.x == 0 || i_size.y == 0) { return; }
	if (m_lit.getSize() != i_size) {
		// Same rule as the scene: pixel art, so no interpolation.
		if (m_lit.create(i_size.x, i_size.y)) { m_lit.setSmooth(false); }
	}
	const unsigned int w = i_size.x / BLOOM_DIVISOR;
	const unsigned int h = i_size.y / BLOOM_DIVISOR;
	if (w == 0 || h == 0) { return; }
	if (m_bloomA.getSize().x == w && m_bloomA.getSize().y == h) { return; }
	if (m_bloomA.create(w, h)) { m_bloomA.setSmooth(true); }
	if (m_bloomB.create(w, h)) { m_bloomB.setSmooth(true); }
}

bool PostProcessor::BuildBloom(sf::RenderTexture& i_scene) {
	if (!m_brightPass || !m_blur) { return false; }
	if (m_bloomA.getSize().x == 0 || m_bloomB.getSize().x == 0) { return false; }
	if (i_scene.getSize().x == 0 || i_scene.getSize().y == 0) { return false; }

	const sf::Vector2f bloomSize(static_cast<float>(m_bloomA.getSize().x),
		static_cast<float>(m_bloomA.getSize().y));

	// scene -> bright pass -> A, scaled down on the way in
	sf::Sprite scene(i_scene.getTexture());
	scene.setScale(bloomSize.x / static_cast<float>(i_scene.getSize().x),
		bloomSize.y / static_cast<float>(i_scene.getSize().y));
	m_brightPass->setUniform("texture", sf::Shader::CurrentTexture);
	m_brightPass->setUniform("threshold", m_bloomThreshold);
	m_bloomA.setView(m_bloomA.getDefaultView());
	m_bloomA.clear(sf::Color::Black);
	m_bloomA.draw(scene, m_brightPass);
	m_bloomA.display();

	m_bloomB.setView(m_bloomB.getDefaultView());
	m_blur->setUniform("texture", sf::Shader::CurrentTexture);

	// Ping pong across and down, leaving the result back in A each time.
	for (int pass = 0; pass < BLOOM_PASSES; ++pass) {
		sf::Sprite across(m_bloomA.getTexture());
		m_blur->setUniform("direction", sf::Glsl::Vec2(1.f / bloomSize.x, 0.f));
		m_bloomB.clear(sf::Color::Black);
		m_bloomB.draw(across, m_blur);
		m_bloomB.display();

		sf::Sprite down(m_bloomB.getTexture());
		m_blur->setUniform("direction", sf::Glsl::Vec2(0.f, 1.f / bloomSize.y));
		m_bloomA.clear(sf::Color::Black);
		m_bloomA.draw(down, m_blur);
		m_bloomA.display();
	}

	return true;
}

sf::RenderTexture& PostProcessor::ApplyLighting(sf::RenderTexture& i_scene) {
	if (!m_lightingEnabled) { return i_scene; }
	if (!m_lightmap || m_lightmap->getSize() != i_scene.getSize()) { return i_scene; }
	if (m_lit.getSize() != i_scene.getSize()) { return i_scene; }

	m_lit.setView(m_lit.getDefaultView());
	m_lit.clear(sf::Color::Black);
	m_lit.draw(sf::Sprite(i_scene.getTexture()));
	// No shader needed: the light map already carries the ambient level, so a
	// multiply blend darkens everything the lights did not reach. Window clears
	// the map to white, so a state that never built one comes out unchanged.
	m_lit.draw(sf::Sprite(m_lightmap->getTexture()), sf::BlendMultiply);
	m_lit.display();
	return m_lit;
}

void PostProcessor::Apply(sf::RenderTexture& i_scene, sf::RenderTarget& i_target,
	const sf::View& i_view) {
	i_scene.display();

	// Lighting first, and without a shader, so the scene is still lit on a
	// driver that cannot run the rest of the chain.
	sf::RenderTexture& source = ApplyLighting(i_scene);

	if (!m_enabled || !m_composite) {
		sf::Sprite full(source.getTexture());
		i_target.setView(i_view);
		i_target.draw(full);
		return;
	}

	// Before the target view is set: this renders into its own targets. Built
	// from the lit image, so only what the light actually reaches can glow.
	const bool bloom = BuildBloom(source);

	sf::Sprite full(source.getTexture());
	i_target.setView(i_view);

	const sf::Vector2u size = source.getSize();
	m_composite->setUniform("texture", sf::Shader::CurrentTexture);
	m_composite->setUniform("resolution",
		sf::Glsl::Vec2(static_cast<float>(size.x), static_cast<float>(size.y)));
	m_composite->setUniform("time", m_clock.getElapsedTime().asSeconds());
	m_composite->setUniform("vignetteStrength", m_vignetteStrength);
	m_composite->setUniform("grainStrength", m_grainStrength);
	// The sampler still needs a valid texture when bloom is off, so point it at
	// the source and multiply it out with a zero strength.
	m_composite->setUniform("bloom", bloom ? m_bloomA.getTexture() : source.getTexture());
	m_composite->setUniform("bloomStrength", bloom ? m_bloomStrength : 0.f);

	i_target.draw(full, m_composite);
}

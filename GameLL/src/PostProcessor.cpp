#include "PostProcessor.h"

PostProcessor::PostProcessor() {}

void PostProcessor::SetUp(ShaderManager* i_shaders) {
	m_shaders = i_shaders;
	if (!m_shaders) { return; }
	if (!ShaderManager::IsSupported()) {
		std::cerr << "! No shader support, post processing is off\n";
		return;
	}
	if (m_composite) { return; }
	if (m_shaders->RequireResource("Composite")) {
		m_composite = m_shaders->GetResource("Composite");
	}
}

void PostProcessor::OnResize(const sf::Vector2u& i_size) {
	// Nothing to size yet: the composite pass reads the scene directly and
	// writes to the window. Later passes keep their own targets here.
	(void)i_size;
}

void PostProcessor::Apply(sf::RenderTexture& i_scene, sf::RenderTarget& i_target,
	const sf::View& i_view) {
	i_scene.display();
	sf::Sprite full(i_scene.getTexture());
	i_target.setView(i_view);

	if (!m_enabled || !m_composite) {
		i_target.draw(full);
		return;
	}

	const sf::Vector2u size = i_scene.getSize();
	m_composite->setUniform("texture", sf::Shader::CurrentTexture);
	m_composite->setUniform("resolution",
		sf::Glsl::Vec2(static_cast<float>(size.x), static_cast<float>(size.y)));
	m_composite->setUniform("time", m_clock.getElapsedTime().asSeconds());
	m_composite->setUniform("vignetteStrength", m_vignetteStrength);
	m_composite->setUniform("grainStrength", m_grainStrength);
	i_target.draw(full, m_composite);
}

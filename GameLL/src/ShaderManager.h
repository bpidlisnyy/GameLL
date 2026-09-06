#pragma once
#include "SFML/Graphics.hpp"
#include "ResourceManager.h"

// Every effect in the pipeline is a full screen pass, so the vertex stage is
// always SFML's default and only the fragment stage is loaded from disk.
//
// Shaders are optional. On a driver without GLSL support sf::Shader::isAvailable
// is false, Load returns nullptr, RequireResource fails, and the callers fall
// back to drawing the scene unprocessed instead of failing to start.
class ShaderManager : public ResourceManager<ShaderManager, sf::Shader>
{
public:
	ShaderManager() :ResourceManager("shaders.cfg") {}

	static bool IsSupported() { return sf::Shader::isAvailable(); }

	sf::Shader* Load(const std::string& i_path) {
		if (!sf::Shader::isAvailable()) {
			std::cerr << "! Shaders are not supported on this driver: " << i_path << "\n";
			return nullptr;
		}
		sf::Shader* shader = new sf::Shader();
		std::string path = Utils::GetWorkingDirectory() + i_path;
		if (!shader->loadFromFile(path, sf::Shader::Fragment)) {
			delete shader;
			shader = nullptr;
			std::cerr << "! Failed to load shader: " << i_path << "\n";
		}
		return shader;
	}
};

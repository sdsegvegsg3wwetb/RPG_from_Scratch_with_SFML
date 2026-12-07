#pragma once

#include <unordered_map>
#include <filesystem>
#include <SFML/Graphics.hpp>
#include <vector>
#include <memory>

#include "TextureID.hpp"

class TextureRegistry
{
private:
    std::vector<std::filesystem::path> textures;

    // Cache does not own textures.
    std::unordered_map<TextureID, std::weak_ptr<sf::Texture>> loadedTextures;

    TextureRegistry() = default;

public:
    static TextureRegistry& get();

    // Register all texture paths.
    void init();

    // Get registered texture path.
    const std::filesystem::path getTexturePath(const TextureID id) const;

    const std::filesystem::path getTexturePathDirect(const uint16_t id) const;

    // Get texture, loading it if necessary.
    std::shared_ptr<sf::Texture> getTexture(const TextureID id);

    // Remove expired cache entries.
    void cleanCache();

    // Clear cache entries.
    void clearCache();
};

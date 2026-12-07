
#include "TextureRegistry.hpp"

#include <stdexcept>
#include <string>
#include "Debug.h"
#include "RegistryDefinitions.hpp"

TextureRegistry& TextureRegistry::get()
{
    static TextureRegistry registry;
    return registry;
}

// Register all texture paths.
void TextureRegistry::init()
{
    textures = {
#define X(name, path) path,
        TEXTURE_LIST
#undef X
    };
}

// Get registered texture path.
const std::filesystem::path TextureRegistry::getTexturePath(const TextureID id) const
{
    const auto index = static_cast<std::size_t>(id);

    if (index >= textures.size())
        throw std::out_of_range(
            "Invalid TextureID: " + std::to_string(index));

    return std::filesystem::path("../assets/textures") / textures[index];
}

// Get texture, loading it if necessary.
std::shared_ptr<sf::Texture> TextureRegistry::getTexture(const TextureID id)
{
    // Check whether the texture is already loaded.
    if (auto it = loadedTextures.find(id); it != loadedTextures.end())
    {
        if (auto texture = it->second.lock())
            return texture;
    }

    // Get validated texture path.
    const std::filesystem::path path = getTexturePath(id);

    // Load texture.
    auto texture = std::make_shared<sf::Texture>();

    Debug::log("[TextureRegistry] Loading: ", path.string());

    if (!texture->loadFromFile(path))
    {
        throw std::runtime_error(
            "Failed to load texture: " + path.string());
    }

    // Store weak reference in cache.
    loadedTextures[id] = texture;

    return texture;
}


// Remove expired cache entries.
void TextureRegistry::cleanCache()
{
    for (auto it = loadedTextures.begin();
         it != loadedTextures.end();)
    {
        if (it->second.expired())
            it = loadedTextures.erase(it);
        else
            ++it;
    }
}

// Clear cache entries.
void TextureRegistry::clearCache()
{
    loadedTextures.clear();
}

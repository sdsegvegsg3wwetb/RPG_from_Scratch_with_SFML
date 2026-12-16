#include "Room.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <stdexcept>
#include <limits>
#include "RenderSettings.hpp"
#include <iostream>
#include "Debug.h"
#include "ResourceSingletons.hpp"
#include "TileConfig.hpp"


void Room::init(GameContext& context)
{
    Debug::log("[Room::init] Initializing room...");

    if (!init_data)
        throw std::runtime_error("[Room::init] init_data missing");

    // 1. Copy room properties
    Debug::log("[Room::init] Copying room properties...");

    data.room_size = init_data->room_size;
    data.zoom = init_data->zoom;
    data.camera_bounds = init_data->camera_bounds;

    const std::size_t width = static_cast<std::size_t>(data.room_size.x);
    const std::size_t height = static_cast<std::size_t>(data.room_size.y);
    const std::size_t expected_count = width * height;

    // 2. Verify
    Debug::log("[Room::init] Verifying room data...");

    if (data.room_size.x <= 0 || data.room_size.y <= 0)
        throw std::runtime_error("[Room::init] Invalid room dimensions");

    if (init_data->static_tile_ids.size() != expected_count)
        throw std::runtime_error("[Room::init] Static count does not match dimensions");

    if (init_data->custom_tile_ids.size() != expected_count)
        throw std::runtime_error("[Room::init] Custom count does not match dimensions");

    // 3. Deduplicate tile IDs
    Debug::log("[Room::init] Collecting unique tile IDs...");

    std::unordered_set<StaticTileID> unique_static_tile_ids(
        init_data->static_tile_ids.begin(),
        init_data->static_tile_ids.end());

    std::unordered_set<CustomTileID> unique_custom_tile_ids(
        init_data->custom_tile_ids.begin(),
        init_data->custom_tile_ids.end());

    unique_custom_tile_ids.erase(CustomTileID::None);

    // 4. Create static tiles and collect textures
    Debug::log("[Room::init] Creating static tiles...");

    std::unordered_map<StaticTileID, std::unique_ptr<StaticTileData>> static_tile_lookup;
    static_tile_lookup.reserve(unique_static_tile_ids.size());

    for (const StaticTileID& id : unique_static_tile_ids)
    {
        static_tile_lookup.emplace(
            id,
            TileFactory::getInstance().create(id)
        );
    }

    Debug::log("[Room::init] Collecting required textures...");

    std::unordered_set<TextureID> needed_textures;
    needed_textures.reserve(unique_static_tile_ids.size()/2);

    for (const auto& [id, tile] : static_tile_lookup)
    {
        for (const TileLayer& layer : tile->render.layers)
        {
            needed_textures.insert(layer.texture);
        }
    }

    needed_textures.erase(TextureID::None);

    // 5. Build texture atlas
    Debug::log("[Room::init] Building texture atlas...");

    std::unordered_map<TextureID, sf::Vector2f> atlas_lookup;

    const std::size_t texture_count = needed_textures.size();

    if (texture_count > 0)
    {
        const unsigned int tile_size = TileConfig::AtlasTileSize;

        const std::size_t columns = static_cast<std::size_t>(
            std::ceil(std::sqrt(static_cast<double>(texture_count)))
        );

        const std::size_t rows =
            (texture_count + columns - 1) / columns;

        const sf::Vector2u atlas_size(
            static_cast<unsigned int>(columns * tile_size),
            static_cast<unsigned int>(rows * tile_size)
        );

        data.texture_atlas.resize(atlas_size);

        const sf::Vector2u expected_size{
            TileConfig::AtlasTileSize,
            TileConfig::AtlasTileSize
        };

        sf::Vector2u atlas_position{0, 0};

        for (const TextureID& texture_id : needed_textures)
        {
            const auto path =
                TextureManager::getInstance().getPath(texture_id);

            sf::Image image;

            if (!image.loadFromFile(path))
            {
                std::cerr
                    << "[Room::init] Warning: Failed to load texture: "
                    << path
                    << ". Loading fallback texture.\n";
                if (!image.loadFromFile("../assets/textures/error.png"))
                    throw std::runtime_error(
                        "[Room::init] Failed to load texture " + path + " and fallback texture"
                    );
            }

            if (image.getSize() != expected_size)
            {
                std::cerr
                    << "[Room::init] Warning: Resizing texture: "
                    << path
                    << " from "
                    << image.getSize().x << "x" << image.getSize().y
                    << " to "
                    << expected_size.x << "x" << expected_size.y
                    << " becouse it does not match\n";

                const sf::Vector2u original_size = image.getSize();
                sf::Image resized(expected_size);

                for (unsigned int y = 0; y < expected_size.y; ++y)
                {
                    for (unsigned int x = 0; x < expected_size.x; ++x)
                    {
                        const unsigned int source_x =
                            x * original_size.x / expected_size.x;

                        const unsigned int source_y =
                            y * original_size.y / expected_size.y;

                        resized.setPixel(
                            {x, y},
                            image.getPixel({source_x, source_y})
                        );
                    }
                }

                image = std::move(resized);
            }

            data.texture_atlas.update(image, atlas_position);

            atlas_lookup.emplace(
                texture_id,
                sf::Vector2f(
                    static_cast<float>(atlas_position.x),
                    static_cast<float>(atlas_position.y)
                )
            );

            atlas_position.x += tile_size;

            if (atlas_position.x >= atlas_size.x)
            {
                atlas_position.x = 0;
                atlas_position.y += tile_size;
            }
        }
    }

    // 6. Build static runtime data and mapping
    Debug::log("[Room::init] Building static runtime data...");

    std::unordered_map<StaticTileID, uint16_t> static_index_lookup;
    static_index_lookup.reserve(unique_static_tile_ids.size());

    uint16_t index = 0;

    for (auto& [id, tile] : static_tile_lookup)
    {
        static_index_lookup.emplace(id, index);

        data.runtime_tiles.push_back(std::move(tile->runtime));

        ++index;
    }

    data.runtime_tile_indices.resize(expected_count);

    for (std::size_t i = 0; i < expected_count; ++i)
    {
        data.runtime_tile_indices[i] =
            static_index_lookup.at(init_data->static_tile_ids[i]);
    }

    // 7. Create custom tiles and build mapping
    Debug::log("[Room::init] Creating custom tiles...");

    std::unordered_map<CustomTileID, uint16_t> custom_index_lookup;
    custom_index_lookup.reserve(unique_custom_tile_ids.size());

    index = 0;

    for (const CustomTileID& id : unique_custom_tile_ids)
    {
        custom_index_lookup.emplace(id, index);

        data.custom_tiles.push_back(
            TileFactory::getInstance().create(id)
        );

        data.custom_tiles.back()->init(context);

        ++index;
    }

    data.custom_tile_indices.resize(expected_count);

    for (std::size_t i = 0; i < expected_count; ++i)
    {
        const CustomTileID id = init_data->custom_tile_ids[i];

        if (id == CustomTileID::None)
        {
            data.custom_tile_indices[i] =
                std::numeric_limits<uint16_t>::max();

            continue;
        }

        data.custom_tile_indices[i] = custom_index_lookup.at(id);
    }

    // 8. Set overlays
    Debug::log("[Room::init] Setting up overlays...");

    if (init_data->particle_data)
    {
        auto* overlay = context.overlay.get<ParticleOverlay>();
        if (overlay)
        {
            overlay->set(*init_data->particle_data);
            overlay->setActive(true);
        }
    }
    else {
        auto* overlay = context.overlay.get<ParticleOverlay>();
        if (overlay)
        {
            overlay->setActive(false);
        }
    }

    // 9. Load background texture
    Debug::log("[Room::init] Loading background texture...");

    if (init_data->background_texture != TextureID::None)
    {
        auto it = std::make_unique<RenderObject>
        (init_data->background_texture);

        sf::Vector2u textureSize = it->sprite.getTexture().getSize();

        it->sprite.setScale({RenderSettings::View.x / static_cast<float>(textureSize.x),
        RenderSettings::View.y / static_cast<float>(textureSize.y)
        });

        data.background = std::move(it);
    }

    // 10. Generate vertex arrays (LAST)
    Debug::log("[Room::init] Generating vertex arrays...");

    const float world_tile_size =
        static_cast<float>(TileConfig::TileSize);

    const float atlas_tile_size =
        static_cast<float>(TileConfig::AtlasTileSize);

    for (unsigned int y = 0; y < height; ++y)
    {
        for (unsigned int x = 0; x < width; ++x)
        {
            const std::size_t cell_index =
                static_cast<std::size_t>(y) * width + x;

            const StaticTileID id =
                init_data->static_tile_ids[cell_index];

            const std::unique_ptr<StaticTileData>& tile = static_tile_lookup.at(id);

            for (const TileLayer& layer : tile->render.layers)
            {
                if (layer.texture == TextureID::None)
                    continue;

                sf::VertexArray* target = nullptr;

                switch (layer.position)
                {
                    case -1:
                        target = &data.foreground_layer;
                        break;

                    case 1:
                        target = &data.below_ground_layer;
                        break;

                    case 2:
                        target = &data.background_layer;
                        break;

                    default:
                        continue;
                }

                const sf::Vector2f atlas_pos =
                    atlas_lookup.at(layer.texture);

                const float px = x * world_tile_size;
                const float py = y * world_tile_size;

                const float u = atlas_pos.x;
                const float v = atlas_pos.y;

                const sf::Color color(255, 255, 255, layer.opacity);

                const sf::Vector2f tl(px, py);
                const sf::Vector2f tr(px + world_tile_size, py);
                const sf::Vector2f br(px + world_tile_size, py + world_tile_size);
                const sf::Vector2f bl(px, py + world_tile_size);

                const sf::Vector2f utl(u, v);
                const sf::Vector2f utr(u + atlas_tile_size, v);
                const sf::Vector2f ubr(u + atlas_tile_size, v + atlas_tile_size);
                const sf::Vector2f ubl(u, v + atlas_tile_size);

                target->append(sf::Vertex(tl, color, utl));
                target->append(sf::Vertex(tr, color, utr));
                target->append(sf::Vertex(br, color, ubr));

                target->append(sf::Vertex(tl, color, utl));
                target->append(sf::Vertex(br, color, ubr));
                target->append(sf::Vertex(bl, color, ubl));
            }
        }
    }

    // 11. Release temporary data
    Debug::log("[Room::init] Releasing temporary data...");

    static_tile_lookup.clear();
    init_data.reset();

    Debug::log("[Room::init] Room initialization complete!");
}

void Room::update(GameContext& context)
{
    for (auto& it : data.custom_tiles)
    {
        it->update(context);
    }
};


void Room::drawbeforeobjects(RenderContext& context)
{
    sf::View oldview = context.target.getView();
    if (data.background)
    {
        context.target.setView(sf::View(sf::FloatRect{{0.f,0.f},{static_cast<sf::Vector2f>(RenderSettings::View)}}));
        data.background->draw(context.target);
    }
    context.target.setView(oldview);

    context.target.draw(data.below_ground_layer, data.vertexstates);
    context.target.draw(data.background_layer, data.vertexstates);

    for (unsigned int y = 0; y < data.room_size.y; ++y)
        {
            for (unsigned int x = 0; x < data.room_size.x; ++x)
            {
                const sf::Vector2i pos = static_cast<sf::Vector2i>(sf::Vector2u{x,y});

                if (!inRoom(pos))
                    continue;

                const std::size_t index = VectortoIndex(pos);

                const uint16_t id = data.custom_tile_indices[index];

                if (id == std::numeric_limits<uint16_t>::max())
                {
                    continue;
                }

                sf::RenderStates tileStates = context.states;

                tileStates.transform.translate({static_cast<sf::Vector2f>(pos*static_cast<int>(TileConfig::TileSize))});

                data.custom_tiles[id]->draw(context.target,tileStates);
            }
        }
}

void Room::onInteract(GameContext& context, const sf::Vector2i& pos)
{
    if (!context.input.wasPressed(InputAction::Event))
    {
        return;
    }
    if (inRoom(pos))
    {
        const std::size_t index = VectortoIndex(pos);
        const uint16_t id = data.custom_tile_indices[index];
        if (id == std::numeric_limits<uint16_t>::max())
        {
            return;
        }
        Debug::log("[Room::onInteract] Interacted with: ", pos.x, ", ", pos.y);
        data.custom_tiles[id]->onInteract(context);
    }
}

void Room::drawafterobjects(RenderContext& context)
{
    context.target.draw(data.foreground_layer, data.vertexstates);
}

bool Room::canMove(const sf::Vector2i& pos) const
{
    if (inRoom(pos))
    {
        const std::size_t index = VectortoIndex(pos);
        const uint16_t id = data.runtime_tile_indices[index];
        return !data.runtime_tiles[id].collision;
    }

    return false;
}

bool Room::canMove(const sf::FloatRect& bounds) const
{
    const int tileSize = static_cast<int>(TileConfig::TileSize);

    const float epsilon = 0.001f;

    const int leftTile = static_cast<int>(std::floor(bounds.position.x / tileSize));
    const int rightTile = static_cast<int>(std::floor((bounds.position.x + bounds.size.x - epsilon) / tileSize));
    const int topTile = static_cast<int>(std::floor(bounds.position.y / tileSize));
    const int bottomTile = static_cast<int>(std::floor((bounds.position.y + bounds.size.y - epsilon)/ tileSize));

    for (int y = topTile; y <= bottomTile; ++y)
    {
        for (int x = leftTile; x <= rightTile; ++x)
        {
            sf::Vector2i pos = {x,y};

            if (!canMove(pos))
            {
                return false;
            }
        }

        // Some other Collisionobjects
    }

    return true;
}

// API/Helper functions
sf::Vector2i Room::getRoomSize() const {return data.room_size;}
const sf::Vector2i& Room::getRoomSizePtr() const {return data.room_size;}
sf::Vector2f Room::getRoomSizeFloat() const
{return static_cast<sf::Vector2f>(data.room_size) * static_cast<float>(TileConfig::TileSize);}
sf::IntRect Room::getCameraBounds() const {return data.camera_bounds;}
const sf::IntRect& Room::getCameraBoundsPtr() const {return data.camera_bounds;}
sf::FloatRect Room::getCameraBoundsFloat() const
{const auto bounds = static_cast<sf::FloatRect>(data.camera_bounds);
const float tileSize = static_cast<float>(TileConfig::TileSize);
return {bounds.position * tileSize, bounds.size * tileSize};}
float Room::getZoom() const {return data.zoom;}
const float& Room::getZoomPtr() const {return data.zoom;}
bool Room::inRoom(const sf::Vector2f& pos) const
{sf::Vector2f room_size = getRoomSizeFloat();
return pos.x >= 0.f && pos.y >= 0.f && pos.x < room_size.x && pos.y < room_size.y;}
bool Room::inRoom(const sf::Vector2i& pos) const
{return pos.x >= 0 && pos.y >= 0 && pos.x < data.room_size.x && pos.y < data.room_size.y;}
std::size_t Room::VectortoIndex(const sf::Vector2i& pos) const
{return pos.y*data.room_size.x + pos.x;}




std::unique_ptr<RoomData> createCoastRoom()
{
    auto room = std::make_unique<RoomData>();

    room->room_size = {15, 12};
    room->zoom = 1.f;
    room->camera_bounds = {{-1,-1},{17,14}};

    room->static_tile_ids.resize(15 * 12, StaticTileID::Grass);
    room->custom_tile_ids.resize(15 * 12, CustomTileID::None);

    // Lake
    const std::vector<sf::Vector2i> lake = {
        {6, 3}, {7, 3}, {8, 3},
        {5, 4}, {6, 4}, {7, 4}, {8, 4}, {9, 4},
        {5, 5}, {6, 5}, {7, 5}, {8, 5}, {9, 5},
        {6, 6}, {7, 6}, {8, 6}, {9, 6},
        {7, 7}, {8, 7}
    };

    for (const auto& tile : lake)
        room->custom_tile_ids[tile.y * 15 + tile.x] = CustomTileID::Water;

    // Shoreline
    const std::vector<sf::Vector2i> shore = {
        {6, 2}, {7, 2}, {8, 2},
        {4, 4}, {4, 5}, {5, 3},
        {10, 4}, {10, 5}, {9, 3},
        {5, 6}, {6, 7}, {9, 7},
        {7, 8}, {8, 8}
    };

    for (const auto& tile : shore)
        room->static_tile_ids[tile.y * 15 + tile.x] = StaticTileID::Stone;

    room->static_tile_ids[14] = StaticTileID::EmptyCol;
    room->static_tile_ids[165] = StaticTileID::EmptyCol;
    room->static_tile_ids[179] = StaticTileID::EmptyCol;
    room->custom_tile_ids[14] = CustomTileID::LeftMeadowTeleport;

    room->particle_data = {
        TextureID::Snowflake,
        50,
        sf::Vector2f{1.f, 3.f}
    };

    room->background_texture = TextureID::Background;

    return room;
}

std::unique_ptr<RoomData> createMeadowRoom()
{
    auto room = std::make_unique<RoomData>();

    room->room_size = {30, 20};
    room->zoom = 2.f;
    room->camera_bounds = {{-2,-2},{33,23}};

    room->static_tile_ids.resize(30 * 20, StaticTileID::Grass);
    room->custom_tile_ids.resize(30 * 20, CustomTileID::None);
    room->static_tile_ids[19] = StaticTileID::EmptyCol;
    room->custom_tile_ids[19] = CustomTileID::LeftCoastTeleport;

    return room;
}
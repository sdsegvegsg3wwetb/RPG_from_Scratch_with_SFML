#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <optional>
#include <memory>
#include <cstdint>
#include "TileRegistry.hpp"
#include "TextureRegistry.hpp"
#include "Context.hpp"
#include "CustomTile.hpp"
#include "StaticTile.hpp"
#include "TextureID.hpp"
#include "OverlayManager.hpp"

struct RenderObject
{
    std::shared_ptr<sf::Texture> texture;
    sf::Sprite sprite;

    RenderObject(TextureID id)
      : texture(TextureRegistry::get().getTexture(id)),
        sprite(*texture)
    {}

    void draw(sf::RenderTarget& target) const
    {
        target.draw(sprite);
    }
};

struct RoomData
{
    //Mendetory Data;
    std::vector<StaticTileID> static_tile_ids; //may not contain 0
    std::vector<CustomTileID> custom_tile_ids; // may contain CustomTileID::None

    sf::Vector2f zoom = {1.0f,1.0f};
    sf::Vector2i room_size = {0,0};          //Match StaticTileIDs;
    sf::IntRect camera_bounds = {{0,0},{room_size}};   //If the map should be bigger than the tiles add here

    //Optional Data;
    std::optional<ParticleData> particle_data;   //contains mainly enums and lightweigt data
    //uint16_t background_sound = AudioID::None //ID for Audio Player
    TextureID background_texture = TextureID::NoTexture;
};

struct RoomRuntimeData
{
    // Rendering
    sf::VertexArray foreground_layer{sf::PrimitiveType::Triangles};
    sf::VertexArray background_layer{sf::PrimitiveType::Triangles};
    sf::VertexArray below_ground_layer{sf::PrimitiveType::Triangles};

    std::unique_ptr<sf::Texture> texture_atlas = std::make_unique<sf::Texture>(); // atlas for vertexarrays
    sf::RenderStates vertexstates;
    
    RoomRuntimeData()
    {
        vertexstates.texture = texture_atlas.get();
    }

    // Runtime tiles
    std::vector<uint16_t> runtime_tile_indices;
    std::vector<RuntimeData> runtime_tiles;

    // Custom tiles
    std::vector<uint16_t> custom_tile_indices;
    std::vector<std::unique_ptr<CustomTile>> custom_tiles;

    // Room properties
    sf::Vector2f zoom;
    sf::Vector2i room_size;
    sf::IntRect camera_bounds;

    // Resources            //mostly uses std::unique_ptr where nullptr is the existing check
    std::unique_ptr<RenderObject> background;
};

class Room
{
private:
    std::unique_ptr<RoomData> init_data = nullptr;                   //todiscard, for init
    RoomRuntimeData data;                                               //holding data at runtime
public:
    explicit Room(std::unique_ptr<RoomData> roomData)                   //Polymorphic class differed by the data they receive
                                                                        //Some Rooms may behave differently
        : init_data(std::move(roomData))
    {
    }

    virtual ~Room() = default;

    virtual void init(GameContext& context);                            //transforming init data into runtime data, settup
    virtual void onInteract(GameContext& context, const sf::Vector2i& tile);  //calling onInteract on the requested tile
    virtual void update(GameContext& context);                          //updating the room dt = const 1/60s
    virtual void drawbeforeobjects(RenderContext& context);             //Drawing everything before "alive" objects are being drawn
    virtual void drawafterobjects(RenderContext& context);              //Drawing after

    bool canMove(const sf::Vector2i& pos) const;                        //returning if you can move on the requested tile
    bool canMove(const sf::FloatRect& bounds) const;                    //returning if you can move to the according floatrect

    sf::Vector2i getRoomSize() const;                              //size requests
    const sf::Vector2i& getRoomSizePtr() const;
    sf::Vector2f getRoomSizeFloat() const;                             
    sf::IntRect getCameraBounds() const;
    const sf::IntRect& getCameraBoundsPtr() const;
    sf::FloatRect getCameraBoundsFloat() const;
    sf::Vector2f getZoom() const;
    const sf::Vector2f& getZoomPtr() const;


private:
    bool inRoom(const sf::Vector2f& pos) const;    //helper functions
    bool inRoom(const sf::Vector2i& pos) const;
    std::size_t VectortoIndex(const sf::Vector2i& pos) const;
};

/*
std::unique_ptr<RoomData> createForestRoom()
{
    auto room = std::make_unique<RoomData>();

    room->size = {15, 12};
    room->zoom = {1.0f, 1.0f};
    room->cameramapsize = {{-1,-1},{17,14}};

    room->statictileids.resize(15 * 12, StaticTileID::Grass);
    room->customtileids.resize(15 * 12, CustomTileID::None);

    // Lake
    const std::vector<sf::Vector2i> lake = {
        {6, 3}, {7, 3}, {8, 3},
        {5, 4}, {6, 4}, {7, 4}, {8, 4}, {9, 4},
        {5, 5}, {6, 5}, {7, 5}, {8, 5}, {9, 5},
        {6, 6}, {7, 6}, {8, 6}, {9, 6},
        {7, 7}, {8, 7}
    };

    for (const auto& tile : lake)
        room->customtileids[tile.y * 15 + tile.x] = CustomTileID::Water;

    // Shoreline
    const std::vector<sf::Vector2i> shore = {
        {6, 2}, {7, 2}, {8, 2},
        {4, 4}, {4, 5}, {5, 3},
        {10, 4}, {10, 5}, {9, 3},
        {5, 6}, {6, 7}, {9, 7},
        {7, 8}, {8, 8}
    };

    for (const auto& tile : shore)
        room->statictileids[tile.y * 15 + tile.x] = StaticTileID::Stone;

    room->statictileids[0] = StaticTileID::EmptyCol;
    room->statictileids[14] = StaticTileID::EmptyCol;
    room->statictileids[165] = StaticTileID::EmptyCol;
    room->statictileids[179] = StaticTileID::EmptyCol;

    room->particledata = {
        TextureID::Snowflake,
        50,
        sf::Vector2f{1.f, 3.f}
    };

    room->backgroundid = TextureID::Background;

    return room;
}

class Forest : public Room
{
public:
    Forest()
      : Room(createForestRoom())
    {

    }
};

*/
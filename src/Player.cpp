#include "Player.hpp"
#include "ResourceSingletons.hpp"
#include "TileConfig.hpp"

Player::Player()
    : texture(TextureManager::getInstance().getPath(TextureID::PlayerTexture)),
      sprite(texture)
{
    sprite.setPosition(position);
    sprite.setTextureRect({{0,0},{64,64}});
}

void Player::init(GameContext& context)
{

}
void Player::update(GameContext& context, Room& room)
{
    sf::Vector2i input = context.input.inputDirection();

    if (input != sf::Vector2i{0, 0})
    {
        looking_direction.x = input.x;
        looking_direction.y = input.y;

        sf::Vector2f movement{
            static_cast<float>(input.x) * moveSpeed.x,
            static_cast<float>(input.y) * moveSpeed.y
        };

        move(room, movement);
        updateTexture();

        tile_position = {static_cast<int>((position.x + 32.f) / TileConfig::TileSize),
        static_cast<int>((position.y + 32.f) / TileConfig::TileSize)};
    }

    interaction_tile = {
    (tile_position.x + looking_direction.x),
    (tile_position.y + looking_direction.y)
    };

    room.onInteract(context, interaction_tile);
}

void Player::draw(RenderContext& context)
{
    context.target.draw(sprite);
}

void Player::move(Room& room, sf::Vector2f movement)
{
    sf::FloatRect bounds = sprite.getGlobalBounds();

    bounds.position += movement;

    if (!room.canMove(bounds))
        return;

    position += movement;
    sprite.setPosition(position);
}

void Player::updateTexture()
    {
    const int x = looking_direction.x != 0
        ? (looking_direction.x == 1 ? 0 : 1)
        : (looking_direction.y == 1 ? 1 : 0);

    const int y = looking_direction.x != 0 ? 0 : 1;

    sprite.setTextureRect({
        {x * TileConfig::AtlasTileSize, y * TileConfig::AtlasTileSize},
        {TileConfig::AtlasTileSize, TileConfig::AtlasTileSize}
    });
}

sf::Vector2f Player::getPosCenter() const
{return sprite.getPosition() + sprite.getGlobalBounds().size / 2.f;}
sf::Vector2f Player::getPos() const {return position;}
const sf::Vector2f& Player::getPosPtr() const {return position;}
sf::Vector2i Player::getTilePos() const {return tile_position;}
const sf::Vector2i& Player::getTilePosPtr() const {return tile_position;}
void Player::setPosition(const sf::Vector2i pos)
{position = sf::Vector2f(pos) *static_cast<float>(TileConfig::TileSize);
sprite.setPosition(position);
tile_position = pos;}
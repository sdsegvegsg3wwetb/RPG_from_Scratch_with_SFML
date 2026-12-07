
struct ParticleData_
{
    TextureID texture{TextureID::NoTexture};
    int count{10};
    sf::Vector2f directional_speed{0.f,1.f};
    uint8_t opacity = 255;
};

class ParticleOverlay_
{
private:
    std::unique_ptr<ParticleData_> data;
    std::shared_ptr<sf::Texture> texture;
    sf::VertexArray vertexarray{sf::PrimitiveType::Triangles};
    std::vector<sf::Vector2f> positions;
    sf::Vector2f texturesize;

    sf::View gameView;
   
    std::random_device rd;
    std::mt19937 gen;
    std::uniform_real_distribution<float> distX;
    std::uniform_real_distribution<float> distY;
    std::uniform_real_distribution<float> chance;

public:
    ParticleOverlay_(std::unique_ptr<ParticleData_> arg_data)
      : data(std::move(arg_data)),
        texture((data->texture == TextureID::NoTexture) ? throw std::runtime_error("No texture given to particleoverlay") :
        TextureRegistry::get().getTexture(data->texture)),
        gen(rd()),
        distX(0.f,gameView.getSize().x),
        distY(0.f,gameView.getSize().y),
        texturesize(texture->getSize()),
        gameView(sf::FloatRect({0.f, 0.f}, {800.f, 600.f})),
        chance(0.f, std::abs(data->directional_speed.x) + std::abs(data->directional_speed.y))
    {
        vertexarray.resize(data->count * 6);
        positions.resize(data->count);
        for (auto& pos : positions)
        {
            pos = generateSpawn();
        }
        update_vertexarray();
    }

    void update()
    {
        for (sf::Vector2f& pos : positions)
        {
            pos += data->directional_speed;
            if (pos.x>800.f || pos.y>600.f || pos.x<0.f || pos.y<0.f)
            {
                pos = generateSpawn();
            }
        }
        update_vertexarray();
    }

    void draw(RenderContext& context)
    {
        sf::View oldview = context.target.getView();
        context.target.setView(gameView);
        sf::RenderStates states;
        states.texture = texture.get();
        context.target.draw(vertexarray,states);
        context.target.setView(oldview);
    }

    void update_vertexarray()
    {
        vertexarray.clear();

        const sf::Color color(255, 255, 255,data->opacity);

        for (const sf::Vector2f& pos : positions)
        {
            const sf::Vector2f topLeft = pos;
            const sf::Vector2f topRight = pos + sf::Vector2f(texturesize.x, 0.f);
            const sf::Vector2f bottomLeft = pos + sf::Vector2f(0.f, texturesize.y);
            const sf::Vector2f bottomRight = pos + texturesize;

            const sf::Vector2f texTopLeft{0.f, 0.f};
            const sf::Vector2f texTopRight{texturesize.x, 0.f};
            const sf::Vector2f texBottomLeft{0.f, texturesize.y};
            const sf::Vector2f texBottomRight = texturesize;

            // First triangle
            vertexarray.append({topLeft, color, texTopLeft});
            vertexarray.append({topRight, color, texTopRight});
            vertexarray.append({bottomLeft, color, texBottomLeft});

            // Second triangle
            vertexarray.append({topRight, color, texTopRight});
            vertexarray.append({bottomRight, color, texBottomRight});
            vertexarray.append({bottomLeft, color, texBottomLeft});
        }
    }

    sf::Vector2f generateSpawn()
    {
        const auto& dir = data->directional_speed;

        const float total = std::abs(dir.x) + std::abs(dir.y);

        if (total == 0.f)
            return {distX(gen), distY(gen)};

        if (chance(gen) < std::abs(dir.x))
        {
            return {
                dir.x > 0.f ? 0.f : 800.f,
                distY(gen)
            };
        }
        else
        {
            return {
                distX(gen),
                dir.y > 0.f ? 0.f : 600.f
            };
        }
    }
};




#include <SFML/Window.hpp>
#include <SFML/OpenGL.hpp>

#include <iostream>
#include <cmath>

constexpr float PI = 3.14159265359f;

// --------------------------------------------------
// Camera
// --------------------------------------------------

void resizeScene(unsigned int width, unsigned int height)
{
    if (height == 0)
        height = 1;

    glViewport(0, 0, width, height);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    const float fov = 60.0f;
    const float nearPlane = 0.1f;
    const float farPlane = 100.0f;

    float top = nearPlane * std::tan(fov * PI / 360.0f);
    float right = top * (static_cast<float>(width) / height);

    glFrustum(
        -right, right,
        -top, top,
        nearPlane, farPlane
    );

    glMatrixMode(GL_MODELVIEW);
}

void setupCamera()
{
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Camera at (0, 2, 6), looking towards the origin
    glRotatef(18.435f, 1.0f, 0.0f, 0.0f);
    glTranslatef(0.0f, -2.0f, -6.0f);
}

// --------------------------------------------------
// Apple body
// --------------------------------------------------

void drawAppleBody()
{
    const int slices = 96;
    const int stacks = 64;

    glColor3f(0.85f, 0.025f, 0.045f);

    for (int i = 0; i < stacks; ++i)
    {
        float phi1 = PI * i / stacks;
        float phi2 = PI * (i + 1) / stacks;

        glBegin(GL_QUAD_STRIP);

        for (int j = 0; j <= slices; ++j)
        {
            float theta = 2.0f * PI * j / slices;

            for (int k = 0; k < 2; ++k)
            {
                float phi = (k == 0) ? phi1 : phi2;

                float s = std::sin(phi);
                float c = std::cos(phi);

                // Apple shape with subtle five-lobed surface
                float r = s * (
                    0.82f + 0.13f *
                    std::cos(5.0f * theta) * s * s
                );

                // Top and bottom dimples
                float topDimple =
                    0.18f * std::exp(-std::pow(phi / 0.25f, 2.0f));

                float bottomDimple =
                    0.12f * std::exp(
                        -std::pow((PI - phi) / 0.25f, 2.0f)
                    );

                float y = 1.05f * c - topDimple + bottomDimple;

                // Approximate surface normals
                float nx = std::sin(theta) * s;
                float ny = c;
                float nz = std::cos(theta) * s;

                float len = std::sqrt(nx * nx + ny * ny + nz * nz);

                glNormal3f(nx / len, ny / len, nz / len);

                glVertex3f(
                    r * std::sin(theta),
                    y,
                    r * std::cos(theta)
                );
            }
        }

        glEnd();
    }
}

// --------------------------------------------------
// Apple stem
// --------------------------------------------------

void drawAppleStem()
{
    glDisable(GL_LIGHTING);

    glColor3f(0.28f, 0.12f, 0.035f);
    glLineWidth(6.0f);

    glBegin(GL_LINE_STRIP);
        glVertex3f(0.0f, 0.85f, 0.0f);
        glVertex3f(0.035f, 0.98f, 0.0f);
        glVertex3f(0.08f, 1.18f, 0.0f);
    glEnd();

    glEnable(GL_LIGHTING);
}

// --------------------------------------------------
// Apple leaf
// --------------------------------------------------

void drawAppleLeaf()
{
    glDisable(GL_LIGHTING);

    glPushMatrix();

    glTranslatef(0.04f, 1.08f, 0.0f);
    glRotatef(-25.0f, 0.0f, 0.0f, 1.0f);

    // Leaf shape
    glColor3f(0.06f, 0.42f, 0.045f);

    glBegin(GL_TRIANGLES);
        glVertex3f(0.0f, 0.0f, 0.0f);
        glVertex3f(0.52f, 0.24f, 0.0f);
        glVertex3f(0.42f, -0.035f, 0.0f);
    glEnd();

    // Leaf vein
    glColor3f(0.25f, 0.65f, 0.12f);

    glLineWidth(2.0f);

    glBegin(GL_LINES);
        glVertex3f(0.02f, 0.0f, 0.005f);
        glVertex3f(0.47f, 0.12f, 0.005f);
    glEnd();

    glPopMatrix();

    glEnable(GL_LIGHTING);
}

// --------------------------------------------------
// Complete apple
// --------------------------------------------------

void drawApple(float rotation)
{
    glPushMatrix();

    // Rotate the complete apple around its vertical axis
    glRotatef(rotation, 0.0f, 1.0f, 0.0f);

    drawAppleBody();
    drawAppleStem();
    drawAppleLeaf();

    glPopMatrix();
}

// --------------------------------------------------
// Lighting
// --------------------------------------------------

void setupLighting()
{
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    GLfloat ambient[]  = { 0.25f, 0.25f, 0.25f, 1.0f };
    GLfloat diffuse[]  = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };

    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);

    GLfloat materialSpecular[] = { 0.7f, 0.7f, 0.7f, 1.0f };

    glMaterialfv(
        GL_FRONT_AND_BACK,
        GL_SPECULAR,
        materialSpecular
    );

    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 64.0f);

    // Light position in world coordinates
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    GLfloat lightPosition[] = { -3.0f, 5.0f, 4.0f, 1.0f };

    glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);
}

// --------------------------------------------------
// Main
// --------------------------------------------------

int main()
{
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.stencilBits = 8;
    settings.majorVersion = 2;
    settings.minorVersion = 1;

    sf::Window window(
        sf::VideoMode({ 1000u, 700u }),
        "Standalone 3D Apple",
        sf::Style::Default,
        sf::State::Windowed,
        settings
    );

    window.setVerticalSyncEnabled(true);
    window.setActive(true);

    setupLighting();
    resizeScene(1000, 700);

    sf::Clock clock;

    float appleRotation = 0.0f;

    while (window.isOpen())
    {
        // Events
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }

            if (const auto* resized =
                event->getIf<sf::Event::Resized>())
            {
                resizeScene(
                    resized->size.x,
                    resized->size.y
                );
            }

            if (const auto* key =
                event->getIf<sf::Event::KeyPressed>())
            {
                if (key->code == sf::Keyboard::Key::Escape)
                    window.close();
            }
        }

        // Delta time
        float deltaTime = clock.restart().asSeconds();

        // Rotate apple at 45 degrees per second
        appleRotation += 45.0f * deltaTime;

        if (appleRotation >= 360.0f)
            appleRotation = std::fmod(appleRotation, 360.0f);

        // Render
        glClearColor(0.08f, 0.09f, 0.12f, 1.0f);

        glClear(
            GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT
        );

        // Restore the camera after lighting setup
        setupCamera();

        drawApple(appleRotation);

        window.display();
    }

    return 0;
}
